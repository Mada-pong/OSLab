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
    if (argc != 4)
    {
        printf("Usage: ./fifo no_phys_pages page_size filename\n");
        return 1;
    }

    int noPhysPages = atoi(argv[1]);
    int pageSize = atoi(argv[2]);
    const char* filename = argv[3];

    int* frames = calloc(noPhysPages, sizeof(int));

    for (int i = 0; i < noPhysPages; i++)
    {
        frames[i] = -1;
    }

    int pageFaults = 0;
    int currentIndex = 0;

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
                break; 
            }
        }        

        if (found == 1) {
            continue;
        }

        frames[currentIndex] = virtualPage;

        currentIndex = (currentIndex + 1) % noPhysPages;
        pageFaults++;
    }
    
    printf("%d\n", pageFaults);
    fclose(fptr);

    free(frames);

    return 0;
}

