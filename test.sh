#!/bin/bash

declare -a modules=(
    "./query_control/bin/query_control query_control/src/query.config STORAGE_5 0"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 1
done
