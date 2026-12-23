/**
* This program calculates the sum of the first n prime
* numbers. Optionally, it allows the user to provide as argument the
* value of n, which is 10 by default.
*/
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

/**
* This function takes an array of integers and returns the sum of its n elements.
*/
int sum(int *arr, int n);

/**
* This function fills an array with the first n prime numbers.
*/
void compute_primes(int* result, int n);

/**
* This function returns 1 if the integer provided is a prime, 0 otherwise.
*/
int is_prime(int x);

int main(int argc, char **argv) {
    int n = 10; // by default the first 10 primes
    // argc cuenta también el nombre del programa; argv contiene los argumentos como cadenas.
    if(argc = 2) {
        // atoi convierte texto a entero, pero aquí el resultado no se guarda en n.
        atoi(argv[2]);
    }

    // malloc reserva n enteros en el heap; el resultado debe comprobarse y liberarse con free.
    int* primes = (int*)malloc(n*sizeof(int));
    compute_primes(primes, n);

    // La suma se calcula sobre los n elementos rellenados por compute_primes.
    int s = sum(primes, n);
    printf("The sum of the first %d primes is %d\n", n, s);

    free(primes);
    return 0;
}

int sum(int *arr, int n) {
    int i;
    int total;
    // Recorre el array recibido; arr apunta a sus elementos y n indica cuántos hay.
    for(i=0; i<n; i++) {
        // En este original, =+ asigna +arr[i] en vez de acumular y total no se inicializa.
        total =+ arr[i];
    }
    return total;
}

void compute_primes(int* result, int n) {
    int i = 0;
    int x = 2;
    // Intenta escribir n primos en result; x debería avanzar también cuando no es primo.
    while(i < n) {
        if(is_prime(x)) {
            result[i] = x;
            i++;
            x += 2;
        }
    }
    return;
}

int is_prime(int x) {
    // La comprobación de paridad también rechaza 2, aunque 2 sí es primo.
    if(x % 2 == 0) {
        return 0;
    }
    for(int i=3; i<x; i+=2) {
        if(x % i == 0) {
            return 0;
        }
    }
}

/*
 * Comentarios:
 *
 * - main(argc, argv) procesa los argumentos, reserva el array, calcula los primos y muestra su suma.
 *   argc es el número de argumentos y argv contiene sus cadenas; devuelve 0 si alcanza el final. El
 *   código actual no valida la reserva ni convierte correctamente el argumento: escribe argv[2] aunque
 *   con argc == 2 no existe.
 *
 * - compute_primes(result, n) pretende llenar el array result con n primos; no devuelve valor. En esta
 *   versión x solo avanza si encuentra un primo, por lo que puede quedar atrapada en un bucle cuando el
 *   candidato actual no lo es.
 *
 * - is_prime(x) pretende devolver 1 si x es primo y 0 si es compuesto. Aquí no devuelve 1 para los primos
 *   impares y rechaza el 2; además, el caso final no tiene return.
 *
 * - sum(arr, n) pretende devolver la suma de n enteros, pero total no se inicializa y =+ reemplaza su
 *   valor en vez de acumularlo. Estas son limitaciones del original, documentadas sin cambiar la lógica
 *   del ejercicio.
 *
 * - malloc(n * sizeof(int)) devuelve un puntero o NULL si falla; free(primes) libera memoria del heap.
 *   malloc debe comprobarse antes de usar el puntero.
 *
 * - atoi convierte una cadena numérica en int, pero no permite distinguir de forma fiable una entrada
 *   inválida de la cadena "0"; para validar se suele usar strtol.
 */
