#!/usr/bin/env bash
# Corre los 4 experimentos en orden.
set -e
cd "$(dirname "$0")/.."

echo "============================================"
echo "  1. DEMO de version correcta"
echo "============================================"
bash scripts/run_demo.sh 50 42

echo
echo "============================================"
echo "  2. RACE CONDITION (version sin mutex)"
echo "============================================"
bash scripts/run_race.sh 80 7

echo
echo "============================================"
echo "  3. DEADLOCK (orden de adquisicion invertido)"
echo "============================================"
bash scripts/run_deadlock.sh 6

echo
echo "============================================"
echo "  4. STARVATION (naive vs correcto)"
echo "============================================"
bash scripts/run_starvation.sh 200 10

echo
echo "Listo. Todos los logs estan en results/logs/"
