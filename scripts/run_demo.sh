#!/usr/bin/env bash
# Corre la version CORRECTA del simulador y guarda el log.
set -e
cd "$(dirname "$0")/.."
mkdir -p results/logs
N=${1:-50}
SEMILLA=${2:-42}
echo "Ejecutando ./bin/parking $N $SEMILLA"
./bin/parking "$N" "$SEMILLA" | tee results/logs/demo_correcta.log
echo
echo "Log guardado en results/logs/demo_correcta.log"
