#!/bin/bash

declare -a modules=(
    "cd storage/bin && ./storage ../src/storage.config"
    "cd master/bin && ./master"
    "./worker/bin/worker worker/src/worker.config 48"
    #"./worker/bin/worker worker/src/worker.config 49"
    "./query_control/bin/query_control query_control/src/query.config ESCRITURA_ARCHIVO_COMMITED 1"
    "./query_control/bin/query_control query_control/src/query.config FILE_EXISTENTE 1"
    "./query_control/bin/query_control query_control/src/query.config LECTURA_FUERA_DEL_LIMITE 1"
    "./query_control/bin/query_control query_control/src/query.config TAG_EXISTENTE 1"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 1
done
