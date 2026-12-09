#include "configuracion.h"
#include "estaciones.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char g_dir_ejecutable[512] = "";
static char g_raiz_proyecto[512] = "";

static int unir_ruta(char *dest, size_t tam, const char *a, const char *b) {
    size_t len_a = (a != NULL) ? strlen(a) : 0;
    size_t len_b = (b != NULL) ? strlen(b) : 0;
    size_t pos = 0;

    if (tam == 0) return 0;
    dest[0] = '\0';

    if (len_a == 0) {
        if (len_b + 1 > tam) return 0;
        memcpy(dest, b, len_b + 1);
        return 1;
    }
    if (len_b == 0) {
        if (len_a + 1 > tam) return 0;
        memcpy(dest, a, len_a + 1);
        return 1;
    }

    if (len_a + 1 + len_b + 1 > tam) return 0;
    memcpy(dest + pos, a, len_a);
    pos += len_a;
    dest[pos++] = '/';
    memcpy(dest + pos, b, len_b);
    pos += len_b;
    dest[pos] = '\0';
    return 1;
}

static void limpiar_ruta(const char *entrada, char *salida, size_t tam) {
    size_t i = 0, len;
    const char *p = entrada;

    if (!entrada || tam == 0) {
        if (tam > 0) salida[0] = '\0';
        return;
    }

    while (*p == ' ' || *p == '\t' || *p == '"' || *p == '\'') {
        p++;
    }

    while (*p != '\0' && i + 1 < tam) {
        salida[i++] = *p++;
    }
    salida[i] = '\0';

    len = strlen(salida);
    while (len > 0 && (salida[len - 1] == ' ' || salida[len - 1] == '\t' ||
                       salida[len - 1] == '\n' || salida[len - 1] == '\r' ||
                       salida[len - 1] == '"' || salida[len - 1] == '\'' ||
                       salida[len - 1] == '/' || salida[len - 1] == '\\')) {
        salida[--len] = '\0';
    }
}

static int existe_archivo_lectura(const char *ruta) {
    FILE *fp = fopen(ruta, "r");
    if (fp) {
        fclose(fp);
        return 1;
    }
    return 0;
}

static int carpeta_tiene_escenario(const char *carpeta) {
    char prueba[1024];
    if (!carpeta || carpeta[0] == '\0') return 0;
    if (!unir_ruta(prueba, sizeof(prueba), carpeta, "escenario.txt")) return 0;
    return existe_archivo_lectura(prueba);
}

static void guardar_raiz_desde_prefijo(const char *prefijo) {
    size_t len;
    if (g_raiz_proyecto[0] != '\0') return;
    len = strlen(prefijo);
    if (len >= sizeof(g_raiz_proyecto)) len = sizeof(g_raiz_proyecto) - 1;
    memcpy(g_raiz_proyecto, prefijo, len);
    g_raiz_proyecto[len] = '\0';
}

void establecer_ruta_ejecutable(const char *argv0) {
    const char *ultimo_sep = NULL;
    const char *p;
    size_t len;

    g_dir_ejecutable[0] = '\0';
    if (!argv0 || argv0[0] == '\0') return;

    for (p = argv0; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') {
            ultimo_sep = p;
        }
    }

    if (!ultimo_sep) return;

    len = (size_t)(ultimo_sep - argv0);
    if (len >= sizeof(g_dir_ejecutable)) {
        len = sizeof(g_dir_ejecutable) - 1;
    }
    memcpy(g_dir_ejecutable, argv0, len);
    g_dir_ejecutable[len] = '\0';
}

int resolver_ruta_escenario(const char *ruta_entrada, char *ruta_resuelta, size_t tam) {
    char limpia[512];
    char prefijos[10][600];
    int n_prefijos = 0;
    int i;

    limpiar_ruta(ruta_entrada, limpia, sizeof(limpia));
    if (limpia[0] == '\0') {
        if (tam > 0) ruta_resuelta[0] = '\0';
        return 0;
    }

    /* Prefijos candidatos desde el directorio actual */
    unir_ruta(prefijos[n_prefijos++], 600, "", "");
    unir_ruta(prefijos[n_prefijos++], 600, "..", "");
    unir_ruta(prefijos[n_prefijos++], 600, "../..", "");
    unir_ruta(prefijos[n_prefijos++], 600, "P04_Simulador", "");
    unir_ruta(prefijos[n_prefijos++], 600, "../P04_Simulador", "");

    /* Prefijos candidatos desde la ubicacion del ejecutable (argv[0]) */
    if (g_dir_ejecutable[0] != '\0') {
        unir_ruta(prefijos[n_prefijos++], 600, g_dir_ejecutable, "");
        unir_ruta(prefijos[n_prefijos++], 600, g_dir_ejecutable, "..");
        unir_ruta(prefijos[n_prefijos++], 600, g_dir_ejecutable, "../..");
        unir_ruta(prefijos[n_prefijos++], 600, g_dir_ejecutable, "P04_Simulador");
    }

    for (i = 0; i < n_prefijos; i++) {
        char candidato[1024];
        char con_esc[1024];

        /* 1) <prefijo>/<ruta> */
        if (unir_ruta(candidato, sizeof(candidato), prefijos[i], limpia) &&
            carpeta_tiene_escenario(candidato)) {
            unir_ruta(ruta_resuelta, tam, candidato, "");
            guardar_raiz_desde_prefijo(prefijos[i]);
            return 1;
        }

        /* 2) <prefijo>/escenarios/<ruta> (si el usuario escribio solo "escenario_base") */
        if (unir_ruta(con_esc, sizeof(con_esc), "escenarios", limpia) &&
            unir_ruta(candidato, sizeof(candidato), prefijos[i], con_esc) &&
            carpeta_tiene_escenario(candidato)) {
            unir_ruta(ruta_resuelta, tam, candidato, "");
            guardar_raiz_desde_prefijo(prefijos[i]);
            return 1;
        }
    }

    unir_ruta(ruta_resuelta, tam, limpia, "");
    return 0;
}

void resolver_ruta_salida(const char *ruta_entrada, char *ruta_resuelta, size_t tam) {
    char limpia[512];
    FILE *fp;

    limpiar_ruta(ruta_entrada, limpia, sizeof(limpia));
    if (limpia[0] == '\0') {
        if (tam > 0) ruta_resuelta[0] = '\0';
        return;
    }

    /* Si hay raiz detectada y la ruta es relativa, probar ahi primero */
    if (g_raiz_proyecto[0] != '\0' && limpia[0] != '/' && limpia[0] != '\\' &&
        !(isalpha((unsigned char)limpia[0]) && limpia[1] == ':')) {
        char candidato[1024];
        if (unir_ruta(candidato, sizeof(candidato), g_raiz_proyecto, limpia)) {
            fp = fopen(candidato, "w");
            if (fp) {
                fclose(fp);
                unir_ruta(ruta_resuelta, tam, candidato, "");
                return;
            }
        }
    }

    /* Probar la ruta tal cual */
    fp = fopen(limpia, "w");
    if (fp) {
        fclose(fp);
        unir_ruta(ruta_resuelta, tam, limpia, "");
        return;
    }

    /* Ultimo recurso: guardar el archivo en el directorio actual */
    {
        const char *base = limpia;
        const char *p;
        for (p = limpia; *p != '\0'; p++) {
            if (*p == '/' || *p == '\\') {
                base = p + 1;
            }
        }
        unir_ruta(ruta_resuelta, tam, base, "");
    }
}

static void recortar_linea(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' ||
                       s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

static int es_linea_ignorable(const char *s) {
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return (*s == '\0' || *s == '#');
}

static int leer_archivo_escenario(const char *ruta, EscenarioConfig *cfg) {
    FILE *fp = fopen(ruta, "r");
    char linea[256];
    int leido = 0;

    if (!fp) {
        fprintf(stderr, "[Error] No se pudo abrir el archivo: %s\n", ruta);
        fprintf(stderr, "        Verifique que la carpeta 'escenarios' exista junto a 'src' (carpeta raiz P04_Simulador).\n");
        return 1;
    }

    while (fgets(linea, sizeof(linea), fp)) {
        recortar_linea(linea);
        if (es_linea_ignorable(linea)) {
            continue;
        }
        if (sscanf(linea, "%d;%d;%d;%d",
                   &cfg->horizonte, &cfg->dt,
                   &cfg->ipt_inicial, &cfg->politica) == 4) {
            leido = 1;
            break;
        }
    }

    fclose(fp);
    if (!leido) {
        fprintf(stderr, "[Error] Formato invalido en %s. Se esperaba: horizonte;dt;ipt_inicial;politica\n", ruta);
        return 2;
    }
    return 0;
}

static int leer_archivo_estaciones(const char *ruta, SistemaEstaciones *sis) {
    FILE *fp = fopen(ruta, "r");
    char linea[256];
    int capacidad = 8;
    int count = 0;
    Estacion *arr = NULL;

    if (!fp) {
        fprintf(stderr, "[Error] No se pudo abrir el archivo: %s\n", ruta);
        return 1;
    }

    arr = (Estacion *)malloc((size_t)capacidad * sizeof(Estacion));
    if (!arr) {
        fprintf(stderr, "[Error] Memoria insuficiente al leer %s\n", ruta);
        fclose(fp);
        return 3;
    }

    while (fgets(linea, sizeof(linea), fp)) {
        int m = 0, tp = 0, buf = 0;
        recortar_linea(linea);
        if (es_linea_ignorable(linea)) {
            continue;
        }
        if (sscanf(linea, "%d;%d;%d", &m, &tp, &buf) == 3) {
            if (count == capacidad) {
                Estacion *tmp;
                capacidad *= 2;
                tmp = (Estacion *)realloc(arr, (size_t)capacidad * sizeof(Estacion));
                if (!tmp) {
                    fprintf(stderr, "[Error] Memoria insuficiente al expandir estaciones.\n");
                    free(arr);
                    fclose(fp);
                    return 3;
                }
                arr = tmp;
            }
            arr[count].id = count + 1;
            arr[count].maquinas = m;
            arr[count].tiempo_proceso = tp;
            arr[count].cap_buffer = buf;
            count++;
        } else if (count > 0 || isdigit((unsigned char)linea[0])) {
            fprintf(stderr, "[Error] Linea mal formateada en %s: '%s'\n", ruta, linea);
            free(arr);
            fclose(fp);
            return 2;
        }
    }

    fclose(fp);
    if (count == 0) {
        fprintf(stderr, "[Error] El archivo %s no contiene estaciones validas.\n", ruta);
        free(arr);
        return 2;
    }

    sis->lista = arr;
    sis->num_estaciones = count;
    return 0;
}

static int leer_archivo_fallas(const char *ruta, SistemaEstaciones *sis) {
    FILE *fp = fopen(ruta, "r");
    char linea[256];
    int capacidad = 8;
    int count = 0;
    FallaVentana *arr = NULL;

    if (!fp) {
        fprintf(stderr, "[Error] No se pudo abrir el archivo: %s\n", ruta);
        return 1;
    }

    arr = (FallaVentana *)malloc((size_t)capacidad * sizeof(FallaVentana));
    if (!arr) {
        fprintf(stderr, "[Error] Memoria insuficiente al leer %s\n", ruta);
        fclose(fp);
        return 3;
    }

    while (fgets(linea, sizeof(linea), fp)) {
        int est_id = 0, ini = 0, fin = 0;
        recortar_linea(linea);
        if (es_linea_ignorable(linea)) {
            continue;
        }
        if (sscanf(linea, "%d;%d;%d", &est_id, &ini, &fin) == 3) {
            if (count == capacidad) {
                FallaVentana *tmp;
                capacidad *= 2;
                tmp = (FallaVentana *)realloc(arr, (size_t)capacidad * sizeof(FallaVentana));
                if (!tmp) {
                    fprintf(stderr, "[Error] Memoria insuficiente al expandir fallas.\n");
                    free(arr);
                    fclose(fp);
                    return 3;
                }
                arr = tmp;
            }
            arr[count].estacion = est_id - 1; /* Conversion 1-based -> 0-based */
            arr[count].inicio = ini;
            arr[count].fin = fin;
            count++;
        } else if (isdigit((unsigned char)linea[0]) || linea[0] == '-') {
            fprintf(stderr, "[Error] Linea mal formateada en %s: '%s'\n", ruta, linea);
            free(arr);
            fclose(fp);
            return 2;
        }
    }

    fclose(fp);
    sis->fallas = arr;
    sis->num_fallas = count;
    return 0;
}

static int leer_archivo_demanda(const char *ruta, EscenarioConfig *cfg) {
    FILE *fp = fopen(ruta, "r");
    char linea[256];
    int capacidad = 64;
    int count = 0;
    int *arr = NULL;

    if (!fp) {
        fprintf(stderr, "[Error] No se pudo abrir el archivo: %s\n", ruta);
        return 1;
    }

    arr = (int *)malloc((size_t)capacidad * sizeof(int));
    if (!arr) {
        fprintf(stderr, "[Error] Memoria insuficiente al leer %s\n", ruta);
        fclose(fp);
        return 3;
    }

    while (fgets(linea, sizeof(linea), fp)) {
        int col1 = 0, col2 = 0;
        int parsed = 0;
        recortar_linea(linea);
        if (es_linea_ignorable(linea)) {
            continue;
        }
        /* Soporta tanto formato 'unidades' como 'intervalo;unidades' */
        if (sscanf(linea, "%d;%d", &col1, &col2) == 2) {
            parsed = 1;
        } else if (sscanf(linea, "%d", &col1) == 1) {
            col2 = col1;
            parsed = 1;
        }

        if (parsed) {
            if (count == capacidad) {
                int *tmp;
                capacidad *= 2;
                tmp = (int *)realloc(arr, (size_t)capacidad * sizeof(int));
                if (!tmp) {
                    fprintf(stderr, "[Error] Memoria insuficiente al expandir demanda.\n");
                    free(arr);
                    fclose(fp);
                    return 3;
                }
                arr = tmp;
            }
            arr[count++] = col2;
        } else if (isdigit((unsigned char)linea[0]) || linea[0] == '-') {
            fprintf(stderr, "[Error] Linea mal formateada en %s: '%s'\n", ruta, linea);
            free(arr);
            fclose(fp);
            return 2;
        }
    }

    fclose(fp);
    cfg->demanda = arr;
    cfg->num_intervalos = count;
    return 0;
}

int validar_datos(const EscenarioConfig *cfg, const SistemaEstaciones *sis) {
    int i;
    int intervalos_esperados;

    if (!cfg || !sis) {
        return 10;
    }
    if (cfg->horizonte <= 0) {
        fprintf(stderr, "[Validacion] El horizonte debe ser mayor que 0 (actual: %d).\n", cfg->horizonte);
        return 11;
    }
    if (cfg->dt <= 0 || cfg->dt > cfg->horizonte) {
        fprintf(stderr, "[Validacion] Intervalo dt invalido (%d) para horizonte %d.\n", cfg->dt, cfg->horizonte);
        return 12;
    }
    if (cfg->horizonte % cfg->dt != 0) {
        fprintf(stderr, "[Validacion] El horizonte (%d) debe ser multiplo exacto de dt (%d).\n", cfg->horizonte, cfg->dt);
        return 13;
    }
    if (cfg->ipt_inicial < 0) {
        fprintf(stderr, "[Validacion] El inventario inicial no puede ser negativo (%d).\n", cfg->ipt_inicial);
        return 14;
    }
    if (cfg->politica != POLITICA_PERDER && cfg->politica != POLITICA_PENDIENTE) {
        fprintf(stderr, "[Validacion] Politica de faltantes invalida (%d). Use 0 (perder) o 1 (pendiente).\n", cfg->politica);
        return 15;
    }
    if (sis->num_estaciones <= 0) {
        fprintf(stderr, "[Validacion] Debe haber al menos una estacion.\n");
        return 16;
    }

    for (i = 0; i < sis->num_estaciones; i++) {
        if (sis->lista[i].maquinas <= 0) {
            fprintf(stderr, "[Validacion] Estacion %d: maquinas debe ser > 0.\n", i + 1);
            return 17;
        }
        if (sis->lista[i].tiempo_proceso <= 0) {
            fprintf(stderr, "[Validacion] Estacion %d: tiempo_proceso debe ser > 0.\n", i + 1);
            return 18;
        }
        if (sis->lista[i].cap_buffer < 0) {
            fprintf(stderr, "[Validacion] Estacion %d: cap_buffer no puede ser negativo.\n", i + 1);
            return 19;
        }
    }

    for (i = 0; i < sis->num_fallas; i++) {
        if (sis->fallas[i].estacion < 0 || sis->fallas[i].estacion >= sis->num_estaciones) {
            fprintf(stderr, "[Validacion] Falla %d refiere a estacion inexistente (%d).\n",
                    i + 1, sis->fallas[i].estacion + 1);
            return 20;
        }
        if (sis->fallas[i].inicio < 0 || sis->fallas[i].fin > cfg->horizonte ||
            sis->fallas[i].inicio >= sis->fallas[i].fin) {
            fprintf(stderr, "[Validacion] Falla %d tiene ventana de tiempo invalida [%d, %d).\n",
                    i + 1, sis->fallas[i].inicio, sis->fallas[i].fin);
            return 21;
        }
    }

    intervalos_esperados = cfg->horizonte / cfg->dt;
    if (cfg->num_intervalos != intervalos_esperados) {
        fprintf(stderr, "[Validacion] demanda.txt tiene %d registros, pero se esperaban %d intervalos (horizonte/dt).\n",
                cfg->num_intervalos, intervalos_esperados);
        return 22;
    }

    for (i = 0; i < cfg->num_intervalos; i++) {
        if (cfg->demanda[i] < 0) {
            fprintf(stderr, "[Validacion] Demanda negativa (%d) en el intervalo %d.\n", cfg->demanda[i], i);
            return 23;
        }
    }

    return 0;
}

int cargar_escenario_completo(const char *ruta_carpeta,
                              EscenarioConfig *cfg,
                              SistemaEstaciones *sis) {
    char carpeta_real[1024];
    char ruta_archivo[1200];
    int err;

    memset(cfg, 0, sizeof(EscenarioConfig));
    memset(sis, 0, sizeof(SistemaEstaciones));

    resolver_ruta_escenario(ruta_carpeta, carpeta_real, sizeof(carpeta_real));

    unir_ruta(ruta_archivo, sizeof(ruta_archivo), carpeta_real, "escenario.txt");
    err = leer_archivo_escenario(ruta_archivo, cfg);
    if (err != 0) return err;

    unir_ruta(ruta_archivo, sizeof(ruta_archivo), carpeta_real, "estaciones.txt");
    err = leer_archivo_estaciones(ruta_archivo, sis);
    if (err != 0) {
        liberar_configuracion(cfg);
        return err;
    }

    unir_ruta(ruta_archivo, sizeof(ruta_archivo), carpeta_real, "fallas.txt");
    err = leer_archivo_fallas(ruta_archivo, sis);
    if (err != 0) {
        liberar_estaciones(sis);
        liberar_configuracion(cfg);
        return err;
    }

    unir_ruta(ruta_archivo, sizeof(ruta_archivo), carpeta_real, "demanda.txt");
    err = leer_archivo_demanda(ruta_archivo, cfg);
    if (err != 0) {
        liberar_estaciones(sis);
        liberar_configuracion(cfg);
        return err;
    }

    cfg->num_estaciones = sis->num_estaciones;

    /* Caso de uso incluido: Validar datos */
    err = validar_datos(cfg, sis);
    if (err != 0) {
        liberar_estaciones(sis);
        liberar_configuracion(cfg);
        return err;
    }

    return 0;
}

void liberar_configuracion(EscenarioConfig *cfg) {
    if (!cfg) return;
    free(cfg->demanda);
    cfg->demanda = NULL;
    cfg->num_intervalos = 0;
}
