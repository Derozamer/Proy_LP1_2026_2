#ifndef INDICADORES_H
#define INDICADORES_H

#include "tipos.h"

/*
 * Calcula todos los indicadores globales y por estacion, e identifica
 * la estacion cuello de botella.
 */
void calcular_indicadores(ResultadoSimulacion *res);

/*
 * Retorna el ID (1-based) de la estacion cuello de botella:
 * Mayor utilizacion Ui; desempate por menor capacidad efectiva Cei.
 */
int identificar_cuello_botella(const ResultadoSimulacion *res);

#endif /* INDICADORES_H */
