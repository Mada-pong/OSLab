#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#define SHMSIZE 128
#define SHM_R 0400
#define SHM_W 0200
#define BUFFER_SIZE 10

void delay(float number_of_seconds)
{
    // Storing start time
    clock_t start_time = clock();

    // Looping till required time is not achieved
    while (clock() - start_time < number_of_seconds * CLOCKS_PER_SEC);
}

int main(int argc, char **argv)
{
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
	shmp = (struct shm_struct *) shmat(shmid, addr, 0);
	shmp->write_index = 0;
	shmp->read_index = 0;
	shmp->bufferCount = 0;

	pid = fork();
	if (pid != 0) {
		/* here's the parent, acting as producer */
		while (var1 < 20) {
			/* write to shmem */
			var1++;

			while (shmp->bufferCount == BUFFER_SIZE); /* busy until there is an empty slot in the buffer */

			printf("Sending %d\n", var1); fflush(stdout);

			shmp->bufferArr[shmp->write_index] = var1;		
			shmp->write_index = (shmp->write_index + 1) % 10;

			shmp->bufferCount += 1;

			producerTimer = 0.1 + ((double)rand() / RAND_MAX) * 0.4;
			printf("Buffer Count %d\n", shmp->bufferCount); fflush(stdout);

			delay(producerTimer);
		}
		shmdt(addr);
		shmctl(shmid, IPC_RMID, shm_buf);
	} else {
		/* here's the child, acting as consumer */
		while (var2 < 20) {
			/* read from shmem */

			while (shmp->bufferCount == 0); /* busy until there is something in the buffer */

			var2 = shmp->bufferArr[shmp->read_index];
			shmp->read_index = (shmp->read_index + 1) % 10;

			shmp->bufferCount -= 1;

			printf("Received %d\n", var2); fflush(stdout);

			consumerTimer = 0.2 + ((double)rand() / RAND_MAX) * 1.8;

			printf("Buffer Count %d\n", shmp->bufferCount); fflush(stdout);

			delay(consumerTimer);
		}
		shmdt(addr);
		shmctl(shmid, IPC_RMID, shm_buf);
	}
}

