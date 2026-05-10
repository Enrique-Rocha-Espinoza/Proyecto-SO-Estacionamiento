#!/usr/bin/env bash
# Corre la version BUGGY (sin mutex en el mapa) y muestra colisiones.
set -e
cd "$(dirname "$0")/.."
mkdir -p results/logs
N=${1:-80}
SEMILLA=${2:-7}
echo "Ejecutando ./bin/parking_race $N $SEMILLA"
./bin/parking_race "$N" "$SEMILLA" | tee results/logs/race_condition.log
echo
echo "Log guardado en results/logs/race_condition.log"
