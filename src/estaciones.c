#include "estaciones.h"
#include <stdlib.h>

int esta_estacion_disponible(const SistemaEstaciones *sis, int idx_estacion, int t) {
    int i;
    for (i = 0; i < sis->num_fallas; i++) {
        if (sis->fallas[i].estacion == idx_estacion) {
            if (sis->fallas[i].inicio <= t && t < sis->fallas[i].fin) {
                return 0;
            }
        }
    }
    return 1;
}

int calcular_capacidad_intervalo(const Estacion *est, int disponible, int dt, double *residuo) {
    double cap_total;
    int cap_entera;

    if (!disponible) {
        return 0;
    }

    cap_total = (*residuo) + ((double)(est->maquinas * dt)) / (double)est->tiempo_proceso;
    cap_entera = (int)(cap_total + 1e-9);
    *residuo = cap_total - (double)cap_entera;
    if (*residuo < 0.0) {
        *residuo = 0.0;
    }

    return cap_entera;
}

void liberar_estaciones(SistemaEstaciones *sis) {
    if (!sis) return;
    free(sis->lista);
    free(sis->fallas);
    sis->lista = NULL;
    sis->fallas = NULL;
    sis->num_estaciones = 0;
    sis->num_fallas = 0;
}
