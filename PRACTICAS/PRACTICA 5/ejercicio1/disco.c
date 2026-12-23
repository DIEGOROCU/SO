#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <pthread.h>

#define CAPACITY 5
#define VIPSTR(vip) ((vip) ? "  vip  " : "not vip")

struct argumento {
	int id;
	bool isVip;
};

// El mutex protege los contadores compartidos; las condiciones mantienen a los hilos esperando por grupo.
pthread_mutex_t mutex;
pthread_cond_t cond_vip;
pthread_cond_t cond_normal;
int clientesDentro;
int vipsEsperando;

void enter_vip_client(int id)
{
	// pthread_mutex_lock(&mutex) entra en la sección crítica; solo un hilo puede modificar aquí los contadores.
	pthread_mutex_lock(&mutex);

	// Se marca la espera antes de competir por una plaza para dar prioridad a los VIPs.
	vipsEsperando++;

	while (clientesDentro >= CAPACITY) {
		// pthread_cond_wait libera mutex mientras espera y lo readquiere al despertar; el while vuelve a validar.
		pthread_cond_wait(&cond_vip, &mutex);
	}

	// Ambos contadores cambian bajo mutex para que ningún otro hilo observe una actualización parcial.
	clientesDentro++;
	vipsEsperando--;
	printf("Client %2d (  vip  ) enters disco. Inside: %d\n", id, clientesDentro);

	// Liberar mutex permite que otro hilo compruebe el aforo y los turnos.
	pthread_mutex_unlock(&mutex);
}

void enter_normal_client(int id)
{
	// Adquirir el mismo mutex hace que la comprobación del aforo y la prioridad sea indivisible.
	pthread_mutex_lock(&mutex);

	// Los clientes normales ceden el turno si el local está lleno o hay VIPs esperando.
	while (clientesDentro >= CAPACITY || vipsEsperando > 0) {
		// Se reevalúa la condición al despertar porque otro hilo puede haber entrado primero.
		pthread_cond_wait(&cond_normal, &mutex);
	}

	// Solo se entra después de confirmar ambas condiciones mientras se posee mutex.
	clientesDentro++;
	printf("Client %2d (not vip) enters disco. Inside: %d\n", id, clientesDentro);

	// Soltar el mutex antes de bailar permite que otros clientes entren.
	pthread_mutex_unlock(&mutex);

}

void dance(int id, int isVip)
{
	printf("Client %2d (%s) dancing in disco\n", id, VIPSTR(isVip));
	// La simulación ocurre fuera del mutex para no bloquear la entrada y salida de otros hilos.
	sleep((rand() % 3) + 1);
}

void disco_exit(int id, int isVip)
{

	// Liberar una plaza y avisar a la clase que debe tener el siguiente turno.
	pthread_mutex_lock(&mutex);

	// El cliente deja de ocupar plaza; se hace bajo el mutex para no superar CAPACITY al admitir otro.
	clientesDentro--;
	printf("Client %2d (%s) leaves disco. Inside: %d\n", id, VIPSTR(isVip), clientesDentro);

	if (vipsEsperando > 0) {
		// La señal despierta a un VIP; no garantiza que sea el VIP que lleva más tiempo esperando.
		pthread_cond_signal(&cond_vip);
	}
	else {
		// Sin VIPs pendientes, una plaza queda disponible para un cliente normal.
		pthread_cond_signal(&cond_normal);
	}

	pthread_mutex_unlock(&mutex);
}

void *client(void *arg)
{
	// Cada hilo recibe su propia estructura, creada por main y transferida aquí.
	struct argumento *entrada = (struct argumento *)arg;
	int id = entrada->id;
	bool isVip = entrada->isVip;
	// Guardamos los campos localmente antes de liberar la estructura del heap.
	free(entrada);

	// Elegir la cola de entrada según la categoría indicada en el archivo.
	if (isVip) {
		enter_vip_client(id);
	}
	else {
		enter_normal_client(id);
	}
	dance(id, isVip);
	disco_exit(id, isVip);

	return NULL;
}

int main(int argc, char *argv[])
{

	// El archivo especifica cuántos clientes crear y si cada uno es VIP (1) o normal (0).
	if (argc < 2) {
        fprintf(stderr,"Usage: %s <file_name>\n",argv[0]);
        exit(1);
    }

    FILE *archivo = fopen(argv[1], "r");
    if (!archivo) {
        perror("Error al abrir el archivo");
        return 1;
    }

	// Leemos la cantidad de clientes
	int cantidad;
	if (fscanf(archivo, "%d", &cantidad) != 1 || cantidad < 0) {
		fclose(archivo);
        perror("Error al leer los clientes");
		// El original informa del error, pero continúa; se conserva ese comportamiento.
    }

	// Las variables de sincronización se comparten entre los hilos del proceso.
	pthread_mutex_init(&mutex, NULL);
	pthread_cond_init(&cond_vip, NULL);
    pthread_cond_init(&cond_normal, NULL);

	// Inicializamos la lista de clientes
	clientesDentro = 0;
	vipsEsperando = 0;
	int i = 0;
	// Reservar espacio para los tipos de cliente y los IDs que pthread_create escribe en thread_ids.
	int *listaClientes = malloc(cantidad * sizeof(int));
	pthread_t *thread_ids = malloc(cantidad * sizeof(pthread_t));
	// Leemos los clientes
	for (i = 0; i < cantidad ; i++){
		// Solo se admiten las categorías 0 (normal) y 1 (VIP).
		if (fscanf(archivo, "%d", &listaClientes[i]) != 1 || listaClientes[i] < 0 || listaClientes[i] > 1) {
			free(listaClientes);
			fclose(archivo);
        	perror("Error al leer el cliente ");
    	}
		else {
			struct argumento* arg = malloc(sizeof(struct argumento));
			// El hilo toma posesión de arg; client() lo libera al leer sus campos.
			arg->id = i;
			arg->isVip = listaClientes[i];
			// pthread_create escribe aquí el ID; recibe atributos por defecto, la función client y su argumento.
			pthread_create(&thread_ids[i], NULL, client, arg);
		}
	}

	// pthread_join bloquea hasta que termine cada hilo; así no se destruyen recursos aún en uso.
	for (i = 0; i < cantidad; i++) {
		pthread_join(thread_ids[i], NULL);
	}

	// Destruir mutex/condiciones solo después del join, cuando ya no hay hilos que puedan usarlos.
	pthread_mutex_destroy(&mutex);
	pthread_cond_destroy(&cond_vip);
    pthread_cond_destroy(&cond_normal);
	free(listaClientes);
	free(thread_ids);
    fclose(archivo);

    return 0;
}

/*
 * Comentarios:
 *
 * - Objetivo: cada hilo representa a un cliente y ejecuta la secuencia de entrada, baile y salida; CAPACITY es el aforo máximo, clientesDentro cuenta los que ya están dentro y vipsEsperando cuenta los VIPs que todavía esperan para entrar.
 *
 * - Mutex: un mutex es un cerrojo de exclusión mutua que protege datos compartidos; pthread_mutex_lock(&mutex) adquiere el cerrojo y espera si otro hilo lo posee, mientras pthread_mutex_unlock(&mutex) lo libera. Ambas funciones reciben la dirección del objeto y devuelven 0 si tienen éxito o un código de error directamente (no usan errno); aquí sus retornos no se comprueban.
 *
 * - Inicialización y destrucción: pthread_mutex_init(&mutex, NULL) prepara el mutex con atributos por defecto y pthread_cond_init(&cond, NULL) prepara una condición; NULL significa usar los atributos predeterminados. Cada init devuelve 0 o un código de error. pthread_mutex_destroy(&mutex) y pthread_cond_destroy(&cond) liberan sus recursos y solo deben llamarse cuando ningún hilo los usa o espera; también devuelven 0 o un código de error.
 *
 * - Variables de condición: pthread_cond_wait(&cond, &mutex) requiere que el hilo tenga mutex adquirido; libera el mutex y bloquea el hilo de forma atómica, y lo readquiere antes de retornar. Puede despertar sin que la condición lógica se cumpla, por eso siempre se usa dentro de while y se vuelve a revisar el estado protegido. Retorna 0 o un código de error directamente.
 *
 * - Avisos: pthread_cond_signal(&cond) recibe una condición y despierta como máximo a un hilo que espera en ella; no elige necesariamente al más antiguo. pthread_cond_broadcast(&cond) despierta a todos los que esperan, que competirán después por mutex; este programa no la usa. Ambas devuelven 0 o un código de error directamente.
 *
 * - Prioridad y orden: los normales esperan si el local está lleno o si queda algún VIP esperando; al salir alguien, disco_exit avisa primero a la condición VIP y solo avisa a la normal cuando no hay VIPs pendientes. Las condiciones separan ambos grupos, pero signal no implementa una cola FIFO: este código no garantiza el orden estricto de llegada dentro de cada grupo que pide el enunciado.
 *
 * - Hilos: pthread_create(&thread_id, NULL, client, arg) escribe el identificador en thread_id, usa atributos por defecto, ejecuta una función con firma void *func(void *) y le pasa arg; devuelve 0 o un código de error directamente. pthread_join(thread_id, NULL) espera a que acabe ese hilo y descarta su valor de retorno; devuelve 0 o un código de error. El programa no comprueba estos retornos.
 *
 * - Argumentos y memoria: main reserva una estructura argumento en el heap para cada hilo y client copia id/isVip a variables locales antes de llamar a free; malloc devuelve NULL si falla y free libera la reserva. El código no comprueba todos los malloc. El archivo contiene primero M y después M valores 0/1; fopen devuelve NULL si falla, fscanf devuelve el número de campos asignados y fclose cierra el flujo.
 *
 * - El enunciado menciona mutexes y variables de condición: aquí no se usan semáforos. El mutex protege los contadores y las variables pthread_cond_t permiten dormir hasta que cambie el estado; dance duerme fuera de la sección crítica para que otros hilos puedan usar el aforo.
 */