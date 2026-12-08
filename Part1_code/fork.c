#include <stdio.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    pid_t pid_a;
    pid_t pid_c;

    unsigned i;
    unsigned niterations = 100;
    pid_a = fork();
    if (pid_a == 0) {
        for (i = 0; i < niterations; ++i)
        {
            printf("A = %d, ", i);
        }

        printf("In child => Own pid : %d\n", getpid());
        printf("In child => Parent's pid : %d\n", getppid());
     } else {
        pid_c = fork();

        if (pid_c == 0)
        {
            for (i = 0; i < niterations; ++i)
            {
                printf("C = %d, ", i);
            }

            printf("In child => Own pid : %d\n", getpid());
            printf("In child => Parent's pid : %d\n", pid_c);
        }
        else
        {
            for (i = 0; i < niterations; ++i)
            {
                printf("B = %d, ", i);
            }
            
            printf("In child => Own pid : %d\n", getpid());
            printf("In child => Parent's pid : %d\n", pid_a);
        }
    }
    printf("\n");
}
