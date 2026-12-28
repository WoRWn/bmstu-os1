/*
 * Multithreaded RPC server dispatch (detached pthreads)
 */

#include "calculator.h"
#include <stdio.h>
#include <stdlib.h>
#include <rpc/pmap_clnt.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#ifndef SIG_PF
#define SIG_PF void(*)(int)
#endif

void sig_handler(int sig_num)
{
	flag = 0;
	printf("catch sig. pid: %d\n", getpid());
}

typedef struct
{
	struct CALCULATOR calculator_proc_1_arg;
} argument_t;

typedef struct thread_data_t
{
	struct svc_req rqstp;
	SVCXPRT *transp;
	argument_t argument;
} thread_data_t;

static void *calculator_prog_worker(void *data_ptr)
{
	struct {
		double calculator_proc_1_res;
	} result;
	bool_t retval;

	bool_t (*local)(char *, void *, struct svc_req *) =
		(bool_t (*) (char *, void *, struct svc_req *))calculator_proc_1_svc;

	thread_data_t *thread_data_ptr = (thread_data_t *)data_ptr;
	SVCXPRT *transp = thread_data_ptr->transp;

	retval = (bool_t) (*local)((char *)&thread_data_ptr->argument,
	                           (void *)&result,
	                           &thread_data_ptr->rqstp);
  
	xdr_free((xdrproc_t) xdr_CALCULATOR, (char *)&thread_data_ptr->argument);

	if (retval > 0 && !svc_sendreply(transp, (xdrproc_t) xdr_double, (char *)&result)) {
		svcerr_systemerr(transp);
	}

	if (!calculator_prog_1_freeresult(transp, (xdrproc_t) xdr_double, (caddr_t) &result)) {
		fprintf(stderr, "%s\n", "unable to free results");
	}

	return NULL;
}

static void calculator_prog_1(struct svc_req *rqstp, register SVCXPRT *transp)
{
	xdrproc_t _xdr_argument;

	switch (rqstp->rq_proc) {
	case NULLPROC:
		(void) svc_sendreply(transp, (xdrproc_t) xdr_void, (char *)NULL);
		return;

	case CALCULATOR_PROC:
		_xdr_argument = (xdrproc_t) xdr_CALCULATOR;
		break;

	default:
		svcerr_noproc(transp);
		return;
	}

	thread_data_t thread_data;
	thread_data_t *thread_data_ptr = &thread_data;

	thread_data_ptr->rqstp = *rqstp;
	thread_data_ptr->transp = transp;

	if (!svc_getargs(transp, (xdrproc_t) _xdr_argument, (caddr_t) &thread_data_ptr->argument)) {
		svcerr_decode(transp);
		
		return;
	}

	pthread_t thread;
	pthread_attr_t attr = {0};

	if (pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED) != 0) {
		perror("pthread_attr_setdetachstate");
		pthread_attr_destroy(&attr);
		xdr_free(_xdr_argument, (char *)&thread_data_ptr->argument);
		
		return;
	}

	if (pthread_create(&thread, &attr, calculator_prog_worker, (void *)thread_data_ptr) != 0) {
		perror("pthread_create");
		xdr_free(_xdr_argument, (char *)&thread_data_ptr->argument);
		return;
	}
	pthread_detach(thread);
}

int main(int argc, char **argv)
{
	struct sigaction sa = {
		.sa_handler = sig_handler,
		.sa_flags = 0
	};

	register SVCXPRT *transp;

	pmap_unset(CALCULATOR_PROG, CALCULATOR_VER);

	transp = svcudp_create(RPC_ANYSOCK);
	if (transp == NULL) {
		fprintf(stderr, "%s\n", "cannot create udp service.");
		exit(1);
	}
	if (!svc_register(transp, CALCULATOR_PROG, CALCULATOR_VER, calculator_prog_1, IPPROTO_UDP)) {
		fprintf(stderr, "%s\n", "unable to register (CALCULATOR_PROG, CALCULATOR_VER, udp).");
		exit(1);
	}

	transp = svctcp_create(RPC_ANYSOCK, 0, 0);
	if (transp == NULL) {
		fprintf(stderr, "%s\n", "cannot create tcp service.");
		exit(1);
	}
	if (!svc_register(transp, CALCULATOR_PROG, CALCULATOR_VER, calculator_prog_1, IPPROTO_TCP)) {
		fprintf(stderr, "%s\n", "unable to register (CALCULATOR_PROG, CALCULATOR_VER, tcp).");
		exit(1);
	}

	if (sigaction(SIGINT, &sig_handler, NULL))
	{
		perror("sigaction");
		exit(1);
	}

	svc_run();
	fprintf(stderr, "%s\n", "svc_run returned");
	exit(1);
	/* NOTREACHED */
}
