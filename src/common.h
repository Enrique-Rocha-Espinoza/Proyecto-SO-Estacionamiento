#ifndef COMMON_H
#define COMMON_H

#include <pthread.h>
#include <semaphore.h>

/* Capacidades del estacionamiento (segun la primera entrega) */
#define CAP_GENERAL       20
#define CAP_PREFERENCIAL   5
#define CAP_MOTO          10
#define CAP_TOTAL         (CAP_GENERAL + CAP_PREFERENCIAL + CAP_MOTO)

/* Tipos de vehiculo */
typedef enum {
    TIPO_GENERAL = 0,
    TIPO_PREFERENCIAL = 1,
    TIPO_MOTO = 2
} tipo_t;

/* Estructura que se le pasa a cada hilo (un auto) */
typedef struct {
    int id;
    tipo_t tipo;
    int estancia_ms;   /* cuanto tiempo se queda estacionado */
} auto_t;

/* Mapa de cajones: -1 si esta libre, id del auto si esta ocupado.
   Los rangos son:
     [0 .. CAP_GENERAL)                                  -> generales
     [CAP_GENERAL .. CAP_GENERAL+CAP_PREFERENCIAL)       -> preferenciales
     [CAP_GENERAL+CAP_PREFERENCIAL .. CAP_TOTAL)         -> motos
*/
extern int mapa[CAP_TOTAL];

/* Helpers para saber donde empieza cada categoria */
static inline int inicio_categoria(tipo_t t) {
    if (t == TIPO_GENERAL) return 0;
    if (t == TIPO_PREFERENCIAL) return CAP_GENERAL;
    return CAP_GENERAL + CAP_PREFERENCIAL;
}

static inline int fin_categoria(tipo_t t) {
    if (t == TIPO_GENERAL) return CAP_GENERAL;
    if (t == TIPO_PREFERENCIAL) return CAP_GENERAL + CAP_PREFERENCIAL;
    return CAP_TOTAL;
}

static inline const char* nombre_tipo(tipo_t t) {
    if (t == TIPO_GENERAL) return "GENERAL";
    if (t == TIPO_PREFERENCIAL) return "PREFER ";
    return "MOTO   ";
}

#endif
