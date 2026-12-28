#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void)
{
    int wstatus;
    pid_t childPIDS[2];

    const char *paths[] = {
        "./prog1",
        "./prog2"
    };

    for (int i = 0; i < 2; i++) {
        childPIDS[i] = fork();

        if (childPIDS[i] == -1) {
            fprintf(stderr, "Can't fork.\n");
            exit(1);

        } else if (childPIDS[i] == 0) {
            printf("%d\n", getpid());

            if (execl(paths[i], paths[i],NULL) == -1) {
                fprintf(stderr, "Can't exec.\n");
                exit(1);
            }

        } else
            printf("%d\n", getpid());
    }

    for (int i = 0; i < 2; i++) {
        if (wait(&wstatus) == -1) {
            perror("Can`t wait");
            exit(1);
        }

        if (WIFEXITED(wstatus)) {
            printf("exited, status=%d\n",
                   WEXITSTATUS(wstatus));
        } else if (WIFSIGNALED(wstatus)) {
            printf("killed by signal %d\n",
                   WTERMSIG(wstatus));
        } else if (WIFSTOPPED(wstatus)) {
            printf("stopped by signal %d\n",
                   WSTOPSIG(wstatus));
        }
    }

    return 0;
}
