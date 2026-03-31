#include <iostream>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>

#ifndef SOCKET_PATH
#define SOCKET_PATH "/tmp/ipc_socket"
#endif	// SOCKET_PATH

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

int main() {
    int sock = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock == -1) {
        std::perror("socket not open");
        return 1;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (::connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        std::perror("socket connect error");
        ::close(sock);
        return 1;
    }

    std::cout << "Введите строку:" << std::endl;
    std::string line;
    while (std::getline(std::cin, line)) {
        uint32_t len = htonl(static_cast<uint32_t>(line.size()));
        if (!send_all(sock, &len, sizeof(len))) {
            std::cerr << "Ошибка отправки длинны\n";
            break;
        }
        if (!send_all(sock, line.data(), line.size())) {
            std::cerr << "Ошибка отправки строки\n";
            break;
        }

        uint32_t resp_len_net;
        if (!recv_all(sock, &resp_len_net, sizeof(resp_len_net))) {
            std::cerr << "Ошибка чтения длинны ответа\n";
            break;
        }
        uint32_t resp_len = ntohl(resp_len_net);
        std::string resp(resp_len, '\0');
        if (!recv_all(sock, resp.data(), resp_len)) {
            std::cerr << "Ошибка чтения ответа\n";
            break;
        }

        std::cout << "Ответ: " << resp << std::endl;
        std::cout << "Введите строку:" << std::endl;
    }

    ::close(sock);
    return 0;
}
