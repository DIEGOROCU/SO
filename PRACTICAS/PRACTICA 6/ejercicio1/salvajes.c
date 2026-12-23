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

#define NUMITER 3

int* mapa;
sem_t* mutex;
sem_t* vacio;
sem_t* lleno;

int getServingsFromPot(void)
{
	unsigned long id = (unsigned long) getpid();

	// El mutex protege la comprobación y el descuento de raciones en la memoria compartida.
    sem_wait(mutex);

	// Si no hay comida
    if (*mapa == 0) {
		// 1. Quien ha visto que no hay comida
        printf("[Savage %lu]: no hay comida, despertamos al cocinero\n", id);
		// 2. Se avisa al cocinero
        sem_post(vacio);
		// 3. Se duerme
		// El proceso queda bloqueado hasta que el cocinero publique el pote lleno.
        sem_wait(lleno);
    }

	// Una vez hay comida
    *mapa -= 1;
    printf("[Savage %lu] coge una racion. Quedan: %d raciones\n", id, *mapa);

    sem_post(mutex);
    return 0;
}

void eat(void)
{
	unsigned long id = (unsigned long) getpid();
	printf("Savage %lu eating\n", id);
	sleep(rand() % 5);
}

void savages(void)
{
	for (int i = 0; i < NUMITER; i++){
		getServingsFromPot();
		eat();
	}
}

int main(int argc, char *argv[])
{
	// Se conectan al objeto compartido y a los semáforos que debe haber creado el cocinero.
	int fd = shm_open("/caldero", O_RDWR, 0666);
	if (fd == -1) {
		perror("Primero crea el cocinero");
		exit(EXIT_FAILURE);
	}
	mapa = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (mapa == MAP_FAILED) {
		perror("Error en la creacion del mapa");
	}

	mutex = sem_open("/mutex", 0);
	if (mutex == SEM_FAILED) {
		perror("Error en la apertura del semaforo mutex");
	}
	vacio = sem_open("/vacio", 0);
	if (vacio == SEM_FAILED) {
		perror("Error en la apertura del semaforo vacio");
	}
	lleno = sem_open("/lleno", 0);
	if (lleno == SEM_FAILED) {
		perror("Error en la apertura del semaforo lleno");
	}

	savages();

	munmap(mapa, sizeof(int));
	close(fd);

	sem_close(mutex);
	sem_close(vacio);
	sem_close(lleno);

	return 0;
}

/*
 * Comentarios:
 *
 * - getServingsFromPot() adquiere mutex antes de consultar y modificar *mapa. Si no quedan raciones, avisa al
 *    cocinero con sem_post(vacio) y espera sem_wait(lleno); después resta una ración y libera mutex.
 *    sem_wait/sem_post devuelven 0 si funcionan y -1 ante error; sem_wait puede interrumpirse (EINTR). En este
 *    archivo sus resultados no se comprueban, por lo que un fallo podría dejar la sección crítica sin
 *    protección.
 *
 * - eat() muestra el PID y simula el tiempo de comida con sleep; getpid devuelve el PID del proceso. savages()
 *    repite NUMITER veces la toma de ración y la comida.
 *
 * - shm_open(name, O_RDWR, mode) abre el objeto compartido creado por el cocinero y devuelve descriptor o -1.
 *    mmap con MAP_SHARED mapea la variable entre procesos; MAP_FAILED indica error y munmap libera el mapeo.
 *    close cierra el descriptor.
 *
 * - sem_open(name, 0) abre un semáforo nombrado y devuelve SEM_FAILED si falla. mutex guarda exclusión mutua;
 *    vacio notifica al cocinero que debe rellenar, y lleno notifica que puede consumirse. sem_close cierra
 *    referencias del proceso; unlink lo hace el cocinero al terminar, no cada salvaje.
 *
 * - main conecta los recursos, ejecuta savages y limpia mapeo, descriptor y semáforos. Los errores de
 *    apertura/mapeo se imprimen con perror, pero en varios casos no se aborta y el programa sigue;
 *    sem_close/munmap/close también pueden fallar. getServingsFromPot siempre devuelve 0, así que actualmente
 *    ese retorno no comunica fallos.
 */
