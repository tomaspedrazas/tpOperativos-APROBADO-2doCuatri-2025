#!/bin/bash

# === Función de configuración ===
set_config() {
    local file="$1"
    local key="$2"
    local value="$3"

    if grep -q "^$key=" "$file"; then
        sed -i "s|^$key=.*|$key=$value|" "$file"
    else
        echo "$key=$value" >> "$file"
    fi
}

echo "Aplicando configuraciones..."

set_config "master/src/master.config"   "ALGORITMO_PLANIFICACION" "PRIORIDADES"
set_config "master/src/master.config"   "TIEMPO_AGING" "500"

set_config "worker/src/worker.config"   "TAM_MEMORIA" "1024"
set_config "worker/src/worker.config"   "RETARDO_MEMORIA" "50"
set_config "worker/src/worker.config"   "ALGORITMO_REEMPLAZO" "LRU"

set_config "worker/src/worker1.config"   "TAM_MEMORIA" "1024"
set_config "worker/src/worker1.config"   "RETARDO_MEMORIA" "50"
set_config "worker/src/worker1.config"   "ALGORITMO_REEMPLAZO" "CLOCK-M"

set_config "storage/src/storage.config" "RETARDO_OPERACION" "25"
set_config "storage/src/storage.config" "RETARDO_ACCESO_BLOQUE" "25"
set_config "storage/src/storage.config" "FRESH_START" "FALSE"

set_config "storage/superblock.config"           "FS_SIZE" "65536"
set_config "storage/superblock.config"           "BLOCK_SIZE" "16"

echo "Iniciando módulos..."

declare -a modules=(
    "cd storage/bin && ./storage ../src/storage.config"
    "cd master/bin && ./master"
    "./worker/bin/worker worker/src/worker.config 48"
    "./worker/bin/worker worker/src/worker1.config 49"
    "./query_control/bin/query_control query_control/src/query.config AGING_1 4"
    "./query_control/bin/query_control query_control/src/query.config AGING_2 3"
    "./query_control/bin/query_control query_control/src/query.config AGING_3 5"
    "./query_control/bin/query_control query_control/src/query.config AGING_4 1"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 0.1
done
