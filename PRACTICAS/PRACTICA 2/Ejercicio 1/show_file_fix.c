#include <stdio.h>
#include <stdlib.h>
#include <err.h>

int main(int argc, char* argv[]) {
    // FILE* representa un flujo gestionado por stdio; se cierra con fclose.
    FILE* file=NULL;
    // c almacena un byte, suficiente para copiar cualquier valor del archivo sin interpretarlo.
    unsigned char c;
    size_t ret;

    if (argc!=2) {
        // argv[0] es el nombre del programa; el único argumento adicional es la ruta.
        fprintf(stderr,"Usage: %s <file_name>\n",argv[0]);
        exit(1);
    }

    /* Open file */
    if ((file = fopen(argv[1], "r")) == NULL)
        err(2,"The input file %s could not be opened",argv[1]);

    /* Read file byte by byte */
    while (fread(&c, sizeof(c), 1, file) == 1) {
        /* Print byte to stdout */
        // Se comprueba cada escritura para no perder silenciosamente bytes en la salida.
        ret=fwrite(&c, sizeof(c), 1, stdout);

        if (ret != 1){
            fclose(file);
            err(3,"fwrite() failed!!");
        }
    }

    // Cerrar el flujo aunque la lectura haya terminado por EOF.
    fclose(file);
    return 0;
}

/*
 * Comentarios:
 *
 * - main(argc, argv) recibe la ruta en argv[1], copia el archivo a stdout y devuelve 0 si llega al final. Los
 *    errores de apertura y escritura salen mediante err() con estados 2 y 3; los argumentos incorrectos
 *    producen estado 1.
 *
 * - fopen(path, "r") abre un flujo de lectura y devuelve NULL si falla. err(status, ...) imprime el mensaje
 *    junto con la causa del sistema (errno) y finaliza el proceso.
 *
 * - fread(ptr, size, count, stream) devuelve cuántos elementos completos pudo leer. Este programa solicita un
 *    byte cada vez; si devuelve menos de uno, el bucle termina. Para separar fin de archivo de error de
 *    lectura se debe consultar feof() y ferror().
 *
 * - fwrite(ptr, size, count, stream) devuelve el número de elementos escritos; aquí se espera exactamente uno.
 *    fclose(stream) libera el flujo y devuelve EOF si falla.
 *
 * - stderr y stdout son flujos estándar FILE*. fread/fwrite trabajan con estos flujos, a diferencia de
 *    read/write, que reciben descriptores enteros.
 */