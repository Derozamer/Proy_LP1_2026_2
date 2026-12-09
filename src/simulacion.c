#include "simulacion.h"
#include "estaciones.h"
#include "indicadores.h"
#include "inventario.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int min3(int a, int b, int c) {
    int m = (a < b) ? a : b;
    return (m < c) ? m : c;
}

int ejecutar_simulacion(const char *nombre_escenario,
                        const EscenarioConfig *cfg,
                        const SistemaEstaciones *sis,
                        ResultadoSimulacion *res) {
    EstadoInventario inv;
    double *residuos = NULL;
    int *q_estacion = NULL;
    int *t_falla_estacion = NULL;
    long long suma_wip = 0;
    int k, i;

    memset(res, 0, sizeof(ResultadoSimulacion));
    snprintf(res->nombre_escenario, sizeof(res->nombre_escenario), "%s", nombre_escenario);
    res->horizonte = cfg->horizonte;
    res->dt = cfg->dt;
    res->ipt_inicial = cfg->ipt_inicial;
    res->politica = cfg->politica;
    res->num_estaciones = sis->num_estaciones;
    res->num_intervalos = cfg->num_intervalos;

    res->por_estacion = (IndicadorEstacion *)calloc((size_t)sis->num_estaciones, sizeof(IndicadorEstacion));
    res->historial = (RegistroIntervalo *)calloc((size_t)cfg->num_intervalos, sizeof(RegistroIntervalo));
    residuos = (double *)calloc((size_t)sis->num_estaciones, sizeof(double));
    q_estacion = (int *)calloc((size_t)sis->num_estaciones, sizeof(int));
    t_falla_estacion = (int *)calloc((size_t)sis->num_estaciones, sizeof(int));

    if (!res->por_estacion || !res->historial || !residuos || !q_estacion || !t_falla_estacion) {
        fprintf(stderr, "[Error] Memoria insuficiente para ejecutar la simulacion.\n");
        free(residuos);
        free(q_estacion);
        free(t_falla_estacion);
        liberar_resultado(res);
        return 30;
    }

    if (inicializar_inventario(&inv, sis->num_estaciones, cfg->ipt_inicial) != 0) {
        fprintf(stderr, "[Error] Memoria insuficiente al inicializar inventario.\n");
        free(residuos);
        free(q_estacion);
        free(t_falla_estacion);
        liberar_resultado(res);
        return 30;
    }

    /* Bucle principal por intervalos de tiempo discretos */
    for (k = 0; k < cfg->num_intervalos; k++) {
        int t = k * cfg->dt;
        int prod_intervalo = 0;
        int desp_t = 0;
        int falt_t = 0;
        int wip_tot;

        /* Regla 2: Se procesa de la ultima estacion (n) a la primera (1) */
        for (i = sis->num_estaciones - 1; i >= 0; i--) {
            int disp = esta_estacion_disponible(sis, i, t);
            int cap;
            int wip_in;
            int esp_out;
            int proc;

            if (!disp) {
                cap = 0;
                t_falla_estacion[i] += cfg->dt;
            } else {
                cap = calcular_capacidad_intervalo(&sis->lista[i], disp, cfg->dt, &residuos[i]);
            }

            wip_in = obtener_wip_entrada(&inv, i);
            esp_out = calcular_espacio_salida(&inv, sis, i);
            proc = min3(cap, wip_in, esp_out);

            transferir_unidades(&inv, i, proc, &prod_intervalo);
            q_estacion[i] += proc;
        }

        /* Atencion de demanda al final del intervalo */
        atender_demanda_intervalo(&inv, cfg->demanda[k], cfg->politica, &desp_t, &falt_t);

        wip_tot = calcular_wip_total(&inv);
        suma_wip += wip_tot;

        res->unidades_producidas += prod_intervalo;
        res->demanda_total += cfg->demanda[k];
        res->despachado_total += desp_t;

        res->historial[k].t = t;
        res->historial[k].produccion_intervalo = prod_intervalo;
        res->historial[k].ipt = inv.ipt;
        res->historial[k].wip_total = wip_tot;
        res->historial[k].demanda_intervalo = cfg->demanda[k];
        res->historial[k].despachado = desp_t;
        res->historial[k].faltante = falt_t;
    }

    res->ipt_final = inv.ipt;
    res->wip_promedio = (cfg->num_intervalos > 0)
                            ? ((double)suma_wip / (double)cfg->num_intervalos)
                            : 0.0;

    /* Regla 10: Verificacion de conservacion de unidades */
    if ((res->ipt_inicial + res->unidades_producidas) != (res->ipt_final + res->despachado_total)) {
        fprintf(stderr,
                "[Error Interno] Falla de conservacion de inventario: IPT_ini(%d) + P(%d) != IPT_fin(%d) + Desp(%d)\n",
                res->ipt_inicial, res->unidades_producidas,
                res->ipt_final, res->despachado_total);
        liberar_inventario(&inv);
        free(residuos);
        free(q_estacion);
        free(t_falla_estacion);
        liberar_resultado(res);
        return 31;
    }

    /* Cargar datos base por estacion antes de calcular metricas */
    for (i = 0; i < sis->num_estaciones; i++) {
        res->por_estacion[i].id_estacion = sis->lista[i].id;
        res->por_estacion[i].maquinas = sis->lista[i].maquinas;
        res->por_estacion[i].tiempo_proceso = sis->lista[i].tiempo_proceso;
        res->por_estacion[i].cap_buffer = sis->lista[i].cap_buffer;
        res->por_estacion[i].unidades_procesadas = q_estacion[i];
        res->por_estacion[i].tiempo_falla = t_falla_estacion[i];
    }

    liberar_inventario(&inv);
    free(residuos);
    free(q_estacion);
    free(t_falla_estacion);

    /* Casos de uso incluidos: Calcular indicadores e Identificar cuello de botella */
    calcular_indicadores(res);

    return 0;
}

void liberar_resultado(ResultadoSimulacion *res) {
    if (!res) return;
    free(res->por_estacion);
    free(res->historial);
    res->por_estacion = NULL;
    res->historial = NULL;
}
