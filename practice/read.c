#include<fcntl.h>
#include<sys/stat.h>
#include<unistd.h>
#include<stdio.h>
#include<sys/types.h>
#include<errno.h>

static int read_all(int fd , void *buf , size_t n){
	char *p = (char *)buf;
	size_t count = n;
	while(count > 0){
		ssize_t k = read(fd , p , count);
		if(k < 0){
			if(errno == EINTR)continue;
			perror("read");
			return -1;
		}
		if(k == 0)break;
		p += k;
		count -= k;
	}
	return (int)count;
}

int main(void){
	FILE *fp = fopen("out.bin" , "r");
	char line[1024];
	fgets(line , sizeof(line) , fp);
	printf("%s\n" , line);
	fgets(line , sizeof(line) , fp);
	printf("%s\n" , line);
	int l;
	fgets(&l , sizeof(l) , fp);
	printf("%d\n" , l);
	return 0;
}





























