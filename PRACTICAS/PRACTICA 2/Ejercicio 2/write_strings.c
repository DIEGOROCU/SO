#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <err.h>

int main(int argc, char* argv[])
{
    // file es el flujo destino; ret permite comprobar cada escritura completa.
    FILE* file=NULL;
    size_t ret;

    if (argc < 3) {
        // En C los arreglos de chars usan argv. [0] es nombre programa, [1] es file_name, del [2] en adelante son las strings.
        fprintf(stderr,"Usage: %s <file_name> <string> [string ...]\n",argv[0]);
        exit(1);
    }

    // "w" sobreescribe (trunca) el archivo si existe, o lo crea si no existe
    if ((file = fopen(argv[1], "w")) == NULL) {
        err(2,"The output file %s could not be opened",argv[1]);
    }

    // Iteramos por todos los strings introducidos por el usuario
    for (int i = 2; i < argc; i++) {
        // argv[i] sigue siendo válido durante main; no se reserva ni libera por separado.
        char* string = argv[i];

        // strlen cuenta chars sin incluir '\0'. +1 asegura que se escriba el byte '\0' delimitador en el fichero.
        ret = fwrite(string, strlen(string) + 1, 1, file);

        if (ret != 1){
            // Cerrar el archivo antes de terminar para no dejar recursos abiertos.
            fclose(file);
            err(3,"fwrite() failed!!");
        }
    }

    // El flujo debe cerrarse para vaciar sus datos pendientes y liberar el recurso.
    fclose(file);

	return 0;
}

/*
 * Comentarios:
 *
 * - main(argc, argv) espera una ruta en argv[1] y una o más cadenas desde argv[2]. Devuelve 0 al completar o
 *    termina con exit/err ante argumentos, apertura o escritura inválidos.
 *
 * - fopen(path, "w") devuelve un FILE* o NULL; el modo "w" crea el archivo o trunca el existente. err(status,
 *    ...) informa del error del sistema mediante errno y termina.
 *
 * - strlen(string) cuenta bytes/caracteres hasta '\0', sin incluir el terminador. fwrite recibe dirección,
 *    tamaño de cada elemento, número de elementos y flujo; devuelve cuántos elementos escribió. Aquí se
 *    escribe un bloque de strlen+1 bytes para conservar el NUL.
 *
 * - argv[i] apunta a memoria de argumentos gestionada por el proceso; no se libera. fclose(file) cierra el
 *    flujo abierto por fopen y devuelve EOF si se produce un error.
 *
 * - Al ser flujo stdio, se usan FILE*, fwrite y fclose; no son equivalentes a write y close sobre un
 *    descriptor de archivo POSIX.
 */