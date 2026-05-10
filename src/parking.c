/*
 * parking.c -- Simulador de estacionamiento inteligente (VERSION CORRECTA)
 *
 * Demuestra:
 *   - Semaforos contadores por categoria de cajon
 *   - Mutex para caseta (entrada/salida) y mapa de cajones
 *   - Orden fijo de adquisicion para evitar deadlock:
 *       (1) sem_wait(semaforo_categoria)
 *       (2) pthread_mutex_lock(&mutex_caseta)
 *       (3) pthread_mutex_lock(&mutex_mapa)
 *
 * Uso: ./parking [N_autos] [semilla]
 *   N_autos por defecto: 80
 *   semilla por defecto: time(NULL)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include "common.h"

/* ---------- Estado global ---------- */
int mapa[CAP_TOTAL];

static sem_t sem_general;
static sem_t sem_preferencial;
static sem_t sem_moto;

static pthread_mutex_t mutex_caseta = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mutex_mapa   = PTHREAD_MUTEX_INITIALIZER;

/* Contadores para verificacion al final */
static int total_atendidos = 0;
static pthread_mutex_t mutex_stats = PTHREAD_MUTEX_INITIALIZER;

/* ---------- Helpers ---------- */
static sem_t* sem_de(tipo_t t) {
    if (t == TIPO_GENERAL) return &sem_general;
    if (t == TIPO_PREFERENCIAL) return &sem_preferencial;
    return &sem_moto;
}

/* Busca y reserva el primer cajon libre de la categoria.
   DEBE llamarse con mutex_mapa tomado. */
static int reservar_cajon(int id, tipo_t t) {
    int i;
    for (i = inicio_categoria(t); i < fin_categoria(t); i++) {
        if (mapa[i] == -1) {
            mapa[i] = id;
            return i;
        }
    }
    return -1;  /* no deberia pasar si el semaforo se respeta */
}

/* Libera el cajon. Llamar con mutex_mapa tomado. */
static void liberar_cajon(int cajon) {
    mapa[cajon] = -1;
}

/* ---------- Hilo auto ---------- */
static void* hilo_auto(void* arg) {
    auto_t* a = (auto_t*)arg;

    printf("[Auto %3d %s] llega y solicita cajon\n",
           a->id, nombre_tipo(a->tipo));
    fflush(stdout);

    /* (1) Espera disponibilidad de su categoria */
    sem_wait(sem_de(a->tipo));

    /* (2) Pasa por la caseta (registro de entrada) */
    pthread_mutex_lock(&mutex_caseta);
    printf("[Auto %3d %s] cruza caseta de ENTRADA\n",
           a->id, nombre_tipo(a->tipo));
    fflush(stdout);
    /* simulamos un pequenio tiempo de registro */
    usleep(5000);
    pthread_mutex_unlock(&mutex_caseta);

    /* (3) Reserva un cajon especifico en el mapa */
    pthread_mutex_lock(&mutex_mapa);
    int cajon = reservar_cajon(a->id, a->tipo);
    pthread_mutex_unlock(&mutex_mapa);

    if (cajon < 0) {
        /* defensa: nunca deberia ocurrir si el semaforo va parejo con el mapa */
        fprintf(stderr, "[ERROR] Auto %d %s pasa el semaforo pero no encuentra cajon\n",
                a->id, nombre_tipo(a->tipo));
        sem_post(sem_de(a->tipo));
        free(a);
        return NULL;
    }

    printf("[Auto %3d %s] ESTACIONADO en cajon %2d (estancia %d ms)\n",
           a->id, nombre_tipo(a->tipo), cajon, a->estancia_ms);
    fflush(stdout);

    /* Estancia */
    usleep(a->estancia_ms * 1000);

    /* Salida: liberar cajon + cruzar caseta */
    pthread_mutex_lock(&mutex_mapa);
    liberar_cajon(cajon);
    pthread_mutex_unlock(&mutex_mapa);

    pthread_mutex_lock(&mutex_caseta);
    printf("[Auto %3d %s] cruza caseta de SALIDA (libera cajon %2d)\n",
           a->id, nombre_tipo(a->tipo), cajon);
    fflush(stdout);
    usleep(5000);
    pthread_mutex_unlock(&mutex_caseta);

    sem_post(sem_de(a->tipo));

    pthread_mutex_lock(&mutex_stats);
    total_atendidos++;
    pthread_mutex_unlock(&mutex_stats);

    free(a);
    return NULL;
}

/* ---------- Main ---------- */
int main(int argc, char** argv) {
    int n_autos = (argc > 1) ? atoi(argv[1]) : 80;
    unsigned semilla = (argc > 2) ? (unsigned)atoi(argv[2]) : (unsigned)time(NULL);
    srand(semilla);

    printf("=== Simulador de estacionamiento (VERSION CORRECTA) ===\n");
    printf("Capacidades: generales=%d, preferenciales=%d, motos=%d\n",
           CAP_GENERAL, CAP_PREFERENCIAL, CAP_MOTO);
    printf("Numero de autos: %d  |  semilla: %u\n\n", n_autos, semilla);

    /* Inicializa mapa */
    for (int i = 0; i < CAP_TOTAL; i++) mapa[i] = -1;

    /* Inicializa semaforos */
    sem_init(&sem_general,      0, CAP_GENERAL);
    sem_init(&sem_preferencial, 0, CAP_PREFERENCIAL);
    sem_init(&sem_moto,         0, CAP_MOTO);

    /* Crea hilos con llegadas escalonadas (rand) y tipos aleatorios */
    pthread_t* hilos = malloc(sizeof(pthread_t) * n_autos);
    for (int i = 0; i < n_autos; i++) {
        auto_t* a = malloc(sizeof(auto_t));
        a->id = i;
        int r = rand() % 100;
        if (r < 60)      a->tipo = TIPO_GENERAL;        /* 60% */
        else if (r < 80) a->tipo = TIPO_MOTO;           /* 20% */
        else             a->tipo = TIPO_PREFERENCIAL;   /* 20% */
        a->estancia_ms = 100 + rand() % 400;            /* 100-500 ms */

        pthread_create(&hilos[i], NULL, hilo_auto, a);
        usleep((rand() % 30) * 1000);                   /* llegada escalonada */
    }

    /* Espera a todos */
    for (int i = 0; i < n_autos; i++) pthread_join(hilos[i], NULL);
    free(hilos);

    /* Verificacion final */
    printf("\n=== Resumen ===\n");
    printf("Autos atendidos: %d / %d\n", total_atendidos, n_autos);
    int libres = 0;
    for (int i = 0; i < CAP_TOTAL; i++) if (mapa[i] == -1) libres++;
    printf("Cajones libres al final: %d / %d %s\n",
           libres, CAP_TOTAL,
           (libres == CAP_TOTAL) ? "(OK)" : "(ERROR: cajones colgados)");

    sem_destroy(&sem_general);
    sem_destroy(&sem_preferencial);
    sem_destroy(&sem_moto);
    return 0;
}
