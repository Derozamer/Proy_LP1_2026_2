#ifndef SIMULACION_H
#define SIMULACION_H

#include "tipos.h"

/*
 * Ejecuta la simulacion discreta por intervalos, verifica la conservacion
 * de inventario (Regla 10) e incluye el calculo de indicadores y cuello de botella.
 * Retorna 0 en exito, != 0 en error.
 */
int ejecutar_simulacion(const char *nombre_escenario,
                        const EscenarioConfig *cfg,
                        const SistemaEstaciones *sis,
                        ResultadoSimulacion *res);

#endif /* SIMULACION_H */
