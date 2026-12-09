#ifndef ESTACIONES_H
#define ESTACIONES_H

#include "tipos.h"

/*
 * Retorna 1 si la estacion (indice 0-based) esta operativa en el instante t,
 * o 0 si se encuentra dentro de una ventana de falla [inicio, fin).
 */
int esta_estacion_disponible(const SistemaEstaciones *sis, int idx_estacion, int t);

/*
 * Calcula las unidades enteras que puede procesar la estacion en el intervalo dt,
 * acumulando el residuo fraccionario de (maquinas * dt / tiempo_proceso).
 */
int calcular_capacidad_intervalo(const Estacion *est, int disponible, int dt, double *residuo);

/*
 * Libera la memoria dinamica de estaciones y ventanas de falla.
 */
void liberar_estaciones(SistemaEstaciones *sis);

#endif /* ESTACIONES_H */
