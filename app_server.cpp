#include <iostream>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <algorithm>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <csignal>

#ifndef SOCKET_PATH
#define SOCKET_PATH "/tmp/ipc_socket"
#endif	// SOCKET_PATH

constexpr const char* LOG_FILE = "server.log";

std::mutex log_mutex;
bool running = true;

bool send_all(int fd, const void* buf, size_t len) {
    const char* p = static_cast<const char*>(buf);
    while (len > 0) {
        ssize_t n = ::send(fd, p, len, 0);
        if (n <= 0) return false;
        p += n;
        len -= n;
    }
    return true;
}

bool recv_all(int fd, void* buf, size_t len) {
    char* p = static_cast<char*>(buf);
    while (len > 0) {
        ssize_t n = ::recv(fd, p, len, 0);
        if (n <= 0) return false;
        p += n;
        len -= n;
    }
    return true;
}

void log_message(const std::string& original,
                 std::chrono::steady_clock::duration duration) {
    using namespace std::chrono;
    auto now = system_clock::now();
    std::time_t t = system_clock::to_time_t(now);
    auto us = duration_cast<microseconds>(duration).count();

    std::lock_guard<std::mutex> lock(log_mutex);
    std::ofstream ofs(LOG_FILE, std::ios::app);
    if (!ofs) return;

    ofs << std::put_time(std::localtime(&t), "%Y-%m-%d %H:%M:%S")
        << " | original=\"" << original << "\""
        << " | processing_us=" << us
        << "\n";
}

void handle_client(int client_fd) {
    while (running) {
        uint32_t len_net;
        if (!recv_all(client_fd, &len_net, sizeof(len_net))) {
            break; // клиент отключился
        }
        uint32_t len = ntohl(len_net);
        std::string msg(len, '\0');
        if (!recv_all(client_fd, msg.data(), len)) {
            break;
        }

        auto start = std::chrono::steady_clock::now();
        std::string reversed = msg;
        std::reverse(reversed.begin(), reversed.end());
        auto end = std::chrono::steady_clock::now();

        uint32_t resp_len = htonl(static_cast<uint32_t>(reversed.size()));
        if (!send_all(client_fd, &resp_len, sizeof(resp_len))) {
            break;
        }
        if (!send_all(client_fd, reversed.data(), reversed.size())) {
            break;
        }

        log_message(msg, end - start);
    }

    ::close(client_fd);
}

void sigint_handler(int) {
    running = false;
}

int main() {
    std::signal(SIGINT, sigint_handler);
    std::signal(SIGTERM, sigint_handler);

    ::unlink(SOCKET_PATH);

    int server_fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        std::perror("socket");
        return 1;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (::bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        std::perror("bind");
        ::close(server_fd);
        return 1;
    }

    if (::listen(server_fd, 5) == -1) {
        std::perror("listen");
        ::close(server_fd);
        return 1;
    }

    std::cout << "Сервер запущен, сокет: " << SOCKET_PATH << std::endl;

    std::vector<std::thread> threads;

    while (running) {
        int client_fd = ::accept(server_fd, nullptr, nullptr);
        if (client_fd == -1) {
            if (running) std::perror("accept");
            continue;
        }
        threads.emplace_back(handle_client, client_fd);
    }

    ::close(server_fd);
    ::unlink(SOCKET_PATH);

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    return 0;
}
