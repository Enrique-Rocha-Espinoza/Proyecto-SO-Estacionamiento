#!/usr/bin/env bash
# Corre el experimento de starvation comparando modelo naive vs correcto.
set -e
cd "$(dirname "$0")/.."
mkdir -p results/logs
N_GEN=${1:-200}
N_PREF=${2:-10}
echo "Ejecutando ./bin/parking_starvation $N_GEN $N_PREF"
./bin/parking_starvation "$N_GEN" "$N_PREF" | tee results/logs/starvation.log
echo
echo "Log guardado en results/logs/starvation.log"
