#include "indicadores.h"
#include <math.h>

int identificar_cuello_botella(const ResultadoSimulacion *res) {
    int idx_cb = 0;
    int i;

    for (i = 1; i < res->num_estaciones; i++) {
        double u_actual = res->por_estacion[i].utilizacion;
        double u_mejor = res->por_estacion[idx_cb].utilizacion;

        if (u_actual > u_mejor + 1e-9) {
            idx_cb = i;
        } else if (fabs(u_actual - u_mejor) <= 1e-9) {
            /* Desempate: menor capacidad efectiva Cei */
            if (res->por_estacion[i].cap_efectiva < res->por_estacion[idx_cb].cap_efectiva) {
                idx_cb = i;
            }
        }
    }

    return res->por_estacion[idx_cb].id_estacion;
}

void calcular_indicadores(ResultadoSimulacion *res) {
    int i;
    double T = (double)res->horizonte;

    for (i = 0; i < res->num_estaciones; i++) {
        IndicadorEstacion *est = &res->por_estacion[i];
        double frac_disponible = (T - (double)est->tiempo_falla) / T;

        est->cap_nominal = (double)est->maquinas / (double)est->tiempo_proceso;
        est->disponibilidad = frac_disponible * 100.0;
        est->cap_efectiva = est->cap_nominal * frac_disponible;
        est->utilizacion = (((double)est->unidades_procesadas * (double)est->tiempo_proceso) /
                            (double)est->maquinas) / T * 100.0;
    }

    res->demanda_insatisfecha = res->demanda_total - res->despachado_total;
    if (res->demanda_total > 0) {
        res->nivel_servicio = ((double)(res->demanda_total - res->demanda_insatisfecha) /
                               (double)res->demanda_total) * 100.0;
    } else {
        res->nivel_servicio = 100.0;
    }

    res->throughput = (double)res->unidades_producidas / T;
    res->id_cuello_botella = identificar_cuello_botella(res);
}
