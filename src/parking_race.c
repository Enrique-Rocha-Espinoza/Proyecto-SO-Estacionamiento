/*
 * parking_race.c -- Version BUGGY que demuestra RACE CONDITION.
 *
 * Diferencia con parking.c:
 *   - NO se usa mutex_mapa al buscar/reservar cajon
 *   - Se inserta un usleep entre "leer libre" y "marcar ocupado" para
 *     forzar que la race condition aparezca casi siempre.
 *
 * Resultado esperado: dos o mas autos quedan asignados al MISMO cajon.
 * Eso es justamente lo que la sincronizacion correcta evita.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include "common.h"

int mapa[CAP_TOTAL];

static sem_t sem_general, sem_preferencial, sem_moto;
static pthread_mutex_t mutex_caseta = PTHREAD_MUTEX_INITIALIZER;

/* Registro de colisiones: para cada cajon, lista de ids que lo ocuparon */
#define MAX_COLISIONES 16
static int ocupantes[CAP_TOTAL][MAX_COLISIONES];
static int n_ocupantes[CAP_TOTAL];
static pthread_mutex_t mutex_log = PTHREAD_MUTEX_INITIALIZER;

static sem_t* sem_de(tipo_t t) {
    if (t == TIPO_GENERAL) return &sem_general;
    if (t == TIPO_PREFERENCIAL) return &sem_preferencial;
    return &sem_moto;
}

/* Reserva SIN proteccion. Inserta un usleep entre lectura y escritura
   para amplificar la ventana de race. */
static int reservar_cajon_inseguro(int id, tipo_t t) {
    for (int i = inicio_categoria(t); i < fin_categoria(t); i++) {
        if (mapa[i] == -1) {
            /* === VENTANA DE RACE === */
            usleep(100);  /* otro hilo puede leer "libre" aqui tambien */
            mapa[i] = id;
            return i;
        }
    }
    return -1;
}

static void* hilo_auto(void* arg) {
    auto_t* a = (auto_t*)arg;

    sem_wait(sem_de(a->tipo));

    pthread_mutex_lock(&mutex_caseta);
    usleep(2000);
    pthread_mutex_unlock(&mutex_caseta);

    /* SIN mutex_mapa: aqui esta el bug a proposito */
    int cajon = reservar_cajon_inseguro(a->id, a->tipo);

    if (cajon >= 0) {
        /* Registramos quien intento ocupar este cajon (esto si protegido,
           para que el log de evidencia sea confiable) */
        pthread_mutex_lock(&mutex_log);
        if (n_ocupantes[cajon] < MAX_COLISIONES)
            ocupantes[cajon][n_ocupantes[cajon]++] = a->id;
        pthread_mutex_unlock(&mutex_log);
    }

    usleep(a->estancia_ms * 1000);

    /* Liberacion tambien sin proteccion */
    if (cajon >= 0) mapa[cajon] = -1;

    sem_post(sem_de(a->tipo));
    free(a);
    return NULL;
}

int main(int argc, char** argv) {
    int n_autos = (argc > 1) ? atoi(argv[1]) : 80;
    unsigned semilla = (argc > 2) ? (unsigned)atoi(argv[2]) : (unsigned)time(NULL);
    srand(semilla);

    printf("=== Simulador BUGGY (sin mutex en el mapa) ===\n");
    printf("Se espera observar RACE CONDITION: dos autos en el mismo cajon.\n\n");

    for (int i = 0; i < CAP_TOTAL; i++) { mapa[i] = -1; n_ocupantes[i] = 0; }
    sem_init(&sem_general,      0, CAP_GENERAL);
    sem_init(&sem_preferencial, 0, CAP_PREFERENCIAL);
    sem_init(&sem_moto,         0, CAP_MOTO);

    pthread_t* hilos = malloc(sizeof(pthread_t) * n_autos);
    for (int i = 0; i < n_autos; i++) {
        auto_t* a = malloc(sizeof(auto_t));
        a->id = i;
        int r = rand() % 100;
        if (r < 60)      a->tipo = TIPO_GENERAL;
        else if (r < 80) a->tipo = TIPO_MOTO;
        else             a->tipo = TIPO_PREFERENCIAL;
        a->estancia_ms = 50 + rand() % 100;
        pthread_create(&hilos[i], NULL, hilo_auto, a);
        /* sin sleep entre creaciones: maxima concurrencia */
    }
    for (int i = 0; i < n_autos; i++) pthread_join(hilos[i], NULL);
    free(hilos);

    /* Analisis: cuantos cajones fueron ocupados por mas de un auto */
    int colisiones = 0;
    printf("\n=== Reporte de colisiones (race condition) ===\n");
    for (int i = 0; i < CAP_TOTAL; i++) {
        if (n_ocupantes[i] > 1) {
            colisiones++;
            printf("Cajon %2d ocupado simultaneamente por autos:", i);
            for (int j = 0; j < n_ocupantes[i]; j++)
                printf(" %d", ocupantes[i][j]);
            printf("\n");
        }
    }
    printf("\nTotal de cajones con colision: %d / %d\n", colisiones, CAP_TOTAL);
    if (colisiones > 0)
        printf(">>> RACE CONDITION CONFIRMADA: la version sin mutex falla.\n");
    else
        printf(">>> No se observo colision en esta corrida (re-ejecuta).\n");

    sem_destroy(&sem_general);
    sem_destroy(&sem_preferencial);
    sem_destroy(&sem_moto);
    return 0;
}
