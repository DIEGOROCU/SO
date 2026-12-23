#include <stdio.h>
#include <stdlib.h>
#include <err.h>

#define LABEL_MAX_LEN 15

typedef struct {
    int id;
    double value;
    char label[LABEL_MAX_LEN + 1];
} SimpleRecord;

// Array pre-poblado estáticamente en memoria. 'static const' lo aloja en la sección .rodata (solo lectura)
static const SimpleRecord records[] = {
    {1, 3.10, "Barcelona"},
    {0, 19.77, "Madrid"},
    {2, 7.42, "Valencia"}
};

// Truco de C para sacar el número de elementos de un array estático (Tamaño Total / Tamaño Elemento)
#define NUM_RECORDS (sizeof(records) / sizeof(records[0]))

int main(int argc, char *argv[])
{
    // file es un flujo stdio y records es un array estático de solo lectura.
    FILE *file = NULL;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file_name>\n", argv[0]);
        exit(1);
    }

    // "wb" -> write binary. Trunca/Crea el archivo para escribir bytes puros.
    if ((file = fopen(argv[1], "wb")) == NULL) {
        err(2, "The output file %s could not be opened", argv[1]);
    }

    // Cada iteración escribe un registro completo, no sus campos por separado.
    // Se escriben los structs directamente de RAM al archivo, incluyendo cualquier byte basura de "padding"
    for (size_t i = 0; i < NUM_RECORDS; i++) {
        if (fwrite(&records[i], sizeof(SimpleRecord), 1, file) != 1) {
            fclose(file);
            err(3, "fwrite() failed!!");
        }
    }

    // Cerrar el flujo para finalizar la escritura antes de anunciar el resultado.
    fclose(file);
    printf("La escritura ha finalizado correctamente\n");
    return 0;
}

/*
 * Comentarios:
 *
 * - main(argc, argv) exige una ruta y escribe todos los elementos de records en binario. Devuelve 0 si acaba;
 *    usa exit/err con estados 1, 2 o 3 para argumentos, apertura o escritura incorrectos.
 *
 * - NUM_RECORDS calcula el número de elementos del array como tamaño total / tamaño de un elemento. records es
 *    static const: su contenido es de solo lectura y no requiere malloc/free.
 *
 * - fopen(path, "wb") abre para escritura binaria, creando o truncando el archivo; devuelve NULL si falla. err
 *    imprime el mensaje y errno y termina el proceso.
 *
 * - fwrite(ptr, size, count, stream) devuelve la cantidad de elementos escritos; se espera uno por llamada. Si
 *    falla, fclose libera el flujo antes de reportar el error.
 *
 * - fclose(file) cierra el flujo, y printf informa del resultado en stdout. Ambos pueden fallar; aquí no se
 *    comprueba el estado de cierre ni de la impresión final.
 *
 * - Escribir la estructura directamente también escribe padding, que puede variar entre compiladores y
 *    plataformas; este formato sirve para el ejercicio, no como formato binario portable o seguro para
 *    compartir datos externos.
 */
