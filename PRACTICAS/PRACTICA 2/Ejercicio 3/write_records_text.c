#include <stdio.h>
#include <stdlib.h>
#include <err.h>

#define LABEL_MAX_LEN 15

// Cada registro contiene un identificador, un valor y una etiqueta de longitud acotada.
typedef struct {
    int id;
    double value;
    char label[LABEL_MAX_LEN + 1];
} SimpleRecord;

static const SimpleRecord records[] = {
    {1, 3.10, "Barcelona"},
    {0, 19.77, "Madrid"},
    {2, 7.42, "Valencia"}
};

#define NUM_RECORDS (sizeof(records) / sizeof(records[0]))

int main(int argc, char *argv[])
{
    // file es el flujo de salida; los registros se mantienen en el array estático.
    FILE *file = NULL;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file_name>\n", argv[0]);
        exit(1);
    }

    // "w" -> write text. Escribe cadenas de caracteres legibles.
    if ((file = fopen(argv[1], "w")) == NULL) {
        err(2, "The output file %s could not be opened", argv[1]);
    }

    // Emitir una línea por registro facilita volver a leerlos con fscanf.
    // fprintf funciona igual que printf pero apunta a un flujo FILE específico en vez de a la consola (stdout)
    for (size_t i = 0; i < NUM_RECORDS; i++) {
        if (fprintf(file, "%d %.2f %s\n", records[i].id, records[i].value, records[i].label) < 0) {
            fclose(file);
            err(3, "fprintf() failed!!");
        }
    }

    // Confirmar la finalización solo después de cerrar el flujo.
    fclose(file);
    printf("La escritura ha finalizado correctamente\n");
    return 0;
}

/*
 * Comentarios:
 *
 * - main(argc, argv) valida que se indique una ruta y escribe los registros como texto. Devuelve 0 al
 *    completar o termina con estado 1/2/3 ante argumentos, apertura o escritura incorrectos.
 *
 * - NUM_RECORDS obtiene la cantidad de registros estáticos dividiendo el tamaño total de records por el tamaño
 *    de un elemento; no hay memoria dinámica que liberar.
 *
 * - fopen(path, "w") crea o trunca el archivo y devuelve FILE* o NULL. err muestra errno y termina cuando no
 *    es posible abrirlo.
 *
 * - fprintf(file, formato, ...) escribe texto formateado en el flujo y devuelve un valor negativo si ocurre un
 *    error. Se comprueba cada escritura; fclose cierra el flujo y puede devolver EOF si falla al vaciar o
 *    cerrar.
 *
 * - printf escribe el mensaje final en stdout; su resultado de error no se consulta. Los punteros FILE* y las
 *    funciones fprintf/fclose corresponden a flujos stdio, no a los descriptores POSIX usados por write/close.
 */
