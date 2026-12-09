#ifndef REPORTES_H
#define REPORTES_H

#include "tipos.h"

void mostrar_resumen_consola(const ResultadoSimulacion *res);
void mostrar_detalle_intervalos(const ResultadoSimulacion *res);
void mostrar_graficos_barras_consola(const ResultadoSimulacion *res);
int exportar_indicadores_csv(const ResultadoSimulacion *res, const char *ruta_csv);
void comparar_escenarios_consola(const ResultadoSimulacion *resultados, int cantidad);

#endif /* REPORTES_H */
