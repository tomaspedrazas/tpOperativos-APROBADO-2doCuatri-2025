#!/bin/bash

echo "Iniciando módulos..."

declare -a modules=(
    "cd storage/bin && ./storage ../src/pruebas_storage.config"
    "cd master/bin && ./master ../src/pruebas_storage.config"
    "./worker/bin/worker worker/src/pruebas_storage.config 48"
    "./query_control/bin/query_control query_control/src/query.config STORAGE_1 0"
    "./query_control/bin/query_control query_control/src/query.config STORAGE_2 2"
    "./query_control/bin/query_control query_control/src/query.config STORAGE_3 4"
    "./query_control/bin/query_control query_control/src/query.config STORAGE_4 6"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 1
done
