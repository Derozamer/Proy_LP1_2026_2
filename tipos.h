#ifndef TIPOS_H
#define TIPOS_H

#define MAX_NOMBRE_ESCENARIO 128

typedef enum {
    POLITICA_PERDER = 0,
    POLITICA_PENDIENTE = 1
} PoliticaFaltantes;

typedef struct {
    int horizonte;
    int dt;
    int ipt_inicial;
    int politica;
    int num_estaciones;
    int num_intervalos;
    int *demanda;
} EscenarioConfig;

typedef struct {
    int estacion; /* Indice 0-based */
    int inicio;
    int fin;
} FallaVentana;

typedef struct {
    int id; /* Indice 1-based */
    int maquinas;
    int tiempo_proceso;
    int cap_buffer; /* 0 = ilimitado (buffer de salida hacia la siguiente estacion) */
} Estacion;

typedef struct {
    int num_estaciones;
    Estacion *lista;
    int num_fallas;
    FallaVentana *fallas;
} SistemaEstaciones;

typedef struct {
    int t;
    int produccion_intervalo;
    int ipt;
    int wip_total;
    int demanda_intervalo;
    int despachado;
    int faltante;
} RegistroIntervalo;

typedef struct {
    int id_estacion;
    int maquinas;
    int tiempo_proceso;
    int cap_buffer;
    int unidades_procesadas;
    int tiempo_falla;
    double cap_nominal;
    double disponibilidad;
    double cap_efectiva;
    double utilizacion;
} IndicadorEstacion;

typedef struct {
    char nombre_escenario[MAX_NOMBRE_ESCENARIO];
    int horizonte;
    int dt;
    int ipt_inicial;
    int politica;
    int num_estaciones;
    int num_intervalos;

    int unidades_producidas;
    int ipt_final;
    int despachado_total;
    double wip_promedio;
    int demanda_total;
    int demanda_insatisfecha;
    double nivel_servicio;
    double throughput;
    int id_cuello_botella;

    IndicadorEstacion *por_estacion;
    RegistroIntervalo *historial;
} ResultadoSimulacion;

void liberar_resultado(ResultadoSimulacion *res);

#endif /* TIPOS_H */
