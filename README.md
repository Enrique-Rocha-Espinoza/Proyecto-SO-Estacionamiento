# Proyecto de Sistemas Operativos — Estacionamiento Inteligente

Universidad de las Américas Puebla — Primavera 2026  
**Integrantes:** Enrique Rocha Espinoza (172691), Mariana Raquel González Zozaya (173260)

Simulador concurrente de un estacionamiento inteligente con tres tipos de cajones (generales, preferenciales, motos), implementado en C con **pthreads**, **semáforos POSIX** y **mutex**.

## Fenómenos de SO demostrados

El proyecto incluye **4 módulos ejecutables**, cada uno con su experimento reproducible:

| Módulo | Qué demuestra |
|---|---|
| `parking` | Versión correcta: sincronización completa, sin race conditions ni deadlocks |
| `parking_race` | Race condition: dos o más autos asignados al mismo cajón al quitar el mutex del mapa |
| `parking_deadlock` | Deadlock: orden de adquisición invertido entre dos mutex, detectado por un watchdog |
| `parking_starvation` | Starvation: comparativa de espera de los preferenciales con un solo semáforo (naive) vs. un semáforo por categoría |

## Dependencias

- Linux (probado en Ubuntu 22.04 / 24.04)
- `gcc` con soporte para C99 y `-pthread`
- `make`
- `bash` (para los scripts)

Instalación en Debian/Ubuntu:
```bash
sudo apt-get install build-essential
```

## Compilación

```bash
cd src
make
```
Esto produce 4 ejecutables en `bin/`: `parking`, `parking_race`, `parking_deadlock`, `parking_starvation`.

Para limpiar:
```bash
make clean
```

## Ejecución

### Opción rápida: corre los 4 experimentos
```bash
bash scripts/run_all.sh
```
Los logs quedan en `results/logs/`.

### Experimentos individuales

**1. Versión correcta** (`scripts/run_demo.sh`)
```bash
bash scripts/run_demo.sh 50 42   # 50 autos, semilla 42
```
Resultado esperado: todos los autos atendidos, todos los cajones libres al final.

**2. Race condition** (`scripts/run_race.sh`)
```bash
bash scripts/run_race.sh 80 7    # 80 autos, semilla 7
```
Resultado esperado: lista de cajones con más de un auto ocupándolos simultáneamente.

**3. Deadlock** (`scripts/run_deadlock.sh`)
```bash
bash scripts/run_deadlock.sh 6   # 6 hilos
```
Resultado esperado: el watchdog detecta que ningún hilo avanza durante 3 segundos. El `timeout` del script garantiza que no se cuelgue indefinidamente.

**4. Starvation** (`scripts/run_starvation.sh`)
```bash
bash scripts/run_starvation.sh 200 10   # 200 generales + 10 preferenciales
```
Resultado esperado: la espera promedio de los preferenciales en el modelo correcto es aproximadamente **10× menor** que en el modelo naive.

## Estructura del repositorio

```
project/
├── src/
│   ├── common.h
│   ├── parking.c              # version correcta
│   ├── parking_race.c         # demuestra race condition
│   ├── parking_deadlock.c     # demuestra deadlock
│   ├── parking_starvation.c   # demuestra starvation
│   └── Makefile
├── scripts/
│   ├── run_all.sh
│   ├── run_demo.sh
│   ├── run_race.sh
│   ├── run_deadlock.sh
│   └── run_starvation.sh
├── results/
│   └── logs/                  # se llena al ejecutar los scripts
├── bin/                       # generado por make (ignorado por git)
└── README.md
```

## Mecanismos de sincronización (resumen)

- **Semáforos contadores** (`sem_t`): uno por categoría de cajón, inicializados con la capacidad (20 / 5 / 10).
- **Mutex** (`pthread_mutex_t`):
  - `mutex_caseta`: serializa el cruce de la caseta de entrada/salida.
  - `mutex_mapa`: protege la bitácora de qué cajón está ocupado.
- **Orden fijo de adquisición** (versión correcta): `sem_wait(categoría) → lock(caseta) → lock(mapa)`. Nunca se invierte. Esto es lo que `parking_deadlock` rompe a propósito para mostrar el problema.
