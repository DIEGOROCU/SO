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

int* mapa;
sem_t* mutex;
sem_t* vacio;
sem_t* lleno;

void putServingsInPot(int servings)
{
	if (sem_wait(vacio) == -1) {
		return;
	}
	printf("[Cocinero %d] Rellenando caldero...\n", getpid());

	*mapa = servings;

	sem_post(lleno);

}

void cook(void)
{
	while(!finish) {
		putServingsInPot(M);
	}
}

void handler(int signo)
{
	finish = 1;
}

int main(int argc, char *argv[])
{
	int fd = shm_open("/caldero", O_CREAT | O_RDWR, 0666);
	ftruncate(fd, sizeof(int));

	mapa = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (mapa == MAP_FAILED) {
		perror("Error en la creacion del mapa");
	}

	*mapa = 0;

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
	sa.sa_handler = handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);

	cook();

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
