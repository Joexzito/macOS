/*
 * prueba_memoria.c - Prueba de rendimiento de memoria (caché y RAM)
 * Proyecto 2 - Arquitectura y Sistemas Operativos (CUC)
 *
 * Hace dos pruebas con arreglos numéricos:
 *   - Pequeña: 1/8 de la RAM de la máquina
 *   - Grande:  1/4 de la RAM de la máquina
 * Y a cada una le aplica los 3 recorridos:
 *   1. Secuencial (lectura): aprovechamiento del caché
 *   2. Aleatorio  (lectura): latencia y fallos de caché
 *   3. Escritura: asigna el índice a cada posición
 *
 * Uso: ./prueba_memoria [config.txt]
 * Compilar SIN optimización: cc -O0 -o prueba_memoria prueba_memoria.c
 */
#include "common.h"

/* volatile: obliga al compilador a hacer cada lectura/escritura de
   verdad, para que no "optimice" los ciclos y los elimine. */
static volatile int32_t *arreglo;
static volatile int64_t suma;

static void imprimir(const char *nombre, double seg, double mb, size_t n)
{
    printf("  %-28s %10.4f s   %10.2f MB/s   %8.2f ns/acceso\n",
           nombre, seg, mb / seg, seg * 1e9 / (double)n);
}

static void prueba(const char *etiqueta, double tam_mb)
{
    size_t n = (size_t)(tam_mb * MB / sizeof(int32_t));
    size_t i;
    double t0, t_esc, t_sec, t_ale;
    char det[64];

    printf("\n=== Prueba %s: %.0f MB (%zu posiciones de 4 bytes) ===\n",
           etiqueta, tam_mb, n);

    arreglo = (volatile int32_t *)malloc(n * sizeof(int32_t));
    if (!arreglo) {
        printf("  ERROR: no se pudo reservar %.0f MB\n", tam_mb);
        return;
    }

    /* Recorrido 3: escritura. Va primero porque es el que carga el
       arreglo con los valores del índice (lo permite el enunciado). */
    t0 = ahora();
    for (i = 0; i < n; i++)
        arreglo[i] = (int32_t)i;
    t_esc = ahora() - t0;

    /* Recorrido 1: secuencial */
    suma = 0;
    t0 = ahora();
    for (i = 0; i < n; i++)
        suma += arreglo[i];
    t_sec = ahora() - t0;

    /* Recorrido 2: aleatorio. Misma cantidad de repeticiones que de
       posiciones, pero cada índice se calcula al azar. */
    suma = 0;
    t0 = ahora();
    for (i = 0; i < n; i++)
        suma += arreglo[aleatorio() % n];
    t_ale = ahora() - t0;

    imprimir("Recorrido 1 (secuencial)", t_sec, tam_mb, n);
    imprimir("Recorrido 2 (aleatorio)", t_ale, tam_mb, n);
    imprimir("Recorrido 3 (escritura)", t_esc, tam_mb, n);

    snprintf(det, sizeof(det), "%s-secuencial", etiqueta);
    guardar_csv("memoria", det, tam_mb, t_sec, tam_mb / t_sec);
    snprintf(det, sizeof(det), "%s-aleatorio", etiqueta);
    guardar_csv("memoria", det, tam_mb, t_ale, tam_mb / t_ale);
    snprintf(det, sizeof(det), "%s-escritura", etiqueta);
    guardar_csv("memoria", det, tam_mb, t_esc, tam_mb / t_esc);

    free((void *)arreglo);
}

int main(int argc, char *argv[])
{
    const char *cfg = (argc > 1) ? argv[1] : "config.txt";
    double ram_mb = (double)ram_total() / MB;
    double peq, gra, limite = ram_mb * 0.5;
    char so[128];

    nombre_so(so, sizeof(so));
    semilla_xs ^= (uint64_t)time(NULL);

    peq = config_numero(cfg, "memoria_pequena_mb", ram_mb / 8.0);
    gra = config_numero(cfg, "memoria_grande_mb", ram_mb / 4.0);

    printf("==============================================\n");
    printf(" PRUEBA DE MEMORIA\n");
    printf(" Sistema operativo : %s\n", so);
    printf(" RAM detectada     : %.0f MB\n", ram_mb);
    printf(" Prueba pequeña    : %.0f MB (1/8 = %.0f MB)\n", peq, ram_mb / 8);
    printf(" Prueba grande     : %.0f MB (1/4 = %.0f MB)\n", gra, ram_mb / 4);
    printf("==============================================\n");

    /* Regla del proyecto: nunca llegar al 50% de la RAM */
    if (peq <= 0 || gra <= 0 || peq >= limite || gra >= limite) {
        printf("ERROR: los tamaños deben ser mayores a 0 y menores al 50%% "
               "de la RAM (%.0f MB). Revise config.txt\n", limite);
        return 1;
    }

    prueba("pequena", peq);
    prueba("grande", gra);

    printf("\nResultados agregados a resultados.csv\n");
    return 0;
}
