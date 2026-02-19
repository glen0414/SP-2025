#include<poll.h>
#include "server.h"
#define MAX_CLIENTS 101

typedef struct {
	int fd;
	request req;
}Client;

extern struct pollfd pfds[1 + MAX_CLIENTS];
extern Client clients[MAX_CLIENTS];
extern int table[1 + MAX_CLIENTS];// pfds[i] -> clients[j]
extern int nfds;
