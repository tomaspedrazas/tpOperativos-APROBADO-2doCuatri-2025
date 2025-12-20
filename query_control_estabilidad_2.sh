#!/bin/bash

declare -a modules=(
    "./worker/bin/worker worker/src/pruebas_estabilidad_worker_3.config 50"
    "./worker/bin/worker worker/src/pruebas_estabilidad_worker_4.config 51"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 1
done
