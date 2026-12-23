#include <stdio.h>
#include <stdlib.h>

char *loadstr(FILE *input)
{
    // Devuelve una cadena heap terminada en NUL o NULL si no puede completar la lectura.
    unsigned char c;
    size_t len = 0;
    long pos;
    char *str;
    
    // ftell() devuelve la posición actual del marcador dentro del archivo.
    pos = ftell(input);
    if (pos == -1L) {
        return NULL;
    }

    // Bucle infinito: lee byte a byte hasta encontrar '\0' para saber el tamaño real de la string.
    while (1) {
        if (fread(&c, sizeof(c), 1, input) != 1) {
            return NULL;
        }
        if (c == '\0') {
            break; // Salir al encontrar el delimitador de cadena
        }
        len++;
    }

    // fseek() rebobina el archivo al punto 'pos' guardado anteriormente (SEEK_SET: absoluto desde el inicio)
    if (fseek(input, pos, SEEK_SET) != 0) {
        return NULL;
    }

    // Malloc reserva memoria en el heap (requiere free en el main). +1 para el '\0'.
    str = malloc(len + 1);
    if (str == NULL) {
        return NULL; // Fallo de asignación de memoria
    }

    // Leemos todo el bloque de golpe (más eficiente que byte a byte)
    if (fread(str, 1, len + 1, input) != len + 1) {
        free(str); // Limpiar en caso de error
        return NULL;
    }

    str[len] = '\0'; // Asegurarnos de que el caracter nulo está en la posición final

    return str; // Devolvemos el puntero al string creado dinámicamente
}

int main(int argc, char *argv[])
{
	FILE* file=NULL;
    char *str;

	if (argc < 2) {
        fprintf(stderr,"Usage: %s <file_name>\n",argv[0]);
        exit(1);
    }

    // rb = lectura en modo binario (importante en Windows para no convertir \n a \r\n automágicamente)
    if ((file = fopen(argv[1], "rb")) == NULL) {
        perror("The input file could not be opened");
        return 2;
    }
    
    // Ejecuta loadstr() y asigna a str hasta que devuelva NULL (fin del archivo o error)
    while((str = loadstr(file)) != NULL) {
        printf("%s\n", str);
        free(str); // Obligatorio liberar cada string devuelta por loadstr
    }

    fclose(file);
    return 0;
}

/*
 * Comentarios:
 *
 * - loadstr(input) lee desde el FILE* hasta encontrar el byte NUL que delimita una cadena. Primero guarda la
 *    posición con ftell(), cuenta bytes y vuelve con fseek(); luego reserva len+1 bytes, lee la cadena y
 *    devuelve el puntero. El llamador debe liberarlo con free(). Devuelve NULL si ftell/fseek falla, si falta
 *    el delimitador antes de un error/EOF o si malloc/fread falla; por eso main no puede distinguir EOF de un
 *    fallo usando solo NULL.
 *
 * - ftell(stream) devuelve la posición como long o -1L ante error. fseek(stream, pos, SEEK_SET) reubica el
 *    flujo desde el principio y devuelve 0 si tuvo éxito, distinto de 0 si falló.
 *
 * - fread(ptr, size, count, stream) devuelve el número de elementos completos leídos; aquí se comprueba que
 *    sea 1 para el byte y len+1 para la cadena completa.
 *
 * - malloc(size) devuelve memoria del heap o NULL; free(ptr) la libera. Cada cadena devuelta debe liberarse
 *    después de usarla para evitar fugas.
 *
 * - main(argc, argv) abre argv[1] en modo binario, procesa cadenas y devuelve códigos 0/1/2. fopen devuelve
 *    NULL si no puede abrir; perror explica errno. El modo "rb" evita traducción de bytes en plataformas que
 *    distinguen flujos de texto y binarios.
 */
