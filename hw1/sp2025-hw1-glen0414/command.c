#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<stdbool.h>
#include<fcntl.h>
#include "server.h"
#include "variable.h"
#include"command.h"

size_t paragraphs(void){
	off_t size = lseek(fd_index, 0, SEEK_END);
	if(size < 0)
		perror("paragraphs lseek:");
	return (size_t)size;
}

off_t paragraph_offset(size_t idx){
	off_t len = 0;
	unsigned char c;
	for(off_t i = 0 ; i < idx ; i++){
		int test = pread(fd_index , &c , 1 , i);
		if(test < 0){
			perror("paragraph_offset : pread index");
			return -1;
		}
		len += (off_t)c;
	}
	return len;
}

int read_paragraph(size_t idx , char** out){
	//the operation C
	//read_lock -> index , read_lock -> note.txt
	//lock index from 0 to idx ### to prevent doing B on k < idx
	//lock note.txt from cur to cur + len


        //lock index
        struct flock ilk = {0};
        ilk.l_type = F_RDLCK;
        ilk.l_whence = SEEK_SET;
        ilk.l_start = 0;
        ilk.l_len = (off_t)idx + 1;
        fcntl(fd_index , F_SETLKW , &ilk);


	//find the start of idx-th paragraph
	off_t cur = paragraph_offset(idx);
	if(cur < 0){
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		return -1;
	}

	
	//process the length of idx-th graph
	unsigned char c;
	int test = pread(fd_index , &c , 1 , idx);
	if(test < 0){
        	ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("read_paragraph : pread index");
		return -1;
	}
	int len = (int)c;

	//lock note.txt
	struct flock nlk = {0};
	nlk.l_type = F_RDLCK;
	nlk.l_whence = SEEK_SET;
	nlk.l_start = cur;
	nlk.l_len = len;
	fcntl(fd_note , F_SETLKW , &nlk);

	//read
	*out = (char*)malloc(sizeof(char) * (len + 5));
	test = pread(fd_note , *out , len , cur);
	if(test < 0){
                nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("read_paragraph : pread note");
		return -1;
	}
	(*out)[len] = '\0';


	//unlock
	nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
	ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);

	return test;
}
	

int update_same_size(size_t idx , const char *in , size_t len){
	//the operation A
	//write_lock -> index , write_lock -> note.txt
	//lock index from idx to idx + 1
	//lock note.txt from cur to cur + len

	//lock index
        struct flock ilk = {0};
        ilk.l_type = F_WRLCK;
        ilk.l_whence = SEEK_SET;
        ilk.l_start = (off_t)idx;
        ilk.l_len = 1;
        fcntl(fd_index , F_SETLKW , &ilk);

		
	// the start of idx-th paragraph
	off_t cur = paragraph_offset(idx);
	if(cur < 0){
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		return -1;
	}

	//lock note
	struct flock nlk = {0};
	nlk.l_type = F_WRLCK;
	nlk.l_whence = SEEK_SET;
	nlk.l_start = cur;
	nlk.l_len = (off_t)len;
	fcntl(fd_note , F_SETLKW , &nlk);

	//update
	int test = pwrite(fd_note , in , len , cur);
	if(test < 0){
                nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("update_same_size : pwrite note");
		return -1;
	}

	//unlock
	nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
	ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);


	return test;
}

int update_resize(size_t idx , const char *in , size_t new_len){
	//operation B
	//write_lock -> index , write_lock -> note.txt
	//lock index from 0 to EOF ### to let the conflict with A
	//lock note.txt from cur to EOF

        //lock index
        struct flock ilk = {0};
        ilk.l_type = F_WRLCK;
        ilk.l_whence = SEEK_SET;
        ilk.l_start = 0;
        ilk.l_len = 0;// inf
        fcntl(fd_index , F_SETLKW , &ilk);

	// the start of idx-th paragraph
	off_t cur = paragraph_offset(idx);
	if(cur < 0){
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		return -1;
	}

	//lock note.txt
	struct flock nlk = {0};
	nlk.l_type = F_WRLCK;
	nlk.l_whence = SEEK_SET;
	nlk.l_start = cur;
	nlk.l_len = 0;
	fcntl(fd_note , F_SETLKW , &nlk);


	//the length of idx-th paragraph
	unsigned char c;
	int test = pread(fd_index , &c , 1 , idx);
	if(test < 0){
                nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("update_resize : pread index");
		return -1;
	}
	int len = (int)c;

	//read the tail
	off_t file_end = lseek(fd_note , 0 , SEEK_END);
	off_t tail_off = cur + len;
	size_t tail_sz = (tail_off >= file_end)?0:(size_t)(file_end - tail_off);
	char *tail = (char*)malloc(tail_sz);
	if(tail_sz && tail){
		int n = pread(fd_note , tail , tail_sz , tail_off);
		if(n < 0){
                	nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                	ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
			perror("update_resize : pread note");
			return -1;
		}
	}

	//write the note
	if(pwrite(fd_note , in , new_len , cur) < 0){
		nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("update_resize : write note with new content");
		return -1;
	}
	if(tail_sz && pwrite(fd_note , tail , tail_sz , cur + new_len) < 0){
                nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("update_resize : write note with tail");
		return -1;
	}
	
	//update the size of note file
	off_t new_end = cur + new_len + tail_sz;
	if(ftruncate(fd_note , new_end) < 0){
                nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("update_resize : upeate the size of note");
		return -1;
	}


	//write the index
	unsigned char nl = (unsigned char)new_len;
	if(pwrite(fd_index , &nl , 1 , idx) < 0){
                nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
                ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
		perror("update_resize : write index with new_len");
		return -1;
	}

	//unlock
	nlk.l_type = F_UNLCK; fcntl(fd_note , F_SETLK , &nlk);
	ilk.l_type = F_UNLCK; fcntl(fd_index , F_SETLK , &ilk);
	
	return 1;
}

int send_line(int fd, const char* s) {
    size_t n = strlen(s);
    if (n && s[n-1] == '\n') n--;
    if (write(fd, s, n) != (ssize_t)n) return -1;
    //if (write(fd, "\n", 1) != 1) return -1;
    return 0;
}


int process_command(char *s , int fd){
	/*
	 * return 1 successful
	 * return 0 exit
	 * retunr -1 fail
	 * 
	 */
	char copy[MESSAGE_SIZE + 30];
	strcpy(copy , s);
	char *cmd = strtok(s , " ");
	char *arg1 = strtok(NULL , " ");
	char *arg2 = strtok(NULL , "");
	char warnning[20] = "Invalid command";
	
	if(cmd == NULL || strlen(cmd) == 0){
		send_line(fd , warnning);
		return -1;
	}

	if(strcmp(cmd , "exit") == 0){
		if(arg1 != NULL || arg2 != NULL || strlen(cmd) != strlen(copy)){
			send_line(fd , warnning);
			return -1;
		}
		//printf("copy.len = %ld , cmd.len = %ld\n" , strlen(copy) , strlen(cmd));
		return 0;//let main to remove the client
	}
	else{
		if(arg1 == NULL){
			send_line(fd , warnning);
			return -1;
		}
		char *endptr;
		long idx = strtol(arg1 , &endptr , 10);
		if(*endptr != '\0' || idx < 0 || (size_t)idx >= paragraphs()){
			send_line(fd , warnning);
			return -1;
		}
		if(strcmp(cmd , "read") == 0){
			if(arg2 != NULL || strlen(cmd) + strlen(arg1) + 1 != strlen(copy)){
				send_line(fd , warnning);
				return -1;
			}
			char *out;
			int len = read_paragraph(idx , &out);
			if(len < 0)return -1;
			write(fd , out , len);
		}
		else if(strcmp(cmd , "update") == 0){
			if(arg2 == NULL || strstr(arg2 , " ") != NULL || strlen(arg2) == 0 || strlen(cmd) + strlen(arg1) + strlen(arg2) + 2 != strlen(copy)){
				send_line(fd , warnning);
				return -1;
			}
			unsigned char c;
			int test = pread(fd_index , &c , 1 , idx);
			if(test < 0){
				perror("process command : pread index");
				return -1;
			}
			int len = (int)c;
			int new_len = (strlen(arg2) > MESSAGE_SIZE)?MESSAGE_SIZE:strlen(arg2);
			if(len == new_len)
				test = update_same_size(idx , arg2 , len);
			else{
				arg2[new_len] = '\0';
				test = update_resize(idx , arg2 , new_len);
			}
			if(test < 0)return -1;
		}
		else
			send_line(fd , warnning);
	}
	return 1;
}

		
		

































	
