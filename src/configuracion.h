#ifndef CONFIGURACION_H
#define CONFIGURACION_H

#include "tipos.h"
#include <stddef.h>

/*
 * Registra la ruta del ejecutable (argv[0]) para resolver rutas relativas
 * aunque el programa se ejecute desde src/, output/ o una carpeta padre.
 */
void establecer_ruta_ejecutable(const char *argv0);

/*
 * Resuelve la ruta real de una carpeta de escenario buscando en:
 *  - la ruta indicada (y escenarios/<ruta>)
 *  - directorios relativos (../, ../../, P04_Simulador/)
 *  - rutas relativas al directorio del ejecutable (argv[0])
 * Retorna 1 si encontro un escenario valido (con escenario.txt) y escribe
 * la ruta resuelta en ruta_resuelta; retorna 0 si no se encontro.
 */
int resolver_ruta_escenario(const char *ruta_entrada, char *ruta_resuelta, size_t tam);

/*
 * Resuelve una ruta de salida CSV (por ejemplo "resultados/base.csv")
 * ajustando el prefijo al directorio raiz del proyecto si existe.
 */
void resolver_ruta_salida(const char *ruta_entrada, char *ruta_resuelta, size_t tam);

/*
 * Carga los 4 archivos de un escenario (escenario.txt, estaciones.txt,
 * fallas.txt y demanda.txt) e incluye automaticamente la validacion de datos.
 * Retorna 0 en caso de exito, o un codigo de error distinto de 0.
 */
int cargar_escenario_completo(const char *ruta_carpeta,
                              EscenarioConfig *cfg,
                              SistemaEstaciones *sis);

/*
 * Valida la consistencia logica y de rangos de la configuracion y estaciones.
 * Retorna 0 si todos los datos son validos, o un codigo de error != 0.
 */
int validar_datos(const EscenarioConfig *cfg, const SistemaEstaciones *sis);

/*
 * Libera la memoria dinamica asociada a la configuracion del escenario.
 */
void liberar_configuracion(EscenarioConfig *cfg);

#endif /* CONFIGURACION_H */
