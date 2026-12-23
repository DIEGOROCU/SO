#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>

#define M 10

int finish = 0;

// mapa apunta a la ración compartida; los semáforos coordinan vaciado y rellenado.
int* mapa;
sem_t* mutex;
sem_t* vacio;
sem_t* lleno;

void putServingsInPot(int servings)
{
	// El semáforo vacio sincroniza al cocinero con un salvaje que necesita rellenar el pote.
	if (sem_wait(vacio) == -1) {
		return;
	}
	printf("[Cocinero %d] Rellenando caldero...\n", getpid());

	*mapa = servings;

	// Publica que hay raciones y permite que un salvaje bloqueado continúe.
	sem_post(lleno);

}

void cook(void)
{
	// Continúa rellenando hasta que una señal pone finish a verdadero.
	while(!finish) {
		putServingsInPot(M);
	}
}

void handler(int signo)
{
	// El manejador solo marca la petición; cook consulta la bandera entre iteraciones.
	finish = 1;
}

int main(int argc, char *argv[])
{
	// shm_open crea/abre un objeto compartido y sem_open obtiene semáforos con nombre.
	int fd = shm_open("/caldero", O_CREAT | O_RDWR, 0666);
	// El objeto compartido debe tener espacio para el entero antes de mapearlo.
	ftruncate(fd, sizeof(int));

	mapa = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (mapa == MAP_FAILED) {
		perror("Error en la creacion del mapa");
	}

	*mapa = 0;

	// Al crearlos, mutex empieza disponible y vacio/lleno a cero; sem_open conserva valores si ya existían.
	mutex = sem_open("/mutex", O_CREAT, 0666, 1);
	if (mutex == SEM_FAILED) {
		perror("Error en la creacion del semaforo mutex");
	}
	vacio = sem_open("/vacio", O_CREAT, 0666, 0);
	if (vacio == SEM_FAILED) {
		perror("Error en la creacion del semaforo vacio");
	}
	lleno = sem_open("/lleno", O_CREAT, 0666, 0);
	if (lleno == SEM_FAILED) {
		perror("Error en la creacion del semaforo lleno");
	}

	struct sigaction sa;
	// Preparar un manejador común para solicitar la terminación de cook().
	sa.sa_handler = handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);

	cook();

	// Desmapear y cerrar los recursos locales antes de eliminar sus nombres compartidos.
	munmap(mapa, sizeof(int));
	close(fd);
	shm_unlink("/caldero");

	sem_close(mutex);
	sem_close(vacio);
	sem_close(lleno);
	sem_unlink("/mutex");
	sem_unlink("/vacio");
	sem_unlink("/lleno");

	return 0;
}

/*
 * Comentarios:
 *
 * - putServingsInPot(servings) espera a que un salvaje anuncie pote vacío mediante vacio, escribe la cantidad
 *    en la memoria compartida y publica lleno. sem_wait devuelve 0 o -1 (por ejemplo, con errno=EINTR si una
 *    señal interrumpe la espera); sem_post devuelve 0 o -1. Aquí el fallo de sem_wait solo hace que la función
 *    retorne, sin propagar el error.
 *
 * - cook() repite el rellenado hasta que finish cambia. handler(signo) marca esa petición al recibir
 *    SIGINT/SIGTERM. La bandera debería ser sig_atomic_t para comunicación segura entre manejador y flujo
 *    principal; sigaction instala el manejador y puede fallar.
 *
 * - shm_open(name, flags, mode) devuelve un descriptor o -1. ftruncate(fd, size) ajusta el tamaño y devuelve
 *    0/-1. mmap(NULL, size, prot, MAP_SHARED, fd, 0) mapea memoria visible por otros procesos; devuelve
 *    MAP_FAILED ante error y se libera con munmap.
 *
 * - sem_open(name, O_CREAT, mode, initial) abre/crea semáforo nombrado y devuelve SEM_FAILED ante error. mutex
 *    se abre pero no se usa en este archivo; vacio coordina el aviso de pote vacío y lleno el aviso de pote
 *    preparado. sem_close libera la referencia local y sem_unlink elimina el nombre compartido.
 *
 * - main inicializa recursos compartidos, atiende señales, ejecuta cook y limpia con
 *    munmap/close/shm_unlink/sem_close/sem_unlink. Esas llamadas devuelven estados de error que no se
 *    comprueban; tras varios fallos de inicialización el código continúa usando recursos inválidos. Este
 *    resumen documenta el estado actual sin cambiarlo.
 */
