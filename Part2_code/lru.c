#include <stdio.h>
#include <stdlib.h>

FILE* openfile(const char* filename)
{
    FILE *fptr;

    fptr = fopen(filename, "r");

    if (fptr == NULL) {
        printf("Failed to open file \n");
        return NULL;
    }

    return fptr;
}

int main(int argc, char* argv[])
{
    if (argc != 4) {
        printf("Usage: ./lru no_phys_pages page_size filename\n");
    }

    int noPhysPages = atoi(argv[1]);
    int pageSize = atoi(argv[2]);
    const char* filename = argv[3];

    int* frames = calloc(noPhysPages, sizeof(int));
    int* accessTime = calloc(noPhysPages, sizeof(int));

    int timer = 0;
    int pageFaults = 0;

    for (int i = 0; i < noPhysPages; i++)
    {
        frames[i] = -1;
        accessTime[i] = 0;
    }

    FILE *fptr;
    fptr = openfile(filename);

    if (fptr == NULL) {
        return 1;
    }

    char buffer[256];

    while (fgets(buffer, sizeof(buffer), fptr) != NULL)
    {
        int address = atoi(buffer);
        int virtualPage = (address / pageSize);

        int found = 0;

        for (int i = 0; i < noPhysPages; i++) {
            if (virtualPage == frames[i]) {
                found = 1;

                timer++;
                accessTime[i] = timer;
                break;
            }
        }

        if (found == 1) {

            continue;
        }

        int leastAccessedIndex = 0;

        for (int i = 0; i < noPhysPages; i++) {
            if (accessTime[i] < accessTime[leastAccessedIndex]) {
                leastAccessedIndex = i;
            }
        }

        timer++;
        accessTime[leastAccessedIndex] = timer;

        frames[leastAccessedIndex] = virtualPage;
        pageFaults++;
    }

    printf("%d\n", pageFaults);
    fclose(fptr);

    return 0;
}