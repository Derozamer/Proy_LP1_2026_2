#include "configuracion.h"
#include "estaciones.h"
#include "indicadores.h"
#include "reportes.h"
#include "simulacion.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void limpiar_buffer_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static void leer_cadena(const char *prompt, char *dest, size_t tam) {
    printf("%s", prompt);
    if (fgets(dest, (int)tam, stdin)) {
        size_t len = strlen(dest);
        while (len > 0 && (dest[len - 1] == '\n' || dest[len - 1] == '\r')) {
            dest[--len] = '\0';
        }
    }
}

static int correr_un_escenario(const char *ruta_carpeta, int mostrar_traza, const char *ruta_csv) {
    EscenarioConfig cfg;
    SistemaEstaciones sis;
    ResultadoSimulacion res;
    clock_t inicio, fin;
    double segundos;
    int err;

    inicio = clock();
    err = cargar_escenario_completo(ruta_carpeta, &cfg, &sis);
    if (err != 0) {
        return err;
    }

    err = ejecutar_simulacion(ruta_carpeta, &cfg, &sis, &res);
    fin = clock();

    liberar_estaciones(&sis);
    liberar_configuracion(&cfg);

    if (err != 0) {
        return err;
    }

    segundos = (double)(fin - inicio) / (double)CLOCKS_PER_SEC;
    mostrar_resumen_consola(&res);
    if (mostrar_traza) {
        mostrar_detalle_intervalos(&res);
    }
    mostrar_graficos_barras_consola(&res);
    printf(" Tiempo de ejecucion: %.6f s\n", segundos);

    if (ruta_csv && ruta_csv[0] != '\0') {
        char csv_resuelto[512];
        resolver_ruta_salida(ruta_csv, csv_resuelto, sizeof(csv_resuelto));
        exportar_indicadores_csv(&res, csv_resuelto);
    }

    liberar_resultado(&res);
    return 0;
}

static int correr_comparacion(char **rutas, int n) {
    ResultadoSimulacion *resultados = (ResultadoSimulacion *)calloc((size_t)n, sizeof(ResultadoSimulacion));
    int i, err = 0;

    if (!resultados) {
        fprintf(stderr, "[Error] Memoria insuficiente para comparar escenarios.\n");
        return 30;
    }

    for (i = 0; i < n; i++) {
        EscenarioConfig cfg;
        SistemaEstaciones sis;

        err = cargar_escenario_completo(rutas[i], &cfg, &sis);
        if (err != 0) break;

        err = ejecutar_simulacion(rutas[i], &cfg, &sis, &resultados[i]);
        liberar_estaciones(&sis);
        liberar_configuracion(&cfg);
        if (err != 0) break;
    }

    if (err == 0) {
        for (i = 0; i < n; i++) {
            mostrar_resumen_consola(&resultados[i]);
        }
        comparar_escenarios_consola(resultados, n);
    }

    for (i = 0; i < n; i++) {
        liberar_resultado(&resultados[i]);
    }
    free(resultados);
    return err;
}

static void menu_interactivo(void) {
    int opcion = -1;
    char ruta[256];
    char ruta_csv[256];

    while (opcion != 0) {
        printf("\n============================================================\n");
        printf(" P04 - SIMULADOR DE PRODUCCION E INVENTARIO (C99)\n");
        printf("============================================================\n");
        printf(" 1. Simular un escenario (resumen, graficos y CSV)\n");
        printf(" 2. Comparar dos o mas escenarios\n");
        printf(" 3. Ejecutar escenario de prueba con traza por intervalo\n");
        printf(" 0. Salir\n");
        printf("------------------------------------------------------------\n");
        printf(" Seleccione una opcion: ");

        if (scanf("%d", &opcion) != 1) {
            limpiar_buffer_stdin();
            printf("[Aviso] Ingrese un numero valido.\n");
            continue;
        }
        limpiar_buffer_stdin();

        if (opcion == 1) {
            leer_cadena(" Ruta o nombre del escenario (ej. escenarios/escenario_base o escenario_base): ", ruta, sizeof(ruta));
            leer_cadena(" Exportar CSV a (Enter para omitir, ej. resultados/base.csv): ", ruta_csv, sizeof(ruta_csv));
            correr_un_escenario(ruta, 0, ruta_csv);
        } else if (opcion == 2) {
            int n = 0, i;
            char **rutas = NULL;
            printf(" Cantidad de escenarios a comparar (minimo 2): ");
            if (scanf("%d", &n) != 1 || n < 2) {
                limpiar_buffer_stdin();
                printf("[Aviso] Debe ingresar al menos 2 escenarios.\n");
                continue;
            }
            limpiar_buffer_stdin();

            rutas = (char **)calloc((size_t)n, sizeof(char *));
            if (!rutas) continue;

            for (i = 0; i < n; i++) {
                char prompt[64];
                rutas[i] = (char *)malloc(256);
                snprintf(prompt, sizeof(prompt), " Ruta o nombre escenario %d: ", i + 1);
                leer_cadena(prompt, rutas[i], 256);
            }
            correr_comparacion(rutas, n);
            for (i = 0; i < n; i++) free(rutas[i]);
            free(rutas);
        } else if (opcion == 3) {
            correr_un_escenario("escenarios/escenario_prueba", 1, "resultados/prueba_manual.csv");
        } else if (opcion != 0) {
            printf("[Aviso] Opcion no reconocida.\n");
        }
    }
}

int main(int argc, char **argv) {
    if (argc > 0) {
        establecer_ruta_ejecutable(argv[0]);
    }

    if (argc == 1) {
        menu_interactivo();
        return 0;
    }

    if (strcmp(argv[1], "--comparar") == 0) {
        if (argc < 4) {
            fprintf(stderr, "Uso: %s --comparar <carpeta1> <carpeta2> [carpeta3 ...]\n", argv[0]);
            return 1;
        }
        return correr_comparacion(&argv[2], argc - 2);
    }

    if (strcmp(argv[1], "--detalle") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Uso: %s --detalle <carpeta_escenario> [salida.csv]\n", argv[0]);
            return 1;
        }
        return correr_un_escenario(argv[2], 1, (argc >= 4) ? argv[3] : NULL);
    }

    return correr_un_escenario(argv[1], 0, (argc >= 3) ? argv[2] : NULL);
}
