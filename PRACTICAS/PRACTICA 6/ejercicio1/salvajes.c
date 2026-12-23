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

    sem_wait(mutex);

	// Si no hay comida
    if (*mapa == 0) {
		// 1. Quien ha visto que no hay comida
        printf("[Savage %lu]: no hay comida, despertamos al cocinero\n", id);
		// 2. Se avisa al cocinero
        sem_post(vacio);
		// 3. Se duerme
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
