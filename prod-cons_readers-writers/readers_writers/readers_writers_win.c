#include <windows.h>
#include <stdio.h>
#include <signal.h>

HANDLE can_read;
HANDLE can_write;
HANDLE mutex;

LONG waiting_writers = 0;
LONG waiting_readers = 0;
LONG active_readers = 0;
BOOL writing = false;

HANDLE readers_threads[5];
HANDLE writers_threads[3];

CHAR ch = 0;
BOOL flag = 1;

void start_read() {
	InterlockedIncrement(&waiting_readers);
	if (writing || (WaitForSingleObject(can_write, 0) == WAIT_OBJECT_0))
		WaitForSingleObject(can_read, INFINITE);
	WaitForSingleObject(mutex, INFINITE);
	InterlockedDecrement(&waiting_readers);
	InterlockedIncrement(&active_readers);
	SetEvent(can_read);
	ReleaseMutex(mutex);
}

void stop_read() {
	InterlockedDecrement(&active_readers);
	if (!active_readers)
		SetEvent(can_write);
}

DWORD WINAPI reader(CONST LPVOID param) {
	(void)param;
	while(flag) {
		start_read();
		printf("%ld read %c\n", GetCurrentThreadId(), 'a' + (ch - 1) % 26);
		stop_read();
	}
}

void start_write() {
	InterlockedIncrement(&waiting_writers);
	if (active_readers > 0 || writing)
		WaitForSingleObject(can_write, INFINITE);
	InterlockedDecrement(&waiting_writers);
	writing = true;
}

void stop_write() {
	writing = false;
	ResetEvent(can_write);
	if (waiting_readers)
		SetEvent(can_read);
	else
		SetEvent(can_write);
}

DWORD WINAPI writer(CONST LPVOID param) {
	(void)param;
	while(flag) {
		start_write();
        char c = 'a' + (ch % 26);
        ++ch;
		printf("%ld write %c\n", GetCurrentThreadId(), c);
		stop_write();
	}
}

BOOL WINAPI CtrlHandler(DWORD fdwCtrlType)
{
	switch (fdwCtrlType)
	{
	case CTRL_C_EVENT:
		flag = 0;
		return TRUE;
	default:
		return FALSE;
	}
}

int main(void) {
	SetConsoleCtrlHandler(event_handler, TRUE);
	mutex = CreateMutex(NULL, FALSE, NULL);
	can_read = CreateEvent(NULL, FALSE, FALSE, NULL);
	can_write = CreateEvent(NULL, TRUE, TRUE, NULL);
	DWORD id = 0;
	for (int i = 0; i < 3; ++i) {
		writers_id[i] = i;
		writers_threads[i] = CreateThread(NULL, 0, &writer, writers_id + i, 0, &id);
	}
    for (int i = 0; i < 5; ++i) {
		readers_id[i] = i;
		readers_threads[i] = CreateThread(NULL, 0, &reader, readers_id + i, 0, &id);
	}
	WaitForMultipleObjects(3, writers_threads, TRUE, INFINITE);
    WaitForMultipleObjects(5, readers_threads, TRUE, INFINITE);
	CloseHandle(can_read);
	CloseHandle(can_write);
	CloseHandle(mutex);

	exit(SUCCESS);
}