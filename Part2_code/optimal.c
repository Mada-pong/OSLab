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
    int* futureUsedPages = calloc(noPhysPages, sizeof(int));

    for (int i = 0; i < noPhysPages; i++)
    {
        frames[i] = -1;
    }

    int pageFaults = 0;

    FILE *fptr;
    fptr = openfile(filename);

    if (fptr == NULL) {
        return 1;
    }
    
    int *virtualPages = NULL;
    int count = 0;
    char buffer[256];

    while (fgets(buffer, sizeof(buffer), fptr) != NULL)
    {
        virtualPages = realloc(virtualPages, (count + 1) * sizeof(int));

        int virtualPage = (atoi(buffer) / pageSize);
        virtualPages[count] = virtualPage;
        
        count++;
    }

    for (int i = 0; i < count; i++) {
        int found = 0;
        int virtualPage = virtualPages[i];

        for (int j = 0; j < noPhysPages; j++) {
            // If it finds a matching page in the frame, continue.
            if (virtualPage == frames[j]) {
                found = 1;
                break;
            }

            // If it finds an empty cell in the frames, insert virtual page and continue. 
            if (frames[j] == -1) {
                frames[j] = virtualPage;

                pageFaults++;

                found = 1;
                break;
            }
        }

        // If finding empty cell or the page has already been loaded, continue to the next virtual page.
        if (found == 1) {
            continue;
        }
        
        //Reset future used pages to count 
        for (int j = 0; j < noPhysPages; j++) {
            futureUsedPages[j] = count;
        }

        //Finding the future page that matches inside the physical frame
        for (int j = 0; j < noPhysPages; j++) {
            for (int k = i + 1; k < count; k++) {
                int futurePage = virtualPages[k];

                if (frames[j] == futurePage) {
                    futureUsedPages[j] = k;                    
                    break;
                }
            }
        }

        int frameToReplace = 0;

        // Find the page used furthest in into the future.
        for (int j = 0; j < noPhysPages; j++) {
            if (futureUsedPages[frameToReplace] < futureUsedPages[j]) {
                frameToReplace = j;
            }
        }

        frames[frameToReplace] = virtualPages[i];
        pageFaults++;
    }

    printf("%d\n", pageFaults);
    fclose(fptr);

    free(frames);
    free(futureUsedPages);
    free(virtualPages);

    return 0; 
}
