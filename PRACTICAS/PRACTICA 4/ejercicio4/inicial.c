#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    // Abrir output.txt para escribir, crearlo si no existe y vaciarlo antes.
    // 0600 permite leer y escribir al propietario, pero no a otros usuarios.
    int fd = open("output.txt", O_CREAT | O_TRUNC | O_WRONLY, 0600);
    int i;

    // open devuelve -1 si no pudo abrir o crear el fichero.
    if (fd == -1) {
        perror("open");
        return EXIT_FAILURE;
    }

    // pwrite recibe descriptor, datos, cantidad y posición absoluta del fichero.
    // El padre escribe el bloque inicial de ceros en las posiciones 0 a 4.
    if (pwrite(fd, "00000", 5, 0) == -1) {
        perror("pwrite");
        close(fd);
        return EXIT_FAILURE;
    }

    // Crear nueve hijos; cada uno escribirá un bloque distinto.
    for (i = 1; i < 10; i++) {
        pid_t pid = fork();

        // fork devuelve -1 si falla, 0 al hijo y el PID del hijo al padre.
        if (pid == -1) {
            perror("fork");
            close(fd);
            return EXIT_FAILURE;
        }

        if (pid == 0) {
            char block[5];
            int j;

            // Convertir el número del hijo en cinco caracteres iguales.
            for (j = 0; j < 5; j++) {
                block[j] = '0' + i;
            }

            // i * 5 coloca el bloque justo después del bloque anterior.
            // pwrite usa una posición propia y evita carreras con lseek/write.
            if (pwrite(fd, block, sizeof(block),  i * 5) == -1) {
                perror("pwrite");
                _exit(EXIT_FAILURE);
            }
            close(fd);
            _exit(EXIT_SUCCESS);
        }
    }

    // wait devuelve el PID de un hijo terminado y -1 cuando ya no quedan.
    while (wait(NULL) > 0) {
    }

    close(fd);
    return EXIT_SUCCESS;
}

/*
 * Comentarios:
 *
 * - main abre output.txt y crea nueve hijos; cada hijo genera cinco caracteres y escribe su bloque en una
 *    posición absoluta distinta. Devuelve EXIT_SUCCESS o EXIT_FAILURE.
 *
 * - open(path, flags, mode) devuelve un descriptor >= 0 o -1 con errno. O_CREAT crea el archivo, O_TRUNC lo
 *    vacía y O_WRONLY habilita escritura; 0600 limita permisos al dueño.
 *
 * - fork() devuelve -1 en error, 0 en el hijo y el PID positivo en el padre. Tras fork, ambos procesos heredan
 *    fd, pero pwrite permite ubicaciones explícitas sin compartir una posición que avance como ocurriría con
 *    lseek/write.
 *
 * - pwrite(fd, buffer, count, offset) escribe hasta count bytes desde offset y devuelve la cantidad escrita o
 *    -1. Aquí solo se comprueba -1, no escrituras parciales; los offsets distintos permiten que los hijos
 *    escriban concurrentemente sin solaparse.
 *
 * - wait(NULL) bloquea hasta que termine cualquier hijo y devuelve su PID o -1. Repetirlo hasta no obtener un
 *    PID espera a los hijos y evita zombis; no se inspeccionan sus estados. close(fd) libera el descriptor
 *    heredado en cada proceso.
 *
 * - No se necesita mutex/semaforo para proteger el contenido porque cada proceso escribe una región diferente
 *    con pwrite; wait solo sincroniza la terminación antes de cerrar.
 */
