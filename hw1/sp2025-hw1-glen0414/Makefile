CC = gcc
CFLAGS = -Wall -O2

all: server

server: server.c
	$(CC) -Wall -Wextra -g server.c command.c handle_client.c -o server

clean:
	rm -f server
