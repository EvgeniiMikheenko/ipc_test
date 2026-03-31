#!/usr/bin/env bash



echo "Clinet app: $1"
echo "Server app: $2"
APP1=$1
APP2=$2

start() {
  
  $APP2 &
  SERVER_PID=$!
  echo $SERVER_PID > server.pid


  sleep 0.5 #wait for socket create

  $APP1
  CLIENT_PID=$!
  echo $CLIENT_PID > client.pid

  echo "Сервер PID: $SERVER_PID"
  echo "Клиент PID: $CLIENT_PID"
}

stop() {
  if [ -f server.pid ]; then
    kill "$(cat server.pid)" 2>/dev/null || true
    rm -f server.pid
  fi
  if [ -f client.pid ]; then
    kill "$(cat client.pid)" 2>/dev/null || true
    rm -f client.pid
  fi

  pkill -f $APP1 2>/dev/null || true
  pkill -f $APP2 2>/dev/null || true
}

case "$3" in
  start)
    start
    ;;
  stop)
    stop
    ;;
  restart)
    stop
    start
    ;;
  *)
    echo "Использование: $0 app_client app_server {start|stop|restart}"
    exit 1
    ;;
esac
