

Сборка:

cmake  -S . -DSOCKET_PATH="/tmp/uds_socket" -B _build && cmake --build _build

Для ipc используется UDS сокет
SOCKET_PATH можно указать другой, значение по умолчанию "/tmp/ipc_socket"


Запуск:
Можно из _build директории запустить отдельно app_client и app_server. app_server пишет логи в файл server.log

Запуск скриптом:
./run.sh _build/app_client _build/app_server start

_build/app_client _build/app_server - порядок важен

В терминале останется app_client с возможностью ввода
Для завершения и рестарта 
./run.sh _build/app_client _build/app_server stop
./run.sh _build/app_client _build/app_server restart
