INSTANCIAS=2

CONFIG="query_control/src/query.config"

echo "Iniciando módulos..."

declare -a modules=(
    "cd storage/bin && ./storage ../src/pruebas_estabilidad.config"
    "cd master/bin && ./master ../src/pruebas_estabilidad.config"
    "./worker/bin/worker worker/src/pruebas_estabilidad_worker_1.config 48"
    "./worker/bin/worker worker/src/pruebas_estabilidad_worker_2.config 49"
)

for cmd in "${modules[@]}"; do
    gnome-terminal -- bash -c "$cmd; exec bash"
    sleep 0.1
done

declare -a NOMBRES=("AGING_1" "AGING_2" "AGING_3")
declare -a PRIORIDAD=20

echo " Ejecutando $INSTANCIAS instancias de query_control con AGING_1..4"

for ((i=1; i<=INSTANCIAS; i++)); do
echo "---------------------------------------------"
echo "INICIANDO INSTANCIA $i"
echo "---------------------------------------------"

for idx in {0..2}; do
    NOMBRE="${NOMBRES[$idx]}"
    PRIORIDAD="$PRIORIDAD"

    echo "Lanzando ./query_control/bin/query_control $CONFIG $NOMBRE $PRIORIDAD"

    ./query_control/bin/query_control "$CONFIG" "$NOMBRE" "$PRIORIDAD" &
done

echo " Instancia $i lanzada"
sleep 0.2
done

echo ""
echo "---------------------------------------------"
echo "Monitoreando procesos query_control..."
echo "---------------------------------------------"

while true; do
    COUNT=$(pgrep -c query_control || echo 0)
    echo -ne "\rProcesos query_control activos: $COUNT"

    if [ "$COUNT" -eq 0 ]; then
        echo ""
        echo "Todos los procesos query_control han finalizado"
        break
    fi

    sleep 1
done