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

set_config "master/src/master.config"   "ALGORITMO_PLANIFICACION" "FIFO"
set_config "master/src/master.config"   "TIEMPO_AGING" "0"

set_config "worker/src/worker.config"   "TAM_MEMORIA" "256"
set_config "worker/src/worker.config"   "RETARDO_MEMORIA" "25"
set_config "worker/src/worker.config"   "ALGORITMO_REEMPLAZO" "LRU"

set_config "storage/src/storage.config" "RETARDO_OPERACION" "50"
set_config "storage/src/storage.config" "RETARDO_ACCESO_BLOQUE" "50"
set_config "storage/src/storage.config" "FRESH_START" "TRUE"

set_config "storage/superblock.config"           "FS_SIZE" "65536"
set_config "storage/superblock.config"           "BLOCK_SIZE" "16"

echo "Iniciando módulos..."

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
