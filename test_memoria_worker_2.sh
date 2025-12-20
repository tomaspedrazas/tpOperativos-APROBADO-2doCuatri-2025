#!/bin/bash

echo "Iniciando módulos..."

declare -a modules=(
    "cd storage/bin && ./storage ../src/pruebas_memoria_worker_2.config"
    "cd master/bin && ./master ../src/pruebas_memoria_worker.config"
    "./worker/bin/worker worker/src/pruebas_memoria_worker_2.config 48"
    "./query_control/bin/query_control query_control/src/query.config MEMORIA_WORKER_2 0"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 1
done
