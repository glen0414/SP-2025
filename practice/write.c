#include<fcntl.h>
#include<unistd.h>
#include<sys/stat.h>
#include<stdio.h>
#include<string.h>

static int write_all(int fd , const void *buf , size_t n){
	const char *p = (const char*)buf;
	while(n > 0){
		ssize_t k = write(fd , p , n);
		if(k < 0){perror("write");return -1;}
		p += k; n -= (size_t)k;
	}
	return 0;
}

int main(void){
	int fd = open("out.bin" , O_WRONLY | O_CREAT | O_TRUNC , 0644);
	if(fd < 0){perror("open");return 1;}

	const char *msg = "Hello , world!\n";
	if(write_all(fd , msg , strlen(msg)) < 0){close(fd);return 1;}

	char buf[32];
	int x = 42;
	int len = snprintf(buf , sizeof(buf) , "%d\n" , x);
	if(len < 0 || (size_t)len >= sizeof(buf)){fprintf(stderr , "snprintf error\n");close(fd);}
	if(write_all(fd , buf , (size_t)len) < 0){close(fd);return 1;}

	int y = 123456789;
	if(write_all(fd , &y , sizeof(y)) < 0){close(fd);return 1;}
	
	if(close(fd) < 0){perror("close");return 1;}
	return 0;
}





















