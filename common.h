/*
 * common.h - Funciones compartidas por las 3 pruebas.
 * Proyecto 2 - Arquitectura y Sistemas Operativos (CUC)
 *
 * Todo lo que cambia entre sistemas operativos está aquí, separado con
 * #ifdef, para que los programas principales sean iguales en todos.
 */
#ifndef COMMON_H
#define COMMON_H

/* Archivos de más de 2 GB en sistemas de 32 bits */
#ifndef _FILE_OFFSET_BITS
#define _FILE_OFFSET_BITS 64
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <sys/utsname.h>

#if defined(__APPLE__)
#include <sys/types.h>
#include <sys/sysctl.h>
#include <dispatch/dispatch.h>   /* macOS no implementa sem_init() */
#else
#include <semaphore.h>
#endif

#define MB (1024.0 * 1024.0)

/* ------------------------------------------------------------------ */
/* Tiempo: reloj monotónico en segundos (Linux, macOS, FreeBSD,        */
/* Android, Cygwin)                                                     */
/* ------------------------------------------------------------------ */
static inline double ahora(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

/* ------------------------------------------------------------------ */
/* RAM total del sistema en bytes                                       */
/* ------------------------------------------------------------------ */
static inline uint64_t ram_total(void)
{
#if defined(__APPLE__)
    uint64_t mem = 0;
    size_t len = sizeof(mem);
    sysctlbyname("hw.memsize", &mem, &len, NULL, 0);
    return mem;
#else
    long paginas = sysconf(_SC_PHYS_PAGES);
    long tam_pag = sysconf(_SC_PAGESIZE);
    if (paginas <= 0 || tam_pag <= 0) return 0;
    return (uint64_t)paginas * (uint64_t)tam_pag;
#endif
}

/* Nombre y versión del sistema operativo, ej. "Linux 6.8.0" */
static inline void nombre_so(char *dst, size_t n)
{
    struct utsname u;
    if (uname(&u) == 0)
        snprintf(dst, n, "%s %s", u.sysname, u.release);
    else
        snprintf(dst, n, "desconocido");
}

/* ------------------------------------------------------------------ */
/* Generador aleatorio propio (xorshift64).                             */
/* Se usa en vez de rand() porque rand() da rangos distintos según el   */
/* SO (en Windows solo llega a 32767) y es más lento.                   */
/* ------------------------------------------------------------------ */
static uint64_t semilla_xs = 88172645463325252ULL;

static inline uint64_t aleatorio(void)
{
    semilla_xs ^= semilla_xs << 13;
    semilla_xs ^= semilla_xs >> 7;
    semilla_xs ^= semilla_xs << 17;
    return semilla_xs;
}

/* ------------------------------------------------------------------ */
/* Lectura de config.txt (formato clave=valor, # para comentarios)      */
/* ------------------------------------------------------------------ */
static inline int config_leer(const char *archivo, const char *clave,
                       char *valor, size_t n)
{
    FILE *f = fopen(archivo, "r");
    char linea[256];
    int encontrado = 0;

    if (!f) return 0;
    while (fgets(linea, sizeof(linea), f)) {
        char *p = linea, *igual, *fin;
        char *com = strchr(linea, '#');
        if (com) *com = '\0';
        while (isspace((unsigned char)*p)) p++;
        igual = strchr(p, '=');
        if (!igual) continue;
        *igual = '\0';
        fin = igual - 1;
        while (fin >= p && isspace((unsigned char)*fin)) *fin-- = '\0';
        if (strcmp(p, clave) != 0) continue;
        p = igual + 1;
        while (isspace((unsigned char)*p)) p++;
        fin = p + strlen(p) - 1;
        while (fin >= p && isspace((unsigned char)*fin)) *fin-- = '\0';
        snprintf(valor, n, "%s", p);
        encontrado = 1;
        break;
    }
    fclose(f);
    return encontrado;
}

/* Lee un número; si dice "auto" o no existe, devuelve valor_auto */
static inline double config_numero(const char *archivo, const char *clave,
                            double valor_auto)
{
    char v[64];
    if (!config_leer(archivo, clave, v, sizeof(v))) return valor_auto;
    if (strcmp(v, "auto") == 0) return valor_auto;
    return atof(v);
}

/* ------------------------------------------------------------------ */
/* Resultados: se agregan a resultados.csv para armar los cuadros       */
/* ------------------------------------------------------------------ */
static inline void guardar_csv(const char *prueba, const char *detalle,
                        double tamano_mb, double segundos, double mb_s)
{
    char so[128];
    FILE *f;
    int nuevo;

    nombre_so(so, sizeof(so));
    f = fopen("resultados.csv", "r");
    nuevo = (f == NULL);
    if (f) fclose(f);

    f = fopen("resultados.csv", "a");
    if (!f) return;
    if (nuevo)
        fprintf(f, "sistema_operativo,ram_mb,prueba,detalle,tamano_mb,"
                   "tiempo_s,velocidad_mb_s\n");
    fprintf(f, "%s,%.0f,%s,%s,%.2f,%.4f,%.2f\n", so,
            (double)ram_total() / MB, prueba, detalle, tamano_mb,
            segundos, mb_s);
    fclose(f);
}

/* ------------------------------------------------------------------ */
/* Semáforo portable para hilos.                                         */
/* macOS no soporta semáforos POSIX sin nombre (sem_init devuelve        */
/* error), así que ahí se usa dispatch_semaphore de Grand Central        */
/* Dispatch. En los demás sistemas se usa sem_init normal.               */
/* ------------------------------------------------------------------ */
#if defined(__APPLE__)
typedef dispatch_semaphore_t semaforo_t;
static inline void sem_crear(semaforo_t *s, unsigned v) { *s = dispatch_semaphore_create(v); }
static inline void sem_esperar(semaforo_t *s) { dispatch_semaphore_wait(*s, DISPATCH_TIME_FOREVER); }
static inline void sem_liberar(semaforo_t *s) { dispatch_semaphore_signal(*s); }
static inline void sem_destruir(semaforo_t *s) { dispatch_release(*s); }
#else
typedef sem_t semaforo_t;
static inline void sem_crear(semaforo_t *s, unsigned v) { sem_init(s, 0, v); }
static inline void sem_esperar(semaforo_t *s) { while (sem_wait(s) != 0) { } }
static inline void sem_liberar(semaforo_t *s) { sem_post(s); }
static inline void sem_destruir(semaforo_t *s) { sem_destroy(s); }
#endif

#endif /* COMMON_H */
