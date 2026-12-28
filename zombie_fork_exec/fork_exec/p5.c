#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int fl = 0;

void sig_handler(int sig_num)
{
    fl = 1;
}

int main(void)
{
    int wstatus;
    pid_t w;

    const char *messages[2] = {"aaaaa", "bbbbbbbbbb"};

    pid_t pipefd[2];
    const int buf_size = 256;
    char buf[buf_size];
    ssize_t n;

    if (pipe(pipefd) == -1)
    {
        perror("pipe\n");
        exit(1);
    }

    if (signal(SIGINT, sig_handler) == SIG_ERR)
    {
        perror("signal\n");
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

            sleep(5);

            if (fl)
            {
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
            }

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

    n = read(pipefd[0], buf, buf_size - 1);

    if (n == -1)
    {
        perror("read\n");
        exit(1);
    }
    else
    {
        for (char *p = buf; p < buf + n; p++)
            printf("%c", *p);
        printf("\n");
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
