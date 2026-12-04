# Compila SIN optimización (-O0), como pide el proyecto
CC     = cc
CFLAGS = -O0 -Wall

prueba_memoria: prueba_memoria.c common.h
	$(CC) $(CFLAGS) -o prueba_memoria prueba_memoria.c

clean:
	rm -f prueba_memoria resultados.csv
