CC = gcc
CFLAGS += -g -Wall -Wextra -pthread
LDLIBS += -lpthread

TARGET = daemon

all: $(TARGET)

$(TARGET): daemon.c
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

clean:
	$(RM) $(TARGET)

.PHONY: all clean
