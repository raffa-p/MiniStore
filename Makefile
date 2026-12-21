CC = gcc
CFLAGS = -Wall -Wextra

COMMON_OBJS = protocol.o net_utils.o
COMMON_HDRS = protocol.h net_utils.h

.PHONY: all clean

all: coordinator storage client

coordinator: coordinator.o $(COMMON_OBJS)
	$(CC) coordinator.o $(COMMON_OBJS) -o coordinator

storage: storage.o $(COMMON_OBJS)
	$(CC) storage.o $(COMMON_OBJS) -o storage

client: client.o $(COMMON_OBJS)
	$(CC) client.o $(COMMON_OBJS) -o client

%.o: %.c $(COMMON_HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o coordinator storage client