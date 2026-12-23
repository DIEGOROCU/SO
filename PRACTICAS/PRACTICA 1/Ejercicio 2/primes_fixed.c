#include <stdio.h>
#include <stdlib.h>

// is_prime comprueba si x es primo.
int is_prime(int x); 
void compute_primes(int result[], int n);
int sum(int arr[], int n);

int main() {
    int primes[10]; // Array de tamaño fijo reservado en la pila
    // Se pasa 'primes' por referencia (decaimiento a puntero).
    // La función escribe directamente en este array; no se necesita malloc ni free.
    compute_primes(primes, 10);
    int total = sum(primes, 10);
    printf("The sum of the first 10 primes is: %d\n", total);
    return 0; // Código 0 indica éxito en la ejecución
}

int sum(int arr[], int n) {
    int i;
    int total = 0; // Obligatorio inicializar a 0 para no arrastrar basura de memoria
    for(i=0; i<n; i++) {
        total += arr[i]; // Equivalente a total = total + arr[i]
    }
    return total;
}

void compute_primes(int result[], int n) {
    int i = 0;
    int x = 2;
    while(i < n) {
        if(is_prime(x)) {
            result[i] = x;
            i++;
        }
        x++; // Siempre se incrementa, de lo contrario causaría bucle infinito
    }
    return;
}

int is_prime(int x) {
    if(x == 2) return 1; // Excepción explícita para el único primo par
    
    // El operador % (módulo) obtiene el resto de la división
    if(x % 2 == 0) {
        return 0;
    }
    // i+=2 va comprobando solo impares para ahorrar iteraciones
    for(int i=3; i<x; i+=2) {
        if(x % i == 0) {
            return 0;
        }
    }
    return 1;
}

/*
 * Comentarios:
 *
 * - compute_primes(result, n) busca candidatos desde 2 y guarda los n primeros primos en result. result apunta
 *    al array que proporciona quien llama y n es su capacidad; no devuelve valor. Incrementar x en cada
 *    iteración evita repetir indefinidamente un candidato compuesto.
 *
 * - is_prime(x) devuelve 1 cuando x es primo y 0 cuando es compuesto. Trata 2 de forma explícita y luego solo
 *    prueba divisores impares. No informa de errores porque su entrada es un entero y su resultado es una
 *    bandera.
 *
 * - sum(arr, n) recorre n enteros desde arr, acumula su suma en total y devuelve el resultado como int. El
 *    array debe contener al menos n elementos.
 *
 * - main no recibe argumentos en esta versión: reserva primes en la pila, llama a las dos funciones y devuelve
 *    0 al terminar; no hay reserva dinámica que liberar.
 *
 * - printf escribe el resultado en la salida estándar; su valor de retorno permite detectar errores de
 *    escritura, aunque aquí no se comprueba.
 */
