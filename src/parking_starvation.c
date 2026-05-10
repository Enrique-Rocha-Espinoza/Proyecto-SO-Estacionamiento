/*
 * parking_starvation.c -- Demuestra STARVATION y como se evita.
 *
 * Escenario:
 *   Modelo NAIVE: un solo semaforo de CAP_TOTAL plazas para TODOS los autos.
 *                 Bajo carga alta de generales, los preferenciales (que son
 *                 pocos y llegan menos) esperan muchisimo o se quedan
 *                 colgados sin entrar dentro del tiempo de simulacion.
 *
 *   Modelo CORRECTO: un semaforo por categoria (como en parking.c).
 *                    Los preferenciales tienen sus 5 plazas reservadas
 *                    y nunca compiten contra los generales.
 *
 * El programa corre AMBOS modelos en secuencia con la misma carga y mide
 * el tiempo promedio de espera de los preferenciales.
 *
 * Uso: ./parking_starvation [N_generales] [N_preferenciales]
 *   defecto: 200 generales y 10 preferenciales
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include "common.h"

int mapa[CAP_TOTAL];  /* no se usa aqui, pero el header lo declara extern */

typedef struct {
    int id;
    tipo_t tipo;
    long espera_us;        /* lo llena el hilo: cuanto tardo en obtener cajon */
    int estancia_ms;
} medicion_t;

/* ==================== MODELO NAIVE (un solo semaforo) ==================== */
static sem_t sem_unico;

static void* hilo_naive(void* arg) {
    medicion_t* m = (medicion_t*)arg;
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    sem_wait(&sem_unico);

    clock_gettime(CLOCK_MONOTONIC, &t1);
    m->espera_us = (t1.tv_sec - t0.tv_sec) * 1000000L
                 + (t1.tv_nsec - t0.tv_nsec) / 1000L;

    usleep(m->estancia_ms * 1000);
    sem_post(&sem_unico);
    return NULL;
}

/* ==================== MODELO CORRECTO (semaforo por categoria) ==================== */
static sem_t sem_general_ok;
static sem_t sem_preferencial_ok;

static sem_t* sem_ok_de(tipo_t t) {
    if (t == TIPO_PREFERENCIAL) return &sem_preferencial_ok;
    return &sem_general_ok;
}

static void* hilo_ok(void* arg) {
    medicion_t* m = (medicion_t*)arg;
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    sem_wait(sem_ok_de(m->tipo));

    clock_gettime(CLOCK_MONOTONIC, &t1);
    m->espera_us = (t1.tv_sec - t0.tv_sec) * 1000000L
                 + (t1.tv_nsec - t0.tv_nsec) / 1000L;

    usleep(m->estancia_ms * 1000);
    sem_post(sem_ok_de(m->tipo));
    return NULL;
}

/* ==================== Runner ==================== */
static void correr_experimento(const char* nombre,
                               void* (*fn)(void*),
                               medicion_t* meds,
                               int n_gen, int n_pref) {
    int total = n_gen + n_pref;
    pthread_t* hilos = malloc(sizeof(pthread_t) * total);

    printf("\n--- Corriendo modelo: %s ---\n", nombre);

    /* Lanzar primero los generales (saturan), despues los preferenciales.
       Esto simula el peor caso del modelo naive. */
    for (int i = 0; i < n_gen; i++) {
        pthread_create(&hilos[i], NULL, fn, &meds[i]);
    }
    usleep(20000); /* dejar que los generales tomen ventaja */
    for (int i = 0; i < n_pref; i++) {
        pthread_create(&hilos[n_gen + i], NULL, fn, &meds[n_gen + i]);
    }
    for (int i = 0; i < total; i++) pthread_join(hilos[i], NULL);
    free(hilos);

    /* Promedio de espera por categoria */
    long sum_gen = 0, sum_pref = 0;
    long max_pref = 0;
    for (int i = 0; i < total; i++) {
        if (meds[i].tipo == TIPO_PREFERENCIAL) {
            sum_pref += meds[i].espera_us;
            if (meds[i].espera_us > max_pref) max_pref = meds[i].espera_us;
        } else {
            sum_gen += meds[i].espera_us;
        }
    }
    printf("  Espera promedio GENERAL       : %ld us\n", sum_gen / n_gen);
    printf("  Espera promedio PREFERENCIAL  : %ld us\n", sum_pref / n_pref);
    printf("  Espera maxima  PREFERENCIAL  : %ld us\n", max_pref);
}

int main(int argc, char** argv) {
    int n_gen  = (argc > 1) ? atoi(argv[1]) : 200;
    int n_pref = (argc > 2) ? atoi(argv[2]) : 10;

    printf("=== Experimento de STARVATION ===\n");
    printf("Carga: %d autos generales + %d preferenciales\n", n_gen, n_pref);
    printf("Capacidad total compartida (naive): %d\n", CAP_TOTAL);
    printf("Capacidad reservada preferencial (correcto): %d\n", CAP_PREFERENCIAL);

    int total = n_gen + n_pref;

    /* Preparamos mediciones identicas para ambos modelos */
    medicion_t* meds_naive = malloc(sizeof(medicion_t) * total);
    medicion_t* meds_ok    = malloc(sizeof(medicion_t) * total);

    srand(42);
    for (int i = 0; i < total; i++) {
        meds_naive[i].id = i;
        meds_naive[i].tipo = (i < n_gen) ? TIPO_GENERAL : TIPO_PREFERENCIAL;
        meds_naive[i].estancia_ms = 30 + rand() % 60;
        meds_naive[i].espera_us = 0;

        meds_ok[i] = meds_naive[i];  /* misma carga */
    }

    /* --- Naive --- */
    sem_init(&sem_unico, 0, CAP_TOTAL);
    correr_experimento("NAIVE (un solo semaforo, todos compiten)",
                       hilo_naive, meds_naive, n_gen, n_pref);
    sem_destroy(&sem_unico);

    /* --- Correcto --- */
    sem_init(&sem_general_ok,      0, CAP_GENERAL + CAP_MOTO); /* generales+motos juntos para mantener capacidad comparable */
    sem_init(&sem_preferencial_ok, 0, CAP_PREFERENCIAL);
    correr_experimento("CORRECTO (preferenciales con su propio semaforo)",
                       hilo_ok, meds_ok, n_gen, n_pref);
    sem_destroy(&sem_general_ok);
    sem_destroy(&sem_preferencial_ok);

    /* Conclusion */
    long sum_pref_naive = 0, sum_pref_ok = 0;
    for (int i = n_gen; i < total; i++) {
        sum_pref_naive += meds_naive[i].espera_us;
        sum_pref_ok    += meds_ok[i].espera_us;
    }
    long prom_naive = sum_pref_naive / n_pref;
    long prom_ok    = sum_pref_ok / n_pref;

    printf("\n=== Comparativa ===\n");
    printf("Espera promedio PREFERENCIAL  -- naive   : %ld us\n", prom_naive);
    printf("Espera promedio PREFERENCIAL  -- correcto: %ld us\n", prom_ok);
    if (prom_ok > 0) {
        printf("Factor de mejora: %.2fx\n", (double)prom_naive / (double)prom_ok);
    }
    printf("\n>>> La separacion por categoria evita que los preferenciales\n");
    printf("    sean retrasados por la saturacion de generales.\n");

    free(meds_naive); free(meds_ok);
    return 0;
}
