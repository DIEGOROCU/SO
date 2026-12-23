#include <stdio.h>
#include <stdlib.h>
#include <err.h>

#define LABEL_MAX_LEN 15

// Struct encapsula datos lógicos que pueden ocupar más de un byte.
typedef struct {
    int id; // Típicamente 4 bytes
    double value; // Típicamente 8 bytes
    char label[LABEL_MAX_LEN + 1]; // Array fijo. Padding extra puede ser inyectado por el compilador
} SimpleRecord;

int main(int argc, char *argv[])
{
    // record vive en la pila; fread rellena sus campos al leer un registro completo.
    FILE *file = NULL;
    SimpleRecord record; // Reserva memoria en pila del tamaño total del struct (+ padding)

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file_name>\n", argv[0]);
        exit(1);
    }

    // "rb" (read binary). Crítico aquí, pues el archivo fue dumpeado directamente desde la memoria
    if ((file = fopen(argv[1], "rb")) == NULL) {
        err(2, "The input file %s could not be opened", argv[1]);
    }

    // Leemos el sizeof(SimpleRecord) como un bloque en crudo.
    // Esto funciona solo si la arquitectura, compilador y padding son idénticos que los de escritura.
    while (fread(&record, sizeof(SimpleRecord), 1, file) == 1) {
        printf("ID:%d, Valor:%.2f, Etiqueta: '%s'\n",
               record.id, record.value, record.label);
    }

    fclose(file);
    return 0;
}

/*
 * Comentarios:
 *
 * - main(argc, argv) abre argv[1] como flujo binario, lee registros SimpleRecord y los presenta con printf.
 *    Devuelve 0 al terminar; exit/err usan estados 1/2 ante argumentos o apertura incorrectos.
 *
 * - fopen(path, "rb") devuelve un FILE* o NULL. "rb" solicita lectura binaria, evitando conversiones de texto
 *    en sistemas que las aplican. err informa errno y finaliza.
 *
 * - fread(ptr, size, count, stream) devuelve cuántos elementos completos se leyeron; aquí se pide un registro
 *    de sizeof(SimpleRecord). Si devuelve menos de uno, el bucle termina; feof() y ferror() permiten
 *    distinguir fin de archivo de error de lectura.
 *
 * - printf imprime el registro y devuelve un número negativo si falla la salida. fclose cierra el flujo y
 *    puede devolver EOF ante error.
 *
 * - La lectura directa de una estructura es dependiente de compilador/arquitectura por el padding y la
 *    representación de int/double; el archivo binario no es portable tal cual.
 */
