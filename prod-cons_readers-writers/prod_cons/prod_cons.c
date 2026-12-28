#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <signal.h>
#include <wait.h>

#include <sys/time.h>

#define BUF_SIZE 26
#define SHM_SIZE (2 * sizeof(char *) + BUF_SIZE * sizeof(char))

#define BIN_SEM 0
#define BUFFER_EMPTY 1
#define BUFFER_FULL 2

#define ALPHA_COUNT 26

#define N_PROD 4
#define N_CONS 3

int fl = 1;

struct sembuf prod_p[2] = {{BUFFER_EMPTY, -1, 0}, {BIN_SEM, -1, 0}};

struct sembuf prod_v[2] = {{BIN_SEM, 1, 0}, {BUFFER_FULL, 1, 0}};

struct sembuf cons_p[2] = {{BUFFER_FULL, -1, 0}, {BIN_SEM, -1, 0}};

struct sembuf cons_v[2] = {{BIN_SEM, 1, 0}, {BUFFER_EMPTY, 1, 0}};

void producer(char *arr, char **prod, int semfd)
{
    while (fl)
    {
        if (semop(semfd, prod_p, 2) == -1) { perror("semop"); exit(1); }

        char ch = 'a' + (*prod - arr) % ALPHA_COUNT;
        **prod = ch;
        *prod = arr + ((*prod - arr) + 1) % BUF_SIZE;

        printf("%d put: %c\n", getpid(), ch);

        if (semop(semfd, prod_v, 2) == -1) { perror("semop"); exit(1); }
    }
    exit(0);
}

void consumer(char *arr, char **cons, int semfd)
{
    while (fl)
    {
        if (semop(semfd, cons_p, 2) == -1) { perror("semop"); exit(1); }

        char ch = **cons;
        *cons = arr + ((*cons - arr) + 1) % BUF_SIZE;

        printf("%d get: %c\n", getpid(), ch);

        if (semop(semfd, cons_v, 2) == -1) { perror("semop"); exit(1); }
    }
    exit(0);
}

void sig_handler(int sig)
{
    printf("%d: signal %d\n", getpid(), sig);
    fl = 0;
}

int setup_timer_us(int usec)
{
    struct itimerval t = {.it_interval = {0, 0}, .it_value = {0, usec}};
    return setitimer(ITIMER_REAL, &t, NULL);
}

int main(void)
{
    if (signal(SIGALRM, sig_handler) == (void *)-1)
    {
        perror("signal");
        exit(1);
    }

    int perms = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH;
    int shmfd;

    if ((shmfd = shmget(IPC_PRIVATE, SHM_SIZE, IPC_CREAT | perms)) == -1)
    {
        perror("shmget");
        exit(1);
    }

    void *addr;

    if ((addr = shmat(shmfd, NULL, 0)) == (void *)-1)
    {
        perror("shmat");
        exit(1);
    }

    int semfd;
    if ((semfd = semget(IPC_PRIVATE, 3, IPC_CREAT | perms)) == -1)
    {
        perror("semget");
        exit(1);
    }

    if (semctl(semfd, BIN_SEM, SETVAL, 1) == -1)
    {
        perror("semctl");
        exit(1);
    }

    if (semctl(semfd, BUFFER_EMPTY, SETVAL, BUF_SIZE) == -1)
    {
        perror("semctl");
        exit(1);
    }

    if (semctl(semfd, BUFFER_FULL, SETVAL, 0) == -1)
    {
        perror("semctl");
        exit(1);
    }

    int child_pids[N_CONS + N_PROD];

    char **prod = (char **)addr;
    char **cons = prod + 1;
    char *arr = (char *)(cons + 1);
    *cons = *prod = arr;

    for (size_t i = 0; i < 7; ++i)
    {
        if ((child_pids[i] = fork()) == -1)
        {
            perror("fork");
            exit(1);
        }
        else if (child_pids[i] == 0)
        {
            if (setup_timer_us(7000) == -1)
            {
                perror("setitime");
                exit(1);
            }
            if (i % 3 == 0)
                consumer(arr, cons, semfd);
            else
                producer(arr, prod, semfd);
            exit(0);
        }
    }

    int wstatus;
    pid_t wpid;

    for (size_t i = 0; i < N_PROD + N_CONS; ++i)
    {
        wpid = wait(&wstatus);
        if (WIFEXITED(wstatus))
        {
            printf("%d exited, status=%d\n", child_pids[i], WEXITSTATUS(wstatus));
        }
        else if (WIFSIGNALED(wstatus))
        {
            printf("%d killed by signal %d\n", child_pids[i], WTERMSIG(wstatus));
        }
        else if (WIFSTOPPED(wstatus))
        {
            printf("%d stopped by signal %d\n", child_pids[i], WSTOPSIG(wstatus));
        }
    }

    if (shmdt((void *)addr) == -1)
    {
        perror("shmdt");
        exit(1);
    }

    if (shmctl(shmfd, IPC_RMID, NULL) == -1)
    {
        perror("shmctl");
        exit(1);
    }

    if (semctl(semfd, IPC_RMID, 0) == -1)
    {
        perror("semctl");
        exit(1);
    }

    return 0;
}