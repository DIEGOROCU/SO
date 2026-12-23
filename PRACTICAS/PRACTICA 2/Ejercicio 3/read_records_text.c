#include <stdio.h>
#include <stdlib.h>
#include <err.h>

#define LABEL_MAX_LEN 15
// Truco del preprocesador C (Stringification).
// x se expande, y STR_HELPER envuelve su valor en comillas ""
#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x) 

typedef struct {
    int id;
    double value;
    char label[LABEL_MAX_LEN + 1];
} SimpleRecord;

int main(int argc, char *argv[])
{
    // Los campos de record se rellenan desde el texto mediante fscanf.
    FILE *file = NULL;
    // record se reutiliza para cada fila; fscanf escribe cada campo en su dirección.
    SimpleRecord record;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file_name>\n", argv[0]);
        exit(1);
    }

    // "r" normal para texto
    if ((file = fopen(argv[1], "r")) == NULL) {
        err(2, "The input file %s could not be opened", argv[1]);
    }

    // fscanf parsea el texto según el formato dado. 
    // %d lee entero, %lf lee double, %15s (generado por el macro) lee string hasta 15 chars o espacio
    // Devuelve el número de argumentos leídos exitosamente. Debe ser 3.
    while (fscanf(file, "%d %lf %" STR(LABEL_MAX_LEN) "s",
                  &record.id, &record.value, record.label) == 3) {
        // Solo se muestra el registro si los tres campos se leyeron correctamente.
        printf("ID:%d, Valor:%.2f, Etiqueta: '%s'\n",
               record.id, record.value, record.label);
    }

    // Cerrar el flujo después de terminar el parseo, también cuando se alcanza EOF.
    fclose(file);
    return 0;
}

/*
 * Comentarios:
 *
 * - main(argc, argv) abre el archivo de texto argv[1], parsea registros y muestra sus campos. Devuelve 0 al
 *    finalizar; ante argumentos incorrectos termina con 1 y ante fallo de fopen usa err con estado 2 y el
 *    mensaje asociado a errno.
 *
 * - fscanf(file, formato, ...) lee campos formateados y devuelve el número de asignaciones completadas; aquí
 *    se exigen 3 (id, value y label). Un resultado menor puede señalar EOF o una línea mal formada; el
 *    programa actual solo termina el bucle.
 *
 * - STR(LABEL_MAX_LEN) convierte la macro en el ancho máximo de %s. STR_HELPER aplica la expansión del
 *    preprocesador antes de convertirla en texto; el ancho evita desbordar el array label, cuyo espacio extra
 *    guarda el terminador NUL.
 *
 * - printf devuelve un valor negativo si falla al escribir en stdout; fclose(file) cierra el FILE* y puede
 *    devolver EOF si falla el vaciado/cierre del flujo.
 */
