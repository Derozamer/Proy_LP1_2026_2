#include "inventario.h"
#include <limits.h>
#include <stdlib.h>

int inicializar_inventario(EstadoInventario *inv, int num_estaciones, int ipt_inicial) {
    inv->wip = (int *)calloc((size_t)num_estaciones, sizeof(int));
    if (!inv->wip) {
        return 1;
    }
    inv->num_estaciones = num_estaciones;
    inv->ipt = ipt_inicial;
    inv->pendientes = 0;
    return 0;
}

int obtener_wip_entrada(const EstadoInventario *inv, int idx_estacion) {
    if (idx_estacion == 0) {
        return INT_MAX; /* Regla 1: Materia prima ilimitada en estacion 1 */
    }
    return inv->wip[idx_estacion];
}

int calcular_espacio_salida(const EstadoInventario *inv, const SistemaEstaciones *sis, int idx_estacion) {
    int cap_buf;
    if (idx_estacion == inv->num_estaciones - 1) {
        return INT_MAX; /* Regla 6: Ultima estacion descarga directo a IPT */
    }
    cap_buf = sis->lista[idx_estacion].cap_buffer;
    if (cap_buf == 0) {
        return INT_MAX; /* Regla 4: cap_buffer = 0 significa ilimitado */
    }
    return cap_buf - inv->wip[idx_estacion + 1];
}

void transferir_unidades(EstadoInventario *inv, int idx_estacion, int proc, int *produccion_ipt) {
    if (idx_estacion > 0) {
        inv->wip[idx_estacion] -= proc;
    }
    if (idx_estacion == inv->num_estaciones - 1) {
        inv->ipt += proc;
        *produccion_ipt += proc;
    } else {
        inv->wip[idx_estacion + 1] += proc;
    }
}

void atender_demanda_intervalo(EstadoInventario *inv, int demanda_t, int politica,
                               int *despachado, int *faltante_t) {
    int demanda_efectiva = demanda_t;
    int desp;

    if (politica == POLITICA_PENDIENTE) {
        demanda_efectiva += inv->pendientes;
    }

    desp = (demanda_efectiva < inv->ipt) ? demanda_efectiva : inv->ipt;
    inv->ipt -= desp;

    *despachado = desp;
    *faltante_t = demanda_efectiva - desp;

    if (politica == POLITICA_PENDIENTE) {
        inv->pendientes = *faltante_t;
    } else {
        inv->pendientes = 0;
    }
}

int calcular_wip_total(const EstadoInventario *inv) {
    int i, total = 0;
    for (i = 1; i < inv->num_estaciones; i++) {
        total += inv->wip[i];
    }
    return total;
}

void liberar_inventario(EstadoInventario *inv) {
    if (!inv) return;
    free(inv->wip);
    inv->wip = NULL;
}
