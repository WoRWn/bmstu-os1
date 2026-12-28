#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>

int main(void)
{
    pid_t childPIDS[2];

    for (int i = 0; i < 2; i++) {
        childPIDS[i] = fork();

        if (childPIDS[i] == -1) {
            fprintf(stderr, "Can't fork.\n");
            exit(1);
        } else if (childPIDS[i] == 0) {
            printf("Child: PID = %d, PPID = %d, group = %d\n",
                   getpid(), getppid(), getpgrp());
            fflush(stdout);

            sleep(2);

            printf("Child: PID = %d, PPID = %d, group = %d\n",
                   getpid(), getppid(), getpgrp());

            exit(0);
        }
    }

    printf("Parent: PID = %d, group = %d, children = %d, %d\n",
           getpid(), getpgrp(), childPIDS[0], childPIDS[1]);
    fflush(stdout);
    sleep(1);

    return 0;
}
