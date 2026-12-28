#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void)
{
    int wstatus;
    pid_t w;

    for (int i = 0; i < 2; i++) {
        pid_t pid = fork();

        if (pid == -1) {
            fprintf(stderr, "Can't fork.\n");
            exit(1);
        } else if (pid == 0) {
            printf("%d\n", getpid());
            if (i == 0)
              sleep(30);
            exit(0);

        } else {
            printf("%d\n", getpid());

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

    }

    return 0;
}
