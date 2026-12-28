#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <syslog.h>
#include <time.h>
#include <unistd.h>

#ifndef CONFFILE
#define CONFFILE "/etc/daemon.conf"
#endif

#define LOCKMODE (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH)

static sigset_t mask;

static int lockfile(int fd)
{
    struct flock fl;

    fl.l_type = F_WRLCK;
    fl.l_start = 0;
    fl.l_whence = SEEK_SET;
    fl.l_len = 0;
    return fcntl(fd, F_SETLK, &fl);
}

static int already_running(void)
{
    int fd;
    char buf[32];

    fd = open(LOCKFILE, O_RDWR | O_CREAT | O_EXCL, LOCKMODE);
    if (fd == -1)
    {
        syslog(LOG_ERR, "open");
        exit(1);
    }

    if (lockfile(fd) == -1)
    {
        if (errno == EACCES || errno == EAGAIN)
        {
            close(fd);
            return 1;
        }
        syslog(LOG_ERR, "lockfile");
        exit(1);
    }

    if (ftruncate(fd, 0) == -1)
    {
        syslog(LOG_ERR, "ftruncate");
        exit(1);
    }

    sprintf(buf, "%ld", (long)getpid());
    if (write(fd, buf, strlen(buf) + 1) == -1)
    {
        syslog(LOG_ERR, "write");
        exit(1);
    }

    return 0;
}

static void reread(void)
{
    int fd = open(CONFFILE, O_RDONLY);
    if (fd == -1)
    {
        return;
    }

    char buf[256];
    ssize_t n = read(fd, buf, sizeof(buf));
    if (n == -1)
    {
        syslog(LOG_ERR, "read");
    }
    else
    {
        syslog(LOG_INFO, "Config (%s): %.*s", CONFFILE, (int)n, buf);
    }
    close(fd);
}

static void daemonize(const char *cmd)
{
    int fd0, fd1, fd2;
    pid_t pid;
    struct rlimit rl;
    struct sigaction sa;

    if (umask(0) == -1)
    {
        fprintf(stderr, "umask");
        exit(1);
    }

    if (getrlimit(RLIMIT_NOFILE, &rl) == -1)
    {
        fprintf(stderr, "getrlimit");
        exit(1);
    }

    if ((pid = fork()) == -1)
    {
        fprintf(stderr, "fork");
        exit(1);
    }
    else if (pid != 0)
    {
        exit(0);
    }

    if (setsid() == -1)
    {
        fprintf(stderr, "setsid");
        exit(1);
    }
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGHUP, &sa, NULL) == -1)
    {
        fprintf(stderr, "sigaction");
        exit(1);
    }
    if (chdir("/") == -1)
    {
        fprintf(stderr, "chdir");
        exit(1);
    }

    if (rl.rlim_max == RLIM_INFINITY)
    {
        rl.rlim_max = 1024;
    }
    for (rlim_t i = 0; i < rl.rlim_max; i++)
    {
        close((int)i);
    }

    fd0 = open("/dev/null", O_RDWR);
    fd1 = dup(0);
    fd2 = dup(0);

    openlog(cmd, LOG_CONS, LOG_DAEMON);
    if (fd0 != 0 || fd1 != 1 || fd2 != 2)
    {
        syslog(LOG_ERR, "fd");
        exit(1);
    }
}

static void *thr_fn(void *arg)
{
    int err, signo;

    (void)arg;

    for (;;)
    {
        err = sigwait(&mask, &signo);
        if (err != 0)
        {
            syslog(LOG_ERR, "sigwait");
            exit(1);
        }

        switch (signo)
        {
        case SIGHUP:
            syslog(LOG_INFO, "чтение конфигурационного файла");
            reread();
            break;

        case SIGTERM:
            syslog(LOG_INFO, "получен сигнал SIGTERM");
            pthread_exit(NULL);

        default:
            syslog(LOG_INFO, "получен сигнал %d", signo);
            break;
        }
    }
}

int main(int argc, char *argv[])
{
    int err;
    pthread_t tid;
    char *cmd;
    struct sigaction sa;

    (void)argc;

    if ((cmd = strrchr(argv[0], '/')) == NULL)
    {
        cmd = argv[0];
    }
    else
    {
        cmd++;
    }

    const char *loginbefore = getlogin();
    const uid_t uidbefore = getuid();
    int fdb = open(LOGINFILE, O_WRONLY | O_CREAT | O_TRUNC, LOCKMODE);
    if (fdb == -1)
    {
        syslog(LOG_ERR, "open");
        return 1;
    }
    char reportbefore[512];
    if (write(fdb, reportbefore, strlen(reportbefore)) == -1)
    {
        syslog(LOG_ERR, "write");
        return 1;
    }
    close(fdb);

    daemonize(cmd);

    if (already_running())
    {
        syslog(LOG_ERR, "already running");
        return 1;
    }

    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGHUP, &sa, NULL) == -1)
    {
        syslog(LOG_ERR, "sigaction");
        exit(1);
    }

    sigfillset(&mask);

    if ((err = pthread_sigmask(SIG_BLOCK, &mask, NULL)) != 0)
    {
        syslog(LOG_ERR, "sigmask");
        exit(1);
    }

    syslog(LOG_INFO, "%s",
           loginbefore ? loginbefore : "<нет имени>");
    const char *loginafter = getlogin();
    syslog(LOG_INFO, "%s",
           loginafter ? loginafter : "<нет имени>");
    int fda = open(LOGINFILE, O_WRONLY | O_CREAT | O_TRUNC, LOCKMODE);
    if (fda == -1)
    {
        syslog(LOG_ERR, "open");
        return 1;
    }
    char reportafter[512];
    if (write(fda, reportafter, strlen(reportafter)) == -1)
    {
        syslog(LOG_ERR, "write");
        return 1;
    }
    close(fda);

    err = pthread_create(&tid, NULL, thr_fn, NULL);
    if (err != 0)
    {
        syslog(LOG_ERR, "create");
        exit(1);
    }

    for (;;)
    {
        time_t cur_time = time(NULL);
        struct tm tm_now;
        char time_buf[64];

        localtime_r(&cur_time, &tm_now);
        strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_now);
        syslog(LOG_INFO, "Текущее время: %s UID=%lu", time_buf, (unsigned long)getuid());
        sleep(3); 
    }
}
