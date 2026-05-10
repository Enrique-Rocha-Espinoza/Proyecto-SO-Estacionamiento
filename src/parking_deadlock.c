/*
 * parking_deadlock.c -- Demuestra DEADLOCK por orden de adquisicion invertido.
 *
 * Diseño:
 *   - Hilos PARES: hacen lock(caseta) -> sleep -> lock(mapa)
 *   - Hilos IMPARES: hacen lock(mapa) -> sleep -> lock(caseta)
 *
 * Con esa inversion, al cabo de unos pocos hilos el sistema se traba:
 *   un hilo tiene caseta y espera mapa, otro tiene mapa y espera caseta.
 *
 * El programa imprime el estado cada segundo. Si despues de varios segundos
 * NINGUN hilo avanza, el deadlock esta confirmado.
 *
 * Uso: ./parking_deadlock [N_autos]  (defecto 6, suficiente para verlo)
 *
 * NOTA: este programa se queda colgado a proposito. Cortalo con Ctrl+C.
 *       El script run_deadlock.sh lo mata con timeout y guarda la salida.
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include "common.h"

int mapa[CAP_TOTAL];

static pthread_mutex_t mutex_caseta = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_mapa   = PTHREAD_MUTEX_INITIALIZER;

static volatile int autos_completados = 0;
static pthread_mutex_t mutex_stats = PTHREAD_MUTEX_INITIALIZER;

static void* hilo_orden_normal(void* arg) {
    int id = *(int*)arg;
    free(arg);

    printf("[Auto %d] intenta lock CASETA\n", id); fflush(stdout);
    pthread_mutex_lock(&mutex_caseta);
    printf("[Auto %d] tomo CASETA, espera 200 ms antes de MAPA\n", id); fflush(stdout);
    usleep(200000);

    printf("[Auto %d] intenta lock MAPA\n", id); fflush(stdout);
    pthread_mutex_lock(&mutex_mapa);
    printf("[Auto %d] tomo MAPA -- avanza\n", id); fflush(stdout);

    pthread_mutex_unlock(&mutex_mapa);
    pthread_mutex_unlock(&mutex_caseta);

    pthread_mutex_lock(&mutex_stats);
    autos_completados++;
    pthread_mutex_unlock(&mutex_stats);
    return NULL;
}

static void* hilo_orden_invertido(void* arg) {
    int id = *(int*)arg;
    free(arg);

    printf("[Auto %d] intenta lock MAPA (orden invertido)\n", id); fflush(stdout);
    pthread_mutex_lock(&mutex_mapa);
    printf("[Auto %d] tomo MAPA, espera 200 ms antes de CASETA\n", id); fflush(stdout);
    usleep(200000);

    printf("[Auto %d] intenta lock CASETA\n", id); fflush(stdout);
    pthread_mutex_lock(&mutex_caseta);
    printf("[Auto %d] tomo CASETA -- avanza\n", id); fflush(stdout);

    pthread_mutex_unlock(&mutex_caseta);
    pthread_mutex_unlock(&mutex_mapa);

    pthread_mutex_lock(&mutex_stats);
    autos_completados++;
    pthread_mutex_unlock(&mutex_stats);
    return NULL;
}

/* Hilo vigilante: imprime estado cada segundo */
static void* watchdog(void* arg) {
    int total = *(int*)arg;
    int ultimo = -1, sin_avance = 0;
    while (1) {
        sleep(1);
        int v;
        pthread_mutex_lock(&mutex_stats);
        v = autos_completados;
        pthread_mutex_unlock(&mutex_stats);
        printf(">>> [watchdog] %d/%d autos terminaron\n", v, total); fflush(stdout);
        if (v == total) {
            printf(">>> [watchdog] todos terminaron, no hubo deadlock esta vez\n");
            exit(0);
        }
        if (v == ultimo) {
            sin_avance++;
            if (sin_avance >= 3) {
                printf("\n>>> DEADLOCK DETECTADO: ningun hilo avanzo en 3 segundos.\n");
                printf(">>> Estado final: %d/%d autos completaron.\n", v, total);
                printf(">>> Esto demuestra por que la version correcta usa\n");
                printf("    siempre el mismo orden: caseta -> mapa.\n");
                exit(0);
            }
        } else {
            sin_avance = 0;
            ultimo = v;
        }
    }
    return NULL;
}

int main(int argc, char** argv) {
    int n_autos = (argc > 1) ? atoi(argv[1]) : 6;
    printf("=== Simulador con orden de adquisicion INVERTIDO ===\n");
    printf("Hilos pares  : lock(caseta) -> lock(mapa)\n");
    printf("Hilos impares: lock(mapa)   -> lock(caseta)\n");
    printf("Numero de autos: %d\n\n", n_autos);

    for (int i = 0; i < CAP_TOTAL; i++) mapa[i] = -1;

    pthread_t wd;
    pthread_create(&wd, NULL, watchdog, &n_autos);

    pthread_t* hilos = malloc(sizeof(pthread_t) * n_autos);
    for (int i = 0; i < n_autos; i++) {
        int* id = malloc(sizeof(int));
        *id = i;
        if (i % 2 == 0)
            pthread_create(&hilos[i], NULL, hilo_orden_normal, id);
        else
            pthread_create(&hilos[i], NULL, hilo_orden_invertido, id);
    }
    for (int i = 0; i < n_autos; i++) pthread_join(hilos[i], NULL);
    free(hilos);
    return 0;
}
