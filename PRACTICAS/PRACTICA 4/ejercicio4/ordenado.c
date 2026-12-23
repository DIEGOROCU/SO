#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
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
    // El padre escribe el primer bloque de ceros en las posiciones 0 a 4.
    if (pwrite(fd, "00000", 5, 0) == -1) {
        perror("pwrite");
        close(fd);
        return EXIT_FAILURE;
    }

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

            // El hijo prepara cinco copias de su número.
            for (j = 0; j < 5; j++) {
                block[j] = '0' + i;
            }

            // i * 10 - 5 deja cinco ceros entre el bloque anterior y este.
            if (pwrite(fd, block, sizeof(block), i * 10 - 5) == -1) {
                perror("pwrite");
                _exit(EXIT_FAILURE);
            }
            close(fd);
            _exit(EXIT_SUCCESS);
        }

        // El padre espera para garantizar el orden de escritura.
        if (wait(NULL) == -1) {
            perror("wait");
            close(fd);
            return EXIT_FAILURE;
        }
        // No escribir ceros después del último bloque de nueves.
        if (i < 9 && pwrite(fd, "00000", 5, i * 10) == -1) {
            perror("pwrite");
            close(fd);
            return EXIT_FAILURE;
        }
    }

    close(fd);
    return EXIT_SUCCESS;
}

/*
 * Comentarios:
 *
 * - main abre output.txt, escribe el bloque inicial, crea un hijo por valor de i y espera a cada uno antes de
 *    que el padre escriba el separador siguiente. Devuelve EXIT_SUCCESS o EXIT_FAILURE según apertura,
 *    creación, escritura y espera.
 *
 * - open(path, flags, mode) devuelve un descriptor o -1 con errno. O_CREAT crea, O_TRUNC vacía y O_WRONLY
 *    habilita escritura; 0600 concede permisos al propietario.
 *
 * - fork() crea un hijo: -1 indica error, 0 identifica al hijo y el padre recibe el PID. El hijo prepara su
 *    bloque y termina con _exit para evitar vaciar buffers heredados.
 *
 * - pwrite(fd, buf, count, offset) escribe en una posición absoluta sin modificar el offset compartido;
 *    devuelve bytes escritos o -1. Cada bloque ocupa su región fija y el padre añade ceros entre bloques. Solo
 *    se detecta -1, no una escritura parcial.
 *
 * - wait(NULL) bloquea hasta la terminación de un hijo y devuelve su PID o -1. Esperar dentro del bucle fuerza
 *    que cada hijo termine antes de crear/escribir el siguiente intervalo, aunque las posiciones explícitas de
 *    pwrite ya evitan carreras por el offset.
 *
 * - close(fd) cierra el descriptor. No se usa mutex ni semáforo: wait serializa aquí el trabajo del padre con
 *    cada hijo y los procesos escriben en offsets separados.
 */
