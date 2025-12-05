#!/bin/bash

declare -a modules=(
    "cd storage/bin && ./storage ../src/storage.config"
    "cd master/bin && ./master"
    "./worker/bin/worker worker/src/worker.config 48"
    "./worker/bin/worker worker/src/worker.config 49"
    "./query_control/bin/query_control query_control/src/query.config AGING_1 4"
    "./query_control/bin/query_control query_control/src/query.config AGING_2 3"
    "./query_control/bin/query_control query_control/src/query.config AGING_3 5"
    "./query_control/bin/query_control query_control/src/query.config AGING_4 1"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 1
done
