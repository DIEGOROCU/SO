#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h> // Define los flags O_RDONLY, O_WRONLY, O_CREAT...
#include <unistd.h> // Funciones estándar POSIX como read, write, close...
#include <errno.h> // Variable global errno para chequear causas de errores

// Función que clona de fdo (descriptor origen) a fdd (descriptor destino)
int copy(int fdo, int fdd)
{
    // Los argumentos son descriptores POSIX ya abiertos, no flujos FILE*.
    char buffer[512]; // Array en la pila para el chunk temporal
    ssize_t bytes_read; // ssize_t permite números negativos para indicar errores, size_t no.
    ssize_t bytes_written;

    // read retorna bytes leídos. Si retorna > 0, procesamos el buffer. 0 es EOF. -1 es error.
    while ((bytes_read = read(fdo, buffer, sizeof(buffer))) > 0) {
        bytes_written = write(fdd, buffer, bytes_read); // Escribe exactamente lo que se leyó

        if (bytes_written == -1) {
            return -1; // Fallo de escritura
        }

        // Caso raro: si no escribió TODO el chunk, consideramos que falló (ej: disco lleno)
        if (bytes_written != bytes_read) {
            errno = EIO; // Seteamos el error I/O manualmente
            return -1;
        }
    }

    // Si salimos del while porque bytes_read == -1, devolvemos error
    return bytes_read == -1 ? -1 : 0; 
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <source_file> <destination_file>\n", argv[0]);
        return 1;
    }

	// open es la syscall POSIX base, devuelve un int (file descriptor), no un puntero a FILE
	int fdo = open(argv[1], O_RDONLY); // Solo lectura
	if (fdo == -1) {
		perror("The source file could not be opened");
		return 2;
	}

	// O_CREAT requiere el 3er parámetro (permisos octales 0666 = lectura/escritura).
	// O_TRUNC vacía el archivo a 0 bytes si ya existía antes de abrirlo.
	int fdd = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (fdd == -1) {
		perror("The destination file could not be opened");
		close(fdo); // Siempre cerrar origen si fallamos acá para evitar leaks de descriptores
		return 3;
	}

	if (copy(fdo, fdd) == -1) {
		perror("The file could not be copied");
		close(fdo);
		close(fdd);
		return 4;
	}

	// Siempre cerrar los File Descriptors antes de terminar
	close(fdo);
	close(fdd);

	return 0;
}

/*
 * Comentarios:
 *
 * - copy(fdo, fdd) transfiere bloques desde el descriptor origen fdo al destino fdd. Devuelve 0 al alcanzar
 *    EOF y -1 si read/write falla o si write completa menos bytes de los solicitados. read devuelve bytes
 *    leídos, 0 en EOF y -1 ante error; write devuelve bytes escritos o -1. Las escrituras parciales requieren
 *    normalmente un bucle, pero esta práctica las considera error y asigna EIO a errno.
 *
 * - main(argc, argv) abre las rutas de argv[1] y argv[2], invoca copy y devuelve distintos códigos para
 *    argumentos, apertura o copia fallidos. open devuelve un descriptor >= 0 o -1, con errno como causa;
 *    perror presenta ese motivo.
 *
 * - O_RDONLY abre el origen para lectura. O_WRONLY | O_CREAT | O_TRUNC abre el destino para escritura, lo crea
 *    si falta y lo vacía si ya existía; 0666 son permisos iniciales sujetos a umask. close(fd) libera cada
 *    descriptor y devuelve 0 o -1.
 *
 * - buffer es memoria automática de la pila y se reutiliza por bloques; no requiere free. Se cierran ambos
 *    descriptores también en las rutas de error de copia.
 */
