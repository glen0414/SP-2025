#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<errno.h>
#include <sys/socket.h>
#include "server.h"
#include "handle_client.h"


// consume the redundant command
int drain_until_lf(int fd){
	for(;;){
		char peek[4096];
		ssize_t n = recv(fd , peek , sizeof(peek) , MSG_PEEK);
		if(n < 0){
			if(errno == EINTR)continue;
			else if(errno == EAGAIN || errno == EWOULDBLOCK)return 0;
			else{perror("drain_until_lf : recv"); return -1;}
		}
		if(n == 0)return -2;//client shut down

		char *lf = memchr(peek , '\n' , (size_t)n);
		if(!lf){
			ssize_t m = recv(fd , peek , (size_t)n , 0);//discard this line
			if(m < 0){
				if(errno == EINTR)continue;
				else if(errno == EAGAIN || errno == EWOULDBLOCK)return 0;
				else{perror("drain_until_lf : discard"); return -1;}
			}
			continue;
		}
		size_t take = (size_t)((lf - peek) + 1);
		ssize_t m = recv(fd , peek , take , 0);
		if(m < 0){
			if(errno == EINTR)continue;
			else if(errno == EAGAIN || errno == EWOULDBLOCK)return 0;
			else{perror("drain_until_lf : recv lf");return -1;}
		}
		return 1;
	}
}


int handle_client_read(Client *c){
	
	request *req = &c->req;
	if(req->trunc_ready == 1)return 1;


	char peek[2048];
	ssize_t r = recv(c->fd , peek , sizeof(peek) , MSG_PEEK);
	//fprintf(stderr, "read %zd bytes (req.len=%zu)\n", r, c->req.length);

	if(r < 0){
		if(errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK )return 1;
		perror("handle_client_read : recv client.fd");
		return -1;
	}
	if(r == 0 || !strncmp(peek, IAC_IP, 2))return 0;// the client is closed
	
	
	size_t free = (sizeof(req->buffer) - 1) - req->length;
	char *lf = memchr(peek , '\n' , (size_t)r);

	if(!lf){
		size_t take = ((size_t)r <= free)?(size_t)r:free;
		if(take){
			ssize_t m = recv(c->fd , req->buffer + req->length , take , 0);
			if(m < 0)return (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)?1:-1;
			req->length += (size_t)m;
			req->buffer[req->length] = '\0';
		}
		if((size_t)r > free){
			int get_tail = drain_until_lf(c->fd);
			if(get_tail < 0)return -1;
			if(get_tail > 0)req->trunc_ready = 1;
		}
		return 1;
	}

	size_t upto = (size_t)((lf - peek) + 1); // +1 for '\n'
	if(upto <= free){
		ssize_t m = recv(c->fd , req->buffer + req->length , upto , 0);
		if(m< 0)return (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)?1:-1;
		req->length += upto;
		req->buffer[req->length] = '\0';
		return 1;
	}
	else{
		if(free){
			ssize_t m = recv(c->fd , req->buffer + req->length , free , 0);
			if(m < 0)return (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)?1:-1;
			req->length += m;
			req->buffer[req->length] = '\0';
		}
		int get_tail = drain_until_lf(c->fd);
		if(get_tail < 0)return -1;
		if(get_tail > 0)req->trunc_ready = 1;
		return 1;
	}
}



int pop_one_line(request *req , char *line_out , size_t cap){
	char *crlf = strstr(req->buffer , "\r\n");
	char *lf = strstr(req->buffer , "\n");
	char *end = NULL; //the end of this request
	
	//find end
	if(crlf)end = crlf;
	else if(lf) end = lf;
	

	//retrieve this line
	if(end){
		size_t linelen = (size_t)(end - req->buffer);
		if(linelen >= cap)linelen = cap - 1;// '\0'
	
		memcpy(line_out , req->buffer , linelen);
		line_out[linelen] = '\0';


		//drop this line which have been processed
		size_t drop = (crlf)?linelen+2:linelen+1;//add the \r\n or \n
		size_t remain = req->length - drop;
		memmove(req->buffer , req->buffer + drop , remain);
		req->length = remain;
		req->buffer[req->length] = '\0';
		return 1;
	}
	if(req->trunc_ready){
		size_t linelen = req->length;
		if(linelen >= cap)linelen = cap - 1;// MESSAGE_SIZE + idx + command
		
		memcpy(line_out , req->buffer , linelen);
		line_out[linelen] = '\0';

		req->length = 0;
		req->buffer[req->length] = '\0';
		req->trunc_ready = 0;
		return 1;
	}
	return 0;
}
