#!/bin/bash

echo "Iniciando módulos..."

declare -a modules=(
    "cd storage/bin && ./storage ../src/pruebas_planificacion_2.config"
    "cd master/bin && ./master ../src/pruebas_planificacion_2.config"
    "./worker/bin/worker worker/src/pruebas_planificacion_worker_1.config 48"
    "./worker/bin/worker worker/src/pruebas_planificacion_worker_2.config 49"
    "./query_control/bin/query_control query_control/src/query.config AGING_1 4"
    "./query_control/bin/query_control query_control/src/query.config AGING_2 3"
    "./query_control/bin/query_control query_control/src/query.config AGING_3 5"
    "./query_control/bin/query_control query_control/src/query.config AGING_4 1"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 0.1
done
