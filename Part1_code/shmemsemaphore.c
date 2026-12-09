#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <semaphore.h>
#include <fcntl.h> /* For O_* constants */
#include <sys/wait.h>

#define SHMSIZE 128
#define SHM_R 0400
#define SHM_W 0200
#define BUFFER_SIZE 10

const char *semName1 = "/producer";
const char *semName2 = "/consumer";

void delay(float number_of_seconds)
{
    // Storing start time
    clock_t start_time = clock();

    // Looping till required time is not achieved
    while (clock() - start_time < number_of_seconds * CLOCKS_PER_SEC);
}

int main(int argc, char **argv)
{
	sem_t *sem_id1 = sem_open(semName1, O_CREAT, 0644, BUFFER_SIZE);
	sem_t *sem_id2 = sem_open(semName2, O_CREAT, 0644, 0);

	if (sem_id1 == SEM_FAILED || sem_id2 == SEM_FAILED) {
        perror("sem_open");
        exit(1);
    }

	struct shm_struct {
		int bufferArr[10];
		unsigned bufferCount;

		int write_index;
		int read_index;
	};
	volatile struct shm_struct *shmp = NULL;
	char *addr = NULL;
	pid_t pid = -1;
	int var1 = 0, var2 = 0, shmid = -1;
	struct shmid_ds *shm_buf;

	float producerTimer = 0;
	float consumerTimer = 0;

	/* allocate a chunk of shared memory */
	shmid = shmget(IPC_PRIVATE, SHMSIZE, IPC_CREAT | SHM_R | SHM_W);

    if (shmid == -1) { 
		perror("shmget"); exit(1); 
	}

    shmp = shmat(shmid, NULL, 0);

    if (shmp == (void*) -1) { 
		perror("shmat"); exit(1); 
	}
	shmp->write_index = 0;
	shmp->read_index = 0;
	shmp->bufferCount = 0;

	int status;

	pid = fork();
	if (pid != 0) {
		/* here's the parent, acting as producer */
		while (var1 < 100) {
			/* write to shmem */

			sem_wait(sem_id1);

			var1++;

			printf("Sending %d\n", var1); fflush(stdout);

			shmp->bufferArr[shmp->write_index] = var1;		
			shmp->write_index = (shmp->write_index + 1) % 10;

			shmp->bufferCount += 1;

			producerTimer = 0.1 + ((double)rand() / RAND_MAX) * 0.4;
			printf("Buffer Count %d\n", shmp->bufferCount); fflush(stdout);

			delay(producerTimer);

			sem_post(sem_id2);
		}
		shmdt(addr);
		shmctl(shmid, IPC_RMID, shm_buf);

		sem_close(sem_id1);
		sem_close(sem_id2);
		wait(&status);
		sem_unlink(semName1);
		sem_unlink(semName2);
	} else {
		/* here's the child, acting as consumer */
		while (var2 < 100) {
			/* read from shmem */

			sem_wait(sem_id2);

			var2 = shmp->bufferArr[shmp->read_index];
			shmp->read_index = (shmp->read_index + 1) % 10;

			shmp->bufferCount -= 1;

			printf("Received %d\n", var2); fflush(stdout);

			consumerTimer = 0.2 + ((double)rand() / RAND_MAX) * 1.8;

			printf("Buffer Count %d\n", shmp->bufferCount); fflush(stdout);

			delay(consumerTimer);

			sem_post(sem_id1);
		}
		shmdt(addr);
		shmctl(shmid, IPC_RMID, shm_buf);
		sem_close(sem_id1);
		sem_close(sem_id2);
	}
}

