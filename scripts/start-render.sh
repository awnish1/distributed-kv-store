#!/bin/sh
set -e

./server_app 5001 &
./server_app 5002 &
./server_app 5003 &

node web-demo/server.js
