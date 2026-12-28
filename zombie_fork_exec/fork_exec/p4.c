#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int wstatus;
    pid_t w;

    const char *messages[2] = {"aaaaa", "bbbbbbbbbb"};

    int pipefd[2];
    const int buf_size = 256;
    char buf[buf_size];
    ssize_t n;

    if (pipe(pipefd) == -1)
    {
        perror("pipe\n");
        exit(1);
    }

    for (int i = 0; i < 2; i++)
    {
        pid_t cpid = fork();

        if (cpid == -1)
        {
            perror("fork\n");
            exit(1);
        }
        else if (cpid == 0)
        {
            printf("%d\n", getpid());

            if (close(pipefd[0]) == -1)
            {
                perror("close\n");
                exit(1);
            }

            if (write(pipefd[1], messages[i], strlen(messages[i]) + 1) == -1)
            {
                perror("write\n");
                exit(1);
            }

            printf("%d write %s\n", getpid(), messages[i]);

            exit(0);
        }
        else
        {
            printf("%d\n", getpid());
        }
    }

    if (close(pipefd[1]) == -1)
    {
        perror("close\n");
        exit(1);
    }

    for (int i = 0; i < 3; i++)
    {
        n = read(pipefd[0], buf, buf_size - 1);

        if (n == -1)
        {
            perror("read\n");
            exit(1);
        }
        else
        {
            buf[n] = '\0';
            printf("%d read %s\n", getpid(), buf);
        }
    }

    for (int i = 0; i < 2; i++)
    {
        do {
            w = wait(&wstatus);
            if (w == -1) {
                perror("waitpid");
                exit(1);
            }

            if (WIFEXITED(wstatus)) {
                printf("exited, status=%d\n", WEXITSTATUS(wstatus));
            } else if (WIFSIGNALED(wstatus)) {
                printf("killed by signal %d\n", WTERMSIG(wstatus));
            } else if (WIFSTOPPED(wstatus)) {
                printf("stopped by signal %d\n", WSTOPSIG(wstatus));
            } else if (WIFCONTINUED(wstatus)) {
                printf("continued\n");
            }
        } while (!WIFEXITED(wstatus) && !WIFSIGNALED(wstatus));
    }

    exit(0);
}
