#!/bin/bash

declare -a modules=(
    "./worker/bin/worker worker/src/pruebas_estabilidad_worker_5.config 52"
    "./worker/bin/worker worker/src/pruebas_estabilidad_worker_6.config 53"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 1
done
