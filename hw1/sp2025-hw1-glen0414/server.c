#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include<stdbool.h>

#include "variable.h"
#include "server.h"
#include "command.h"
#include "handle_client.h"

const unsigned char IAC_IP[3] = "\xff\xf4";
int fd_note , fd_index;
struct pollfd pfds[1 + MAX_CLIENTS];
Client clients[MAX_CLIENTS];
int table[1 + MAX_CLIENTS];// pfds[i] -> clients[j]
int nfds;



int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl(F_GETFL)");
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl(F_SETFL)");
        return -1;
    }
    return 0;
}

// Section Request
int handle_read(int fd, request* reqP) {
    /*  Return value:
     *     -1: read failed
     *      0: EOF (client down)
     *      1: read successfully
     */
    int r;
    char buf[BUFFER_SIZE];
    size_t len;

    memset(buf, 0, sizeof(buf));

    // Read in request from client
    r = read(fd, buf, sizeof(buf));
    if (r < 0) return -1;
    if (r == 0) return 0;
    char* p1 = strstr(buf, "\015\012"); // \r\n
    if (p1 == NULL) {
        p1 = strstr(buf, "\012");   // \n
        if (p1 == NULL) {
            if (!strncmp(buf, IAC_IP, 2)) {
                // Client presses ctrl+C, regard as disconnection
                // fprintf(stderr, "Client presses ctrl+C....\n");
                return 0;
            }
        }
    }

    len = min(p1 - buf, BUFFER_SIZE - reqP->length - 1); // with padding
    memmove(reqP->buffer + reqP->length, buf, len);
    reqP->length += len;
    reqP->buffer[reqP->length] = '\0';
    return 1;
}

void reset_request(request * reqP) {
    reqP->length = 0;
    reqP->buffer[0] = '\0';
    reqP->trunc_ready = 0;
}

void add_client(int cfd){
	for(int i = 0 ; i < MAX_CLIENTS ; i++){
		if(clients[i].fd == -1){
			clients[i].fd = cfd;
			reset_request(&clients[i].req);
			
			pfds[nfds].fd = cfd;
			pfds[nfds].events = POLLIN;
			table[nfds] = i;
			nfds++;
			//printf("add new client successfully\n");
			return;
		}
	}
}

void accept_all(int listen_fd){
	while(1){
		struct sockaddr_in cli ; socklen_t alen = sizeof(cli);
		int cfd = accept(listen_fd , (struct sockaddr*)&cli , &alen);
		//printf("cfd %d\n" , cfd);
		if(cfd < 0){
			if(errno == EAGAIN || errno == EWOULDBLOCK)break;// nonblocking
			perror("accept_all : accept");
			break;
		}
		set_nonblocking(cfd);

		add_client(cfd);
	}
}


int main(int argc, char** argv) {


    //open index and note
    fd_note  = open("note.txt", O_RDWR);
    fd_index = open("index",   O_RDWR);
    if (fd_note < 0 || fd_index < 0) {
        perror("open");
        exit(1);
    }
	
    // Parse args.
    if (argc != 2) {
        fprintf(stderr, "usage: %s [port]\n", argv[0]);
        exit(1);
    }

    int listen_fd;
    //struct sockaddr_in server_addr, client_addr;
    //socklen_t addrlen = sizeof(client_addr);
    unsigned short port = (unsigned short) atoi(argv[1]);
    //char buffer[BUFFER_SIZE];

    // Initialize server socket
    listen_fd = init_server(port);
    set_nonblocking(listen_fd);
    if (listen_fd < 0) {
        fprintf(stderr, "Failed to initialize server.\n");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d\n", port);

    // Create one client
    //request req;
    //reset_request(&req);
    
    //Create multiple clients
    pfds[0].fd = listen_fd;
    pfds[0].events = POLLIN;
    nfds = 1;
    for(int i = 0 ; i < MAX_CLIENTS ; i++)
	clients[i].fd = -1;

    // Blocking accept
    /*
    new_fd = accept(listen_fd, (struct sockaddr*)&client_addr, &addrlen);
    if (new_fd == -1) {
        perror("accept");
    }
    */
    //printf("before for loop\n");
    for(;;){
	    int rv = poll(pfds , nfds , -1); // blocking mode (listen_fd)
	    //printf("after poll\n");
	    if(rv < 0){
		    if(errno == EINTR)continue;
		    perror("main : poll");
		    break;
	    }

	    if(pfds[0].revents & POLLIN)
		    accept_all(pfds[0].fd);

	    // find the client that want to talk with server
	    for(int i = 1 ; i < nfds ; i++){
		    if(!(pfds[i].revents & POLLIN))continue;


		    Client *c = &clients[table[i]];
		    int rd = handle_client_read(c);
		    if(rd <= 0){
			    close(pfds[i].fd);
			    c->fd = -1;
			    pfds[i] = pfds[nfds - 1];
			    table[i] = table[nfds - 1];
			    nfds--;
			    i--;
			    continue;
		    }
		    //printf("c.req.buffer = %s , c.req.length = %d\n" , c->req.buffer , c->req.length);
		    
		    char line[MESSAGE_SIZE + 30];
		    int got;
		    while((got = pop_one_line(&c->req , line , MESSAGE_SIZE + 30)) == 1){
			    int r = process_command(line , c->fd);
			    //exit
			    if(r == 0){
				    close(c->fd);
				    c->fd = -1;
				    pfds[i] = pfds[nfds - 1];
				    table[i] = table[nfds - 1];
				    nfds--;
				    i--; //since swap i and nfds-1
				    continue;
			    }
		    }
	    }
    }

    //testing for single
    /*
    Client c;
    c.fd = new_fd ; c.req = req;
    bool shut_down = false;
    while(!shut_down){
    	int rd = handle_client_read(&c);
    	char line[MESSAGE_SIZE + 30];// 6(command) + 2(space) + 2(\r\n) + idx(1) + MESSAGE_SIZE
    	int got;
	if(rd < 0){close(new_fd);  break;}
	if(rd == 0){close(new_fd); break;}

   	while((got = pop_one_line(&c.req , line , MESSAGE_SIZE + 30)) == 1){
	    	int r = process_command(line , c.fd);
		if(r == 0){
			close(new_fd);
			shut_down = true;
			break;
		}
    	}
    }
    */

    /*
    while (1) {
        // Blocking read
        //int ret = handle_read(new_fd, &req);
	char line[MESSAGE_SIZE];
	int ret = pop_one_line(&req , line , MESSAGE_SIZE);
        if (ret > 0) {
            printf("read from client: %s\n", req.buffer);
	    process_command(req.buffer , new_fd);
            reset_request(&req);
        } else {
            // Close connection
            printf("client disconnected\n");
            close(new_fd);
            break;
        }
    }*/

    return 0;
}

// Server
int init_server(unsigned short port) {
    int listen_fd;
    struct sockaddr_in server_addr;

    // Create listening socket
    if ((listen_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        return -1;
    }

    // Allow reuse of address
    int opt = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        close(listen_fd);
        return -1;
    }

    // Bind to port
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listen_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind");
        close(listen_fd);
        return -1;
    }

    // Start listening
    if (listen(listen_fd, BACKLOG) == -1) {
        perror("listen");
        close(listen_fd);
        return -1;
    }

    return listen_fd;
}
