#ifndef INVENTARIO_H
#define INVENTARIO_H

#include "tipos.h"

typedef struct {
    int *wip; /* wip[i] = buffer de entrada de la estacion i (wip[0] no usado) */
    int num_estaciones;
    int ipt;
    int pendientes;
} EstadoInventario;

int inicializar_inventario(EstadoInventario *inv, int num_estaciones, int ipt_inicial);
int obtener_wip_entrada(const EstadoInventario *inv, int idx_estacion);
int calcular_espacio_salida(const EstadoInventario *inv, const SistemaEstaciones *sis, int idx_estacion);
void transferir_unidades(EstadoInventario *inv, int idx_estacion, int proc, int *produccion_ipt);
void atender_demanda_intervalo(EstadoInventario *inv, int demanda_t, int politica, int *despachado, int *faltante_t);
int calcular_wip_total(const EstadoInventario *inv);
void liberar_inventario(EstadoInventario *inv);

#endif /* INVENTARIO_H */
