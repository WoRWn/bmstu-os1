#define _DEFAULT_SOURCE

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>

#define ACTIVE_WRITER 0
#define ACTIVE_READERS 1
#define WRITE_QUEUE 2
#define READ_QUEUE 3
#define SEM_COUNT 4

struct sembuf queue_read[] = {
    {READ_QUEUE, 1, 0}
};

struct sembuf start_read[] = {
    {ACTIVE_WRITER, 0, 0}, 
    {WRITE_QUEUE, 0, 0}, 
    {ACTIVE_READERS, 1, 0}, 
    {READ_QUEUE, -1, SEM_UNDO}
};

struct sembuf stop_read[] = {
    {ACTIVE_READERS, -1, 0}
};

struct sembuf queue_write[] = {
    {WRITE_QUEUE, 1, 0}
};

struct sembuf start_write[] = {
    {ACTIVE_READERS, 0, 0}, 
    {ACTIVE_WRITER, 0, 0}, 
    {ACTIVE_WRITER, 1, 0}, 
    {WRITE_QUEUE, -1, SEM_UNDO}
};

struct sembuf stop_write[] = {
    {ACTIVE_WRITER, -1, 0}
};

int sig_flag = 1;

void sig_handler(int signal_number)
{
    printf("%d: receive signal %d\n", getpid(), signal_number);
    sig_flag = 0;
}

void reader(int semfd, const char *value)
{
    while (sig_flag)
    {
        if (semop(semfd, queue_read, 1) == -1)
        {
            perror("semop(queue_read)");
            exit(1);
        }
        if (semop(semfd, start_read, 4) == -1)
        {
            perror("semop(start_read)");
            exit(1);
        }
        printf("%d  read: %c\n", getpid(), *value);
        if (semop(semfd, stop_read, 1) == -1)
        {
            perror("semop(stop_read)");
            exit(1);
        }
    }
    exit(0);
}

void writer(int semfd, char *value)
{
    while (sig_flag)
    {
        if (semop(semfd, queue_write, 1) == -1)
        {
            perror("semop(queue_write)");
            exit(1);
        }
        if (semop(semfd, start_write, 4) == -1)
        {
            perror("semop(start_write)");
            exit(1);
        }
        if (*value == 'z')
            *value = 'a';
        else
            (*value)++;
        printf("%d write: %c\n", getpid(), *value);
        if (semop(semfd, stop_write, 1) == -1)
        {
            perror("semop(stop_write)");
            exit(1);
        }
    }
    exit(0);
}

int main(void)
{
    int semfd;
    int shmid;
    char *value;
    pid_t pid;
    int status;

    if (signal(SIGALRM, sig_handler) == SIG_ERR)
    {
        perror("signal(SIGALRM)");
        exit(1);
    }

    semfd = semget(IPC_PRIVATE, SEM_COUNT, 0600);
    if (semfd == -1)
    {
        perror("semget");
        exit(1);
    }
    if (semctl(semfd, ACTIVE_WRITER, SETVAL, 0) == -1)
    {
        perror("semctl(ACTIVE_WRITER)");
        exit(1);
    }
    if (semctl(semfd, ACTIVE_READERS, SETVAL, 0) == -1)
    {
        perror("semctl(ACTIVE_READERS)");
        exit(1);
    }
    if (semctl(semfd, WRITE_QUEUE, SETVAL, 0) == -1)
    {
        perror("semctl(WRITE_QUEUE)");
        exit(1);
    }
    if (semctl(semfd, READ_QUEUE, SETVAL, 0) == -1)
    {
        perror("semctl(READ_QUEUE)");
        exit(1);
    }

    shmid = shmget(IPC_PRIVATE, sizeof(char), 0600);
    if (shmid == -1)
    {
        perror("shmget");
        exit(1);
    }
    value = shmat(shmid, NULL, 0);
    if (value == (void *)-1)
    {
        perror("shmat");
        exit(1);
    }
    *value = 'z';

    for (int i = 0; i < 8; i++)
    {
        pid = fork();
        if (pid == -1)
        {
            perror("fork");
            exit(1);
        }
        if (pid == 0)
        {
            if (ualarm(50000, 0) == (useconds_t)-1)
            {
                perror("ualarm");
                exit(1);
            }
            if (i % 2 == 1)
                reader(semfd, value);
            else
                writer(semfd, value);
        }
    }

    for (int i = 0; i < 8; i++)
    {
        pid = wait(&status);
        if (pid == -1)
        {
            perror("wait");
            exit(1);
        }
        if (WIFEXITED(status))
            printf("%d: exit status %d\n", pid, WEXITSTATUS(status));
        else if (WIFSIGNALED(status))
            printf("%d: terminated by signal %d\n", pid, WTERMSIG(status));
        else if (WIFSTOPPED(status))
            printf("%d: stopped by signal %d\n", pid, WSTOPSIG(status));
    }

    if (shmdt(value) == -1)
    {
        perror("shmdt");
        exit(1);
    }
    if (semctl(semfd, 0, IPC_RMID) == -1)
    {
        perror("semctl(IPC_RMID)");
        exit(1);
    }
    if (shmctl(shmid, IPC_RMID, NULL) == -1)
    {
        perror("shmctl(IPC_RMID)");
        exit(1);
    }
    exit(0);
}
