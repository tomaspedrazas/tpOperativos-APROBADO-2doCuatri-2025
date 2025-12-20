INSTANCIAS=3

CONFIG="query_control/src/query.config"

declare -a NOMBRES=("AGING_1" "AGING_2" "AGING_3" "AGING_4")
declare -a PRIORIDADES=(4 3 5 1)

echo " Ejecutando $INSTANCIAS instancias de query_control con AGING_1..4"

for ((i=1; i<=INSTANCIAS; i++)); do
echo "---------------------------------------------"
echo "INICIANDO INSTANCIA $i"
echo "---------------------------------------------"

for idx in {0..3}; do
    NOMBRE="${NOMBRES[$idx]}"
    PRIORIDAD="${PRIORIDADES[$idx]}"

    echo "Lanzando ./query_control/bin/query_control $CONFIG $NOMBRE $PRIORIDAD"

    ./query_control/bin/query_control "$CONFIG" "$NOMBRE" "$PRIORIDAD" &
done

echo " Instancia $i lanzada"
sleep 0.1
done