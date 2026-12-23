#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // Cabecera necesaria para usar getopt y sus variables (optind, optarg)

void print_help() {
    // Muestra la sintaxis y los argumentos; al ser void no comunica éxito o error.
    printf("Usage: ./getopt [ options ] title\n");
    // ... omitimos prints por brevedad, el original es igual
    printf("  -h: display this help message\n");
    printf("  -e: print even numbers instead of odd (default)\n");
    printf("  -l length: length of the sequence to be printed\n");
    printf("  title: name of the sequence to be printed\n");
}

int main(int argc, char *argv[]) {
    int opt;
    int is_even = 0; // Variable bandera (flag) manual
    int length = 10; 
    char *title = NULL; // Puntero nulo hasta que extraigamos el título

    // getopt itera los argumentos buscando 'h', 'e', 'l'. Los : indican que 'l' exige un valor adyacente (-l 5)
    while ((opt = getopt(argc, argv, "hel:")) != -1) {
        switch (opt) {
            case 'h':
                print_help();
                return 0;
            case 'e':
                is_even = 1;
                break;
            case 'l':
                // optarg es seteado por getopt apuntando al valor (string). atoi() convierte ASCII a Int
                length = atoi(optarg);
                break;
            default:
                print_help();
                return 1;
        }
    }

    // optind guarda el índice del primer argumento que NO es una opción de getopt (en este caso, title)
    if (optind < argc) {
        title = argv[optind];
    } else {
        printf("Error: Missing title argument.\n");
        print_help();
        return 1;
    }

    printf("Title: %s\n", title);
    
    int current;
    if (is_even == 1) {
        current = 2;
    } else {
        current = 1;
    }

    for (int i = 0; i < length; i++) {
        printf("%d ", current);
        current += 2;
    }
    printf("\n");

    return 0;
}

/*
 * Comentarios:
 *
 * - getopt(argc, argv, "hel:") recorre las opciones. Devuelve la letra de cada opción, -1 al terminar y '?'
 *    ante una opción desconocida o un argumento requerido ausente. Los dos puntos indican que -l recibe un
 *    valor, disponible en optarg; optind señala el índice del primer argumento que no es opción.
 *
 * - print_help() imprime el uso y las opciones en stdout; no recibe parámetros ni devuelve estado. El programa
 *    devuelve 0 al mostrar ayuda correctamente y 1 si la sintaxis no es válida o falta el título.
 *
 * - atoi(optarg) convierte el texto de -l en un int, pero no detecta de forma segura texto inválido ni
 *    desbordamientos; conviene validar la entrada con strtol.
 *
 * - main(argc, argv) recibe el número de argumentos y sus cadenas. El título se toma de argv[optind], y la
 *    bandera is_even decide si la secuencia comienza en 1 o 2.
 *
 * - printf imprime la cabecera y cada elemento; puede devolver un valor negativo si ocurre un error de salida,
 *    condición que esta práctica no comprueba.
 */
