#!/usr/bin/env bash
# Corre la version con orden invertido. Se cuelga a proposito, por eso
# usamos timeout. El watchdog interno tambien detecta el deadlock.
set -e
cd "$(dirname "$0")/.."
mkdir -p results/logs
N=${1:-6}
echo "Ejecutando ./bin/parking_deadlock $N (con timeout de 10s)"
timeout 10 ./bin/parking_deadlock "$N" | tee results/logs/deadlock.log || true
echo
echo "Log guardado en results/logs/deadlock.log"
