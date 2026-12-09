#include "reportes.h"
#include <stdio.h>

void mostrar_resumen_consola(const ResultadoSimulacion *res) {
    int i;
    printf("\n====================================================================\n");
    printf(" RESUMEN DE SIMULACION: %s\n", res->nombre_escenario);
    printf("====================================================================\n");
    printf(" Horizonte (T)       : %d min | Intervalo (dt): %d min\n", res->horizonte, res->dt);
    printf(" IPT Inicial         : %d unid | Politica      : %s\n",
           res->ipt_inicial,
           (res->politica == POLITICA_PENDIENTE) ? "1 (Pendientes)" : "0 (Perdida)");
    printf("--------------------------------------------------------------------\n");
    printf(" Unidades Producidas : %d unid\n", res->unidades_producidas);
    printf(" Inventario Final IPT: %d unid\n", res->ipt_final);
    printf(" WIP Promedio        : %.2f unid\n", res->wip_promedio);
    printf(" Demanda Total       : %d unid\n", res->demanda_total);
    printf(" Unidades Despachadas: %d unid\n", res->despachado_total);
    printf(" Demanda Insatisfecha: %d unid\n", res->demanda_insatisfecha);
    printf(" Nivel de Servicio   : %.2f %%\n", res->nivel_servicio);
    printf(" Throughput          : %.4f unid/min\n", res->throughput);
    printf(" CUELLO DE BOTELLA   : Estacion %d\n", res->id_cuello_botella);
    printf("--------------------------------------------------------------------\n");
    printf(" Est | Maq | tp  | Buf | Proc (Q) | Falla | C_nom | Disp(%%) | C_ef  | Util(%%)\n");
    printf("--------------------------------------------------------------------\n");
    for (i = 0; i < res->num_estaciones; i++) {
        const IndicadorEstacion *e = &res->por_estacion[i];
        printf("  E%-2d| %3d | %3d | %3d | %8d | %4dm | %5.2f | %6.2f%% | %5.2f | %6.2f%%%s\n",
               e->id_estacion,
               e->maquinas,
               e->tiempo_proceso,
               e->cap_buffer,
               e->unidades_procesadas,
               e->tiempo_falla,
               e->cap_nominal,
               e->disponibilidad,
               e->cap_efectiva,
               e->utilizacion,
               (e->id_estacion == res->id_cuello_botella) ? " <-- CB" : "");
    }
    printf("====================================================================\n");
}

void mostrar_detalle_intervalos(const ResultadoSimulacion *res) {
    int k;
    printf("\n--- TRAZA DETALLADA POR INTERVALO (%s) ---\n", res->nombre_escenario);
    printf("  t  | Prod_t | IPT_fin | WIP_tot | Dem_t | Desp_t | Falt_t\n");
    printf("-----------------------------------------------------------\n");
    for (k = 0; k < res->num_intervalos; k++) {
        const RegistroIntervalo *r = &res->historial[k];
        printf(" %3d | %6d | %7d | %7d | %5d | %6d | %6d\n",
               r->t, r->produccion_intervalo, r->ipt,
               r->wip_total, r->demanda_intervalo, r->despachado, r->faltante);
    }
    printf("-----------------------------------------------------------\n");
}

void mostrar_graficos_barras_consola(const ResultadoSimulacion *res) {
    int i, j;
    int max_q = 1;
    const int ancho_max = 35;

    for (i = 0; i < res->num_estaciones; i++) {
        if (res->por_estacion[i].unidades_procesadas > max_q) {
            max_q = res->por_estacion[i].unidades_procesadas;
        }
    }

    printf("\n--- GRAFICO DE BARRAS: UTILIZACION POR ESTACION (%%) ---\n");
    for (i = 0; i < res->num_estaciones; i++) {
        const IndicadorEstacion *e = &res->por_estacion[i];
        int bloques = (int)((e->utilizacion / 100.0) * ancho_max + 0.5);
        if (bloques > ancho_max) bloques = ancho_max;
        if (bloques < 0) bloques = 0;

        printf(" Estacion %-2d | ", e->id_estacion);
        for (j = 0; j < bloques; j++) putchar('#');
        for (j = bloques; j < ancho_max; j++) putchar(' ');
        printf(" | %6.2f%%%s\n",
               e->utilizacion,
               (e->id_estacion == res->id_cuello_botella) ? " [CUELLO DE BOTELLA]" : "");
    }

    printf("\n--- GRAFICO DE BARRAS: UNIDADES PROCESADAS (Q_i) ---\n");
    for (i = 0; i < res->num_estaciones; i++) {
        const IndicadorEstacion *e = &res->por_estacion[i];
        int bloques = (int)(((double)e->unidades_procesadas / (double)max_q) * ancho_max + 0.5);
        if (bloques > ancho_max) bloques = ancho_max;

        printf(" Estacion %-2d | ", e->id_estacion);
        for (j = 0; j < bloques; j++) putchar('=');
        for (j = bloques; j < ancho_max; j++) putchar(' ');
        printf(" | %d unid\n", e->unidades_procesadas);
    }
    printf("\n");
}

int exportar_indicadores_csv(const ResultadoSimulacion *res, const char *ruta_csv) {
    FILE *fp = fopen(ruta_csv, "w");
    int i;

    if (!fp) {
        fprintf(stderr, "[Error] No se pudo crear el archivo CSV: %s\n", ruta_csv);
        return 1;
    }

    fprintf(fp, "ESCENARIO;HORIZONTE;DT;IPT_INICIAL;POLITICA;UNIDADES_PRODUCIDAS;IPT_FINAL;WIP_PROMEDIO;DEMANDA_TOTAL;DESPACHADO;FALTANTES;NIVEL_SERVICIO_PCT;THROUGHPUT;CUELLO_BOTELLA\n");
    fprintf(fp, "%s;%d;%d;%d;%d;%d;%d;%.4f;%d;%d;%d;%.4f;%.6f;%d\n\n",
            res->nombre_escenario,
            res->horizonte,
            res->dt,
            res->ipt_inicial,
            res->politica,
            res->unidades_producidas,
            res->ipt_final,
            res->wip_promedio,
            res->demanda_total,
            res->despachado_total,
            res->demanda_insatisfecha,
            res->nivel_servicio,
            res->throughput,
            res->id_cuello_botella);

    fprintf(fp, "ESTACION;MAQUINAS;TIEMPO_PROCESO;CAP_BUFFER;UNIDADES_PROCESADAS;TIEMPO_FALLA;CAP_NOMINAL;DISPONIBILIDAD_PCT;CAP_EFECTIVA;UTILIZACION_PCT;ES_CUELLO_BOTELLA\n");
    for (i = 0; i < res->num_estaciones; i++) {
        const IndicadorEstacion *e = &res->por_estacion[i];
        fprintf(fp, "%d;%d;%d;%d;%d;%d;%.4f;%.4f;%.4f;%.4f;%d\n",
                e->id_estacion,
                e->maquinas,
                e->tiempo_proceso,
                e->cap_buffer,
                e->unidades_procesadas,
                e->tiempo_falla,
                e->cap_nominal,
                e->disponibilidad,
                e->cap_efectiva,
                e->utilizacion,
                (e->id_estacion == res->id_cuello_botella) ? 1 : 0);
    }

    fclose(fp);
    printf("[OK] Indicadores exportados correctamente a: %s\n", ruta_csv);
    return 0;
}

void comparar_escenarios_consola(const ResultadoSimulacion *resultados, int cantidad) {
    int i;
    if (cantidad < 2) {
        fprintf(stderr, "[Aviso] Se requieren al menos 2 escenarios para comparar.\n");
        return;
    }

    printf("\n=========================================================================================\n");
    printf(" COMPARACION DE ESCENARIOS DE PRODUCCION (%d escenarios)\n", cantidad);
    printf("=========================================================================================\n");
    printf(" %-22s | %7s | %7s | %8s | %7s | %8s | %9s | %4s\n",
           "Escenario", "Prod(P)", "IPT_fin", "WIP_prom", "Falt.", "N.Serv%", "Throughp.", "CB");
    printf("-----------------------------------------------------------------------------------------\n");

    for (i = 0; i < cantidad; i++) {
        const ResultadoSimulacion *r = &resultados[i];
        printf(" %-22.22s | %7d | %7d | %8.2f | %7d | %7.2f%% | %9.4f | E%-3d\n",
               r->nombre_escenario,
               r->unidades_producidas,
               r->ipt_final,
               r->wip_promedio,
               r->demanda_insatisfecha,
               r->nivel_servicio,
               r->throughput,
               r->id_cuello_botella);
    }
    printf("-----------------------------------------------------------------------------------------\n");

    /* Variacion respecto al Escenario 1 (Base) */
    for (i = 1; i < cantidad; i++) {
        int diff_prod = resultados[i].unidades_producidas - resultados[0].unidades_producidas;
        int diff_falt = resultados[i].demanda_insatisfecha - resultados[0].demanda_insatisfecha;
        double diff_ns = resultados[i].nivel_servicio - resultados[0].nivel_servicio;
        printf(" Delta [%s vs %s]: Prod %+d unid | Faltantes %+d unid | Nivel Serv. %+.2f%%\n",
               resultados[i].nombre_escenario,
               resultados[0].nombre_escenario,
               diff_prod, diff_falt, diff_ns);
    }
    printf("=========================================================================================\n");
}
