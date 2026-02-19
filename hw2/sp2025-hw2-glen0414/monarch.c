#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <stdbool.h>

#include "hw2.h"

#define ERR_EXIT(s) perror(s), exit(errno);

/*
If you need help from TAs,
please remember :
0. Show your efforts
    0.1 Fully understand course materials
    0.2 Read the spec thoroughly, including frequently updated FAQ section
    0.3 Use online resources
    0.4 Ask your friends while avoiding plagiarism, they might be able to understand you better, since the TAs know the solution, 
        they might not understand what you're trying to do as quickly as someone who is also doing this homework.
1. Be respectful
2. The quality of your question will directly impact the value of the response you get.
3. Think about what you want from your question, what is the response you expect to get
4. What do you want the TA to help you with. 
    4.0 Unrelated to Homework (wsl, workstation, systems configuration)
    4.1 Debug
    4.2 Logic evaluation (we may answer doable yes or no, but not always correct or incorrect, as it might be giving out the solution)
    4.3 Spec details inquiry
    4.4 Testcase possibility
5. If the solution to answering your question requires the TA to look at your code, you probably shouldn't ask it.
6. We CANNOT tell you the answer, but we can tell you how your current effort may approach it.
7. If you come with nothing, we cannot help you with anything.
*/

// The root should take different action from others node, you would frequently checking if the node is root.
static char root[MAX_LORD_NAME_LEN] = "WHY";

static inline bool is_WHY(char name[]) {
    return (strcmp(name, root) == 0);
}

// A bunch of prints for you
void print_direct_grant(char *lord_name) {
    fprintf(stdout, "WHY has granted %s by himself.\n", lord_name);
}

void print_indirect_grant(char *parent_lord_name, char *child_lord_name) {
    fprintf(stdout, "%s has granted %s.\n", parent_lord_name, child_lord_name);
}

void print_fail_not_exist(char *lord_A) {
    fprintf(stdout, "%s does not exist in the kingdom.\n", lord_A);
}

void print_fail_grant_fief_size(char *parent_lord_name, char* child_lord_name) {
    fprintf(stdout, "%s does not have enough fiefdom to grant %s.\n", parent_lord_name, child_lord_name);
}

void print_fail_report(char *lord_name){
    fprintf(stdout, "WHY does not get any report from %s.\n", lord_name);
}

void print_success_exchange(char *lord_A, char *lord_B) {
    fprintf(stdout, "%s and %s has exchanged their fief.\n", lord_A, lord_B);
}

void print_success_conquer(char *lord_A, char *lord_B, int fief_size) {
    fprintf(stdout, "%s conquers %s, grabbing %d land.\n", lord_A, lord_B, fief_size);
}

void print_equal_conquer() {
    printf("Both side suffer, all lords died in the war.\n");
}

void print_success_visit(char *lord_A, char *lord_B, char *lord_C) {
    fprintf(stdout, "%s is the LCA for %s and %s.\n", lord_C, lord_A, lord_B);
}

void print_fail_target_0(char *lord_A) {
    fprintf(stdout, "First lord %s does not exist in the kingdom.\n", lord_A);
}

void print_fail_target_1(char *lord_B) {
    fprintf(stdout, "Second lord %s does not exist in the kingdom.\n", lord_B);
}

void print_fail_target_both() {
    fprintf(stdout, "Both lords do not exist in the kingdom.\n");
}

void print_finish(){
    fprintf(stdout, "Congradulations! You've finished these tasks!\n");
}

/* Terminate child pseudo code
void clean_child(){
    close(child read_fd);
    close(child write_fd);
    call wait() or waitpid() to reap child; // this is blocking
}

*/

/* Remember read and write may not be fully transmitted in HW1?*/
/*void fully_write(int write_fd, void *write_buf, int write_len){
	int written = 0;
	fprintf(stderr , "write_len = %d , wrtten = %d\n" , write_len , written);
	while(written < write_len){
		int w = write(write_fd , (char*)write_buf + written , write_len - written);
		//fprintf(stderr , "w = %d\n" , w);
		if(w < 0)perror("fully_write:");
		written += w;
		fprintf(stderr , "written = %d\n" , written);
	}
}

void fully_read(int read_fd, void *read_buf, int read_len){
	int done = 0;
	fprintf(stderr , "read_len = %d\n" , read_len);
	while(done < read_len){
		int r = read(read_fd , (char*)read_buf + done , read_len - done);
		if(r < 0)perror("fully_read:");
		done += r;
		fprintf(stderr , "done = %d\n" , done);
	}
}
*/
/*
please do above 2 functions to save some time
*/

void fully_write(int fd, const void *buf, int len){
    const char *p = (const char*)buf;
    int left = len;
    while (left > 0) {
        ssize_t w = write(fd, p, left);
        if (w > 0) { p += w; left -= w; continue; }
        if (w == 0) { fprintf(stderr, "fully_write: write returned 0\n"); exit(1); }
        if (errno == EINTR) continue;
        fprintf(stderr, "fully_write(fd=%d, len=%d) errno=%d(%s)\n",
                fd, len, errno, strerror(errno));
        exit(1);
    }
}

void fully_read(int fd, void *buf, int len){
    char *p = (char*)buf;
    int left = len;
    while (left > 0) {
        ssize_t r = read(fd, p, left);
        if (r > 0) { p += r; left -= r; continue; }
        if (r == 0) { fprintf(stderr, "fully_read: EOF before %d bytes\n", len); exit(1); }
        if (errno == EINTR) continue;
        fprintf(stderr, "fully_write(fd=%d, len=%d) errno=%d(%s)\n",
                fd, len, errno, strerror(errno));
        exit(1);
    }
}


LinkList* gennode(Lord* lord){
	LinkList* node = (LinkList*)malloc(sizeof(LinkList));
	node->lord = lord;
	node->next = NULL;
	node->prev = NULL;
	return node;
}

void extract(Lord* lord , char node_info[]){
	lord->name[0] = '\0';
	char *name = strtok(node_info , "_");
	strcpy(lord->name , name);
	lord->name[strlen(name)] = '\0';
	char *digit = strtok(NULL , "");
	lord->fief_size = atoi(digit);
	//fprintf(stderr , "lord->name = %s , lord->fief_size = %d\n" , lord->name , lord->fief_size);
}

bool strcmp_prefix(char s[] , char prefix[]){
	return (strncmp(s , prefix , strlen(prefix)) == 0);
}

void Grant(Lord* lord , LinkList* head , LinkList* tail , char parent[] , char child_info[]){
	/*
	 * S -> successful
	 * F -> fail since not enough fief size
	 * N -> not found
	 * 
	 */

	if(strcmp(lord->name , parent) == 0){
		Lord* child = (Lord*)malloc(sizeof(Lord));
		char copy[MAX_LORD_INFO_LEN];
		strncpy(copy , child_info , MAX_LORD_INFO_LEN);
		extract(child , copy);
		if(lord->fief_size <= child->fief_size){
			print_fail_grant_fief_size(lord->name , child->name);
			if(!is_WHY(lord->name)){
				char status = 'F';
				fully_write(PARENT_WRITE_FD , &status , sizeof(char));
			}
			free(child);
			return;
		}

		lord->fief_size -= child->fief_size;
		int p2c[2] , c2p[2];
		pipe(p2c) ; pipe(c2p);
		int pid = fork();
		//fprintf(stderr , "child_pid = %d\n" , pid);
		if(pid == 0){
			dup2(p2c[0] , PARENT_READ_FD);
			if (p2c[0] != PARENT_READ_FD)
				close(p2c[0]);
			close(p2c[1]);

			dup2(c2p[1] , PARENT_WRITE_FD);
			if (c2p[1] != PARENT_WRITE_FD)
				close(c2p[1]);
			close(c2p[0]);
			
			execl("./monarch" , "./monarch" , child_info , NULL);
			perror("execl");
			_exit(1);
		}
		else{
			child->write_fd = p2c[1];
			close(p2c[0]);
			child->read_fd = c2p[0];
			close(c2p[1]);

			child->pid = pid;
			LinkList* new_node = gennode(child);
			new_node->next = tail;
			tail->prev->next = new_node;
			new_node->prev = tail->prev;
			tail->prev = new_node;

			//print and return the result
			if(is_WHY(lord->name))
				print_direct_grant(child->name);
			else{
				print_indirect_grant(lord->name , child->name);
				char status = 'S';
				fully_write(PARENT_WRITE_FD , &status , sizeof(char));
			}
		}
	}
	else{
		char status = 'N';
		for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
			char cmd[MAX_FULL_CMD_LEN];
			sprintf(cmd , "Grant %s %s\n" , parent , child_info);
			fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
			fully_read(ptr->lord->read_fd , &status , sizeof(char));
			if(status == 'S' || status == 'F')
				break;
		}

		//print if lord is WHY and not found the target , otherwise return the status
		if(is_WHY(lord->name)){
			if(status == 'N')
				print_fail_not_exist(parent);
		}
		else
			fully_write(PARENT_WRITE_FD , &status , sizeof(char));
	}
}

void combine_subtree(char res[MAX_SUBTREE_LEN] , Lord* lord , char subtree[MAX_CHILDREN_NUM][MAX_SUBTREE_LEN] , int num){
	
	//init
	res[0] = '\0';
	char level[MAX_SUBTREE_LAYER][MAX_SUBTREE_LEN];
	for(int i = 0 ; i < MAX_SUBTREE_LAYER ; i++)
		level[i][0] = '\0';

	int max_level = 1;
	sprintf(level[0] , "%s_%04d" , lord->name , lord->fief_size);
	for(int i = 0 ; i < num ; i++){
		int lv = 1;
		char* layer = strtok(subtree[i] , "*");
		while(layer != NULL){
			if(strlen(level[lv]) != 0)
				strcat(level[lv] , " \0");
			strncat(level[lv] , layer , strlen(layer));
			lv++;
			layer = strtok(NULL , "*");
		}
		if(lv > max_level)max_level = lv;
	}
	
	for(int i = 0 ; i < max_level ; i++){
		if(strlen(res) != 0)
			strcat(res , "*\0");
		strncat(res , level[i] , strlen(level[i]));
	}
}

void print_subtree(char res[] , int fief_size){
	char* layer = strtok(res , "*");
	while(layer != NULL){
		fprintf(stdout , "%s\n" , layer);
		layer = strtok(NULL , "*");
	}
	fprintf(stdout , "%d\n" , fief_size);
	fflush(stdout);
}

void Report(Lord* lord , LinkList* head , LinkList* tail , char parent[]){
	/*
	 * S => successful
	 * N => not found
	 */

	if(strcmp(lord->name , parent) == 0){
		char new_cmd[MAX_FULL_CMD_LEN];
		sprintf(new_cmd , "r-Rep-Report %s\n" , parent);
		int idx = 0;
		int fief_sum = lord->fief_size;
		char subtree[MAX_CHILDREN_NUM][MAX_SUBTREE_LEN];// collect the info of subtree
		for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
			fully_write(ptr->lord->write_fd , new_cmd , strlen(new_cmd));
			int size , fief_size;
			fully_read(ptr->lord->read_fd , &size , sizeof(int));
			fully_read(ptr->lord->read_fd , subtree[idx] , size);
			fully_read(ptr->lord->read_fd , &fief_size , sizeof(int));
			subtree[idx][size-1] = '\0';
			idx++;
			fief_sum += fief_size;
		}
		char res[MAX_SUBTREE_LEN];
		combine_subtree(res , lord , subtree , idx);
		print_subtree(res , fief_sum);
		if(!is_WHY(lord->name)){
			char status = 'S';
			fully_write(PARENT_WRITE_FD , &status , sizeof(char));
		}
	}
	else{
		char cmd[MAX_FULL_CMD_LEN];
		sprintf(cmd , "Report %s\n" , parent);
		char status = 'N';
		for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
			fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
			fully_read(ptr->lord->read_fd , &status , sizeof(char));
			if(status == 'S')break;
		}
		if(is_WHY(lord->name)){
			if(status == 'N')
				print_fail_report(parent);
		}
		else
			fully_write(PARENT_WRITE_FD , &status , sizeof(char));
	}
}

void r_Rep_Report(Lord* lord , LinkList* head , LinkList* tail , char parent[]){
	
	char cmd[MAX_FULL_CMD_LEN];
	sprintf(cmd , "r-Rep-Report %s\n" , parent);
	int idx = 0;
	int fief_sum = lord->fief_size;
	char subtree[MAX_CHILDREN_NUM][MAX_SUBTREE_LEN];
	for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
		fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
		int size , fief_size;
		fully_read(ptr->lord->read_fd , &size , sizeof(int));
		fully_read(ptr->lord->read_fd , subtree[idx] , size);
		fully_read(ptr->lord->read_fd , &fief_size , sizeof(int));
		subtree[idx][MAX_SUBTREE_LEN-1] = '\0';
		idx++;
		fief_sum += fief_size;
	}
	char res[MAX_SUBTREE_LEN];
	combine_subtree(res , lord , subtree , idx);
	int res_len = (int)strlen(res) + 1;
	fully_write(PARENT_WRITE_FD , &res_len , sizeof(int));
	fully_write(PARENT_WRITE_FD , res , res_len);
	fully_write(PARENT_WRITE_FD , &fief_sum , sizeof(int));
}


void Exchange(Lord* lord , LinkList* head , LinkList* tail , char targetA[] , char targetB[]){
	/*
	 * A => targetA find and has read in blocking
	 * B => targetB find and has read in blocking
	 * C => both target has been found and are ready
	 * F => finish the exchane between targets
	 * N => at least one does not exist , so we should cancel ready
	 */

	/*
	 * A write to B first
	 * then , B write to A
	 */

	//fprintf(stderr , "lord->name = %s , targetA = %s , targetB = %s\n" , lord->name , targetA , targetB);

	bool self_is_A = (strcmp(lord->name, targetA) == 0);
	bool self_is_B = (strcmp(lord->name, targetB) == 0);

	char A2B[MAX_LORD_NAME_LEN * 2 + 10] , B2A[MAX_LORD_NAME_LEN * 2 + 10];// fifo name
	sprintf(A2B , "%s2%s.fifo" , targetA , targetB);
	sprintf(B2A , "%s2%s.fifo" , targetB , targetA);
	if (is_WHY(lord->name)) {
		if (mkfifo(A2B, 0666) == -1 && errno != EEXIST) perror("mkfifo A2B");
		if (mkfifo(B2A, 0666) == -1 && errno != EEXIST) perror("mkfifo B2A");
	}



	LinkList* child_A = NULL;
	LinkList* child_B = NULL;
	char cmd[MAX_FULL_CMD_LEN];
	sprintf(cmd , "Exchange %s %s\n" , targetA , targetB);
	char status = 'N';
	for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
		fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
		fully_read(ptr->lord->read_fd , &status , sizeof(char));
		if(status == 'F')break;
		else if(status == 'A')
			child_A = ptr;
		else if(status == 'B')
			child_B = ptr;
	}

	//find both
	if(!is_WHY(lord->name)){
		if(status == 'F'){
			fully_write(PARENT_WRITE_FD , &status , sizeof(char));
			return;
		}
		if (self_is_A && child_B) {
			char go='C';
			fully_write(child_B->lord->write_fd, &go, 1);
			int fd_w = open(A2B, O_WRONLY);
			int fd_r = open(B2A, O_RDONLY);
			int A_fief = lord->fief_size, B_fief;
			fully_write(fd_w, &A_fief, sizeof(int));
			fully_read(fd_r, &B_fief, sizeof(int));
			lord->fief_size = B_fief;
			close(fd_w); close(fd_r);
			char f; fully_read(child_B->lord->read_fd, &f, 1);
			fully_write(PARENT_WRITE_FD, &f, 1);
			return;
		}
		else if (self_is_B && child_A) {
			char go='C';
			fully_write(child_A->lord->write_fd, &go, 1);
			int fd_r = open(A2B, O_RDONLY);
			int fd_w = open(B2A, O_WRONLY);
			int A_fief, B_fief = lord->fief_size;
			fully_read(fd_r, &A_fief, sizeof(int));
			fully_write(fd_w, &B_fief, sizeof(int));
			lord->fief_size = A_fief;
			close(fd_r); close(fd_w);
			char f; fully_read(child_A->lord->read_fd, &f, 1);
			fully_write(PARENT_WRITE_FD, &f, 1);
			return;
		}
		else if(child_A != NULL && child_B != NULL){
			char forward_status = 'C' , backward_status = 'F';
			//let read go first
			fully_write(child_B->lord->write_fd , &forward_status , sizeof(char));
			fully_write(child_A->lord->write_fd , &forward_status , sizeof(char));

			char f1 , f2;
			fully_read(child_A->lord->read_fd , &f1 , sizeof(char));
			fully_read(child_B->lord->read_fd , &f2 , sizeof(char));
			fully_write(PARENT_WRITE_FD , &backward_status , sizeof(char));
			return;
		}
		else if(child_A != NULL){
			char forward_status , backward_status = 'A';
			fully_write(PARENT_WRITE_FD , &backward_status , sizeof(char));
			fully_read(PARENT_READ_FD , &forward_status , sizeof(char));

			fully_write(child_A->lord->write_fd , &forward_status , sizeof(char));
			if(forward_status == 'C'){
				char f;
				fully_read(child_A->lord->read_fd , &f , sizeof(char));
				fully_write(PARENT_WRITE_FD , &f , sizeof(char));
			}
			return;
		}
		else if(child_B != NULL){
			char forward_status , backward_status = 'B';
			fully_write(PARENT_WRITE_FD , &backward_status , sizeof(char));
			fully_read(PARENT_READ_FD , &forward_status , sizeof(char));

			fully_write(child_B->lord->write_fd , &forward_status , sizeof(char));
			if(forward_status == 'C'){
				char f;
				fully_read(child_B->lord->read_fd , &f , sizeof(char));
				fully_write(PARENT_WRITE_FD , &f , sizeof(char));
			}
			return;
		}
		else{
			if(!(self_is_A || self_is_B)){
				char backward_status = 'N';
				fully_write(PARENT_WRITE_FD , &backward_status , sizeof(char));
			}
		}
	}
	// is WHY
	else{
		if(status == 'F')
			print_success_exchange(targetA , targetB);
		else if (self_is_A && child_B) {
			char go='C';
			fully_write(child_B->lord->write_fd, &go, 1);

			int fd_w = open(A2B, O_WRONLY);
			int fd_r = open(B2A, O_RDONLY);
			int A_fief = lord->fief_size, B_fief;
			fully_write(fd_w, &A_fief, sizeof(int));
			fully_read(fd_r, &B_fief, sizeof(int));
			lord->fief_size = B_fief;
			close(fd_w); close(fd_r);

			char f; fully_read(child_B->lord->read_fd, &f, 1);
			print_success_exchange(targetA, targetB);
			return;
		}

		else if (self_is_B && child_A) {
			char go='C';
			fully_write(child_A->lord->write_fd, &go, 1);
			int fd_r = open(A2B, O_RDONLY);
			int fd_w = open(B2A, O_WRONLY);
			int A_fief, B_fief = lord->fief_size;
			fully_read(fd_r, &A_fief, sizeof(int));
			fully_write(fd_w, &B_fief, sizeof(int));
			lord->fief_size = A_fief;
			close(fd_r); close(fd_w);

			char f; fully_read(child_A->lord->read_fd, &f, 1);
			print_success_exchange(targetA, targetB);
			return;
		}
		else if(child_A != NULL && child_B != NULL){
			char forward_status = 'C';
			fully_write(child_B->lord->write_fd , &forward_status , sizeof(char));
			fully_write(child_A->lord->write_fd , &forward_status , sizeof(char));

			char f1 , f2;
			fully_read(child_A->lord->read_fd , &f1 , sizeof(char));
			fully_read(child_B->lord->read_fd , &f2 , sizeof(char));
			print_success_exchange(targetA , targetB);
		}
		else if(child_A != NULL){
			char forward_status = 'N';
			fully_write(child_A->lord->write_fd , &forward_status , sizeof(char));
			print_fail_target_1(targetB);
		}
		else if(child_B != NULL){
			char forward_status = 'N';
			fully_write(child_B->lord->write_fd , &forward_status , sizeof(char));
			print_fail_target_0(targetA);
		}
		else
			print_fail_target_both();
	}


	if(strcmp(lord->name , targetA) == 0 || strcmp(lord->name , targetB) == 0){
		if(strcmp(lord->name , targetA) == 0){
			char status = 'A' , result;
			fully_write(PARENT_WRITE_FD , &status , sizeof(char));
			fully_read(PARENT_READ_FD , &result , sizeof(char));
			if(result == 'C'){
				int fd_w = open(A2B , O_WRONLY);
				int fd_r = open(B2A , O_RDONLY);
				int A_fief_size = lord->fief_size , B_fief_size;
				fully_write(fd_w , &A_fief_size , sizeof(int));
				fully_read(fd_r , &B_fief_size , sizeof(int));
				//fprintf(stderr , "lord->name = %s , lord->fief_size = %d , A_fief_size = %d , B_fief_size = %d\n" , lord->name , lord->fief_size , A_fief_size , B_fief_size);
				lord->fief_size = B_fief_size;
				//fprintf(stderr , "lord->name = %s , lord->fief_size = %d\n" , lord->name , lord->fief_size);
				close(fd_w);
				close(fd_r);
				char done = 'F';
				fully_write(PARENT_WRITE_FD , &done , sizeof(char));
			}
		}
		else{
			char status = 'B' , result;
			fully_write(PARENT_WRITE_FD , &status , sizeof(char));
			fully_read(PARENT_READ_FD , &result , sizeof(char));
			if(result == 'C'){
				int fd_r = open(A2B , O_RDONLY);
				int fd_w = open(B2A , O_WRONLY);
				int A_fief_size , B_fief_size = lord->fief_size;
				fully_read(fd_r , &A_fief_size , sizeof(int));
				fully_write(fd_w , &B_fief_size , sizeof(int));
				lord->fief_size = A_fief_size;
				close(fd_r);
				close(fd_w);
				char done = 'F';
				fully_write(PARENT_WRITE_FD , &done , sizeof(char));
			}
		}
	}
	if(is_WHY(lord->name)){
		unlink(A2B);
		unlink(B2A);
	}
}

bool Revolt(Lord* lord , LinkList* head , LinkList* tail , char parent[]){
	/*
	 * S => suceess
	 * X => its child is the target
	 * N => not find
	 */
	
	//fprintf(stderr , "Revolt : lord->name = %s , parent  = %s\n" , lord->name , parent);
	if(strcmp(lord->name , parent) == 0){
		char new_cmd[MAX_FULL_CMD_LEN];
		sprintf(new_cmd , "r-Rev-Revolt %s\n" , parent);
		int idx = 0;
		int fief_sum = lord->fief_size;
		char subtree[MAX_CHILDREN_NUM][MAX_SUBTREE_LEN];// collect the info of subtree

		LinkList* ptr = head->next;
		while(ptr != tail){
			fully_write(ptr->lord->write_fd , new_cmd , strlen(new_cmd));

			int size , fief_size;
			fully_read(ptr->lord->read_fd , &size , sizeof(int));
			fully_read(ptr->lord->read_fd , subtree[idx] , size);
			fully_read(ptr->lord->read_fd , &fief_size , sizeof(int));
			
			waitpid(ptr->lord->pid , NULL , 0);
			LinkList* next = ptr->next;
			ptr->prev->next = ptr->next;
			ptr->next->prev = ptr->prev;
			close(ptr->lord->write_fd);
			close(ptr->lord->read_fd);
			free(ptr->lord);
			free(ptr);

			ptr = next;
			subtree[idx][size-1] = '\0';
			idx++;
			fief_sum += fief_size;
		}

		char res[MAX_SUBTREE_LEN];
                combine_subtree(res , lord , subtree , idx);
                print_subtree(res , fief_sum);
                if(!is_WHY(lord->name)){
                        char status = 'X';
                        fully_write(PARENT_WRITE_FD , &status , sizeof(char));
			fully_write(PARENT_WRITE_FD , &fief_sum , sizeof(int));
                }
		return true;
	}
	else{
		char cmd[MAX_FULL_CMD_LEN];
                sprintf(cmd , "Revolt %s\n" , parent);
                char status = 'N';
                for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
                        fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
                        fully_read(ptr->lord->read_fd , &status , sizeof(char));
			if(status == 'X'){
				int subtree_sum;
				fully_read(ptr->lord->read_fd , &subtree_sum , sizeof(int));
				lord->fief_size += subtree_sum;
				
				waitpid(ptr->lord->pid , NULL , 0);
				ptr->prev->next = ptr->next;
				ptr->next->prev = ptr->prev;
				close(ptr->lord->write_fd);
				close(ptr->lord->read_fd);
				free(ptr->lord);
				free(ptr);
				break;
			}
			else if(status == 'S')break;
                }
                if(is_WHY(lord->name)){
                        if(status == 'N')
                                print_fail_not_exist(parent);
                }
                else{
			if(status == 'X')
				status = 'S';
                        fully_write(PARENT_WRITE_FD , &status , sizeof(char));
		}
		return false;
        }
}


void r_Rev_Revolt(Lord* lord , LinkList* head , LinkList* tail , char parent[]){	

	//fprintf(stderr , "r-Rev-Revolt : lord->name = %s , parent = %s\n" , lord->name , parent);
	char cmd[MAX_FULL_CMD_LEN];
        sprintf(cmd , "r-Rev-Revolt %s\n" , parent);
        int idx = 0;
        int fief_sum = lord->fief_size;
        char subtree[MAX_CHILDREN_NUM][MAX_SUBTREE_LEN];
	LinkList* ptr = head->next;
	while(ptr != tail){
		fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
		
		int size , fief_size;
		fully_read(ptr->lord->read_fd , &size , sizeof(int));
		fully_read(ptr->lord->read_fd , subtree[idx] , size);
		fully_read(ptr->lord->read_fd , &fief_size , sizeof(int));

		waitpid(ptr->lord->pid , NULL , 0);
		LinkList* next = ptr->next;
		ptr->prev->next = ptr->next;
		ptr->next->prev = ptr->prev;
		close(ptr->lord->write_fd);
		close(ptr->lord->read_fd);
		free(ptr->lord);
		free(ptr);
		
		ptr = next;
		subtree[idx][size-1] = '\0';
		idx++;
		fief_sum += fief_size;
	}

	char res[MAX_SUBTREE_LEN];
        combine_subtree(res , lord , subtree , idx);
        int res_len = (int)strlen(res) + 1;
        fully_write(PARENT_WRITE_FD , &res_len , sizeof(int));//fprintf(stderr , "W1\n");
        fully_write(PARENT_WRITE_FD , res , res_len);//fprintf(stderr , "W2\n");
        fully_write(PARENT_WRITE_FD , &fief_sum , sizeof(int));//fprintf(stderr , "W3\n");
}


void child_lose(Lord* lord , LinkList* child){
	int reward;
	fully_read(child->lord->read_fd , &reward , sizeof(int));
	lord->fief_size += reward;

	//fprintf(stderr , "child->name = %s\n" , child->lord->name);
	//kill child
	char new_cmd[MAX_FULL_CMD_LEN];
        sprintf(new_cmd , "r-Rev-Revolt %s\n" , child->lord->name);

	fully_write(child->lord->write_fd , new_cmd , strlen(new_cmd));
	int size , fief_size;
	char subtree[MAX_SUBTREE_LEN];
	fully_read(child->lord->read_fd , &size , sizeof(int));//fprintf(stderr , "size = %d\n" , size);
	fully_read(child->lord->read_fd , subtree , size);//fprintf(stderr , "subtree = %s\n" , subtree);
	fully_read(child->lord->read_fd , &fief_size , sizeof(int));//fprintf(stderr , "subtree = %d\n" , fief_size);

	waitpid(child->lord->pid , NULL , 0);
	child->prev->next = child->next;
	child->next->prev = child->prev;
	close(child->lord->write_fd);
	close(child->lord->read_fd);
	free(child->lord);
	free(child);
	//fprintf(stderr , "lord->name = %s\n" , lord->name);
}

void Conquer(Lord* lord , LinkList* head , LinkList* tail , char targetA[] , char targetB[]){
	/*
	 * first child to parent
	 * A : A is found
	 * B : B is found
	 * N : not found
	 *
	 * parent to child
	 * C : both found
	 * N : not found
	 *
	 * second child to parent
	 * W : win the battle
	 * L : lose the battle
	 * T : tie the battle
	 * S : successfully finish the battle
	 *
	 */

	//fprintf(stderr , "lord->name = %s , targetA = %s , targetB = %s\n" , lord->name , targetA , targetB);

	bool self_is_A = (strcmp(lord->name , targetA) == 0);
	bool self_is_B = (strcmp(lord->name , targetB) == 0);

	char A2B[MAX_LORD_NAME_LEN * 2 + 10] , B2A[MAX_LORD_NAME_LEN * 2 + 10];// fifo name
        sprintf(A2B , "%s2%s.fifo" , targetA , targetB);
        sprintf(B2A , "%s2%s.fifo" , targetB , targetA);
        if (is_WHY(lord->name)) {
                if (mkfifo(A2B, 0666) == -1 && errno != EEXIST) perror("mkfifo A2B");
                if (mkfifo(B2A, 0666) == -1 && errno != EEXIST) perror("mkfifo B2A");
        }

	LinkList* child_A = NULL;
	LinkList* child_B = NULL;
	char cmd[MAX_FULL_CMD_LEN];
	sprintf(cmd , "Conquer %s %s\n" , targetA , targetB);

	if(self_is_A || self_is_B){

		//collect the fiefsum of subtree
		char new_cmd[MAX_FULL_CMD_LEN];
                sprintf(new_cmd , "r-Rep-Report %s\n" , lord->name);
                int idx = 0;
                int fief_sum = lord->fief_size;
                char subtree[MAX_CHILDREN_NUM][MAX_SUBTREE_LEN];// collect the info of subtree
                for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
                        fully_write(ptr->lord->write_fd , new_cmd , strlen(new_cmd));
                        int size , fief_size;
                        fully_read(ptr->lord->read_fd , &size , sizeof(int));
                        fully_read(ptr->lord->read_fd , subtree[idx] , size);
                        fully_read(ptr->lord->read_fd , &fief_size , sizeof(int));
                        subtree[idx][size-1] = '\0';
                        idx++;
                        fief_sum += fief_size;
                }

		char status = 'N';
		for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
			fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
			fully_read(ptr->lord->read_fd , &status , sizeof(status));
			if(status == 'A')
				child_A = ptr;
			else if(status == 'B')
				child_B = ptr;
		}

		if((self_is_A && (child_B != NULL)) || (self_is_B && (child_A != NULL))){
			char t2c = 'C' , c2t;
			int fief_A , fief_B;
			if(self_is_A){
				fully_write(child_B->lord->write_fd , &t2c , sizeof(char));
				
				int fd_w = open(A2B , O_WRONLY);
				int fd_r = open(B2A , O_RDONLY);
				fief_A = fief_sum;
				fully_write(fd_w , &fief_A , sizeof(int));
				fully_read(fd_r , &fief_B , sizeof(int));
				//must win
				lord->fief_size += fief_B / 2;
				print_success_conquer(targetA , targetB , fief_B / 2);
				fully_read(child_B->lord->read_fd , &c2t , sizeof(char));
				if(c2t == 'L')
					child_lose(lord , child_B);
			}
			else if(self_is_B){
				fully_write(child_A->lord->write_fd , &t2c , sizeof(char));

				int fd_r = open(A2B , O_RDONLY);
				int fd_w = open(B2A , O_WRONLY);
				fief_B = fief_sum;
				fully_read(fd_r , &fief_A , sizeof(int));
				fully_write(fd_w , &fief_B , sizeof(int));
				//must win
				lord->fief_size += fief_A / 2;
				print_success_conquer(targetB , targetA , fief_A / 2);
				fully_read(child_A->lord->read_fd , &c2t , sizeof(char));
				if(c2t == 'L')
					child_lose(lord , child_A);
			}
			char t2p = 'S';
			fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
			return;
		}
		//this is A or B , but its child isn't
		else{
			char t2p = (self_is_A)?'A':'B' , p2t;
			fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
			fully_read(PARENT_READ_FD , &p2t , sizeof(char));
			if(p2t == 'C'){
				int fief_A , fief_B , self , oponent;
				if(self_is_A){
					int fd_w = open(A2B , O_WRONLY);
					int fd_r = open(B2A , O_RDONLY);
					fief_A = fief_sum;
					fully_write(fd_w , &fief_A , sizeof(int));
					fully_read(fd_r , &fief_B , sizeof(int));
					self = fief_A , oponent = fief_B;
				}
				else{
					int fd_r = open(A2B , O_RDONLY);
					int fd_w = open(B2A , O_WRONLY);
					fief_B = fief_sum;
					fully_read(fd_r , &fief_A , sizeof(int));
					fully_write(fd_w , &fief_B , sizeof(int));
					self = fief_B , oponent = fief_A;
				}
				if(self > oponent){
					lord->fief_size += oponent / 2;
					if(self == fief_A)
						print_success_conquer(targetA , targetB , oponent / 2);
					else
						print_success_conquer(targetB , targetA , oponent / 2);
					t2p = 'W';
					fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
				}
				else if(self < oponent){
					t2p = 'L';
					fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
					int to_parent = self / 2 + self % 2;
					fully_write(PARENT_WRITE_FD , &to_parent , sizeof(int));
				}
				else{
					t2p = 'T';
					fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
					fully_write(PARENT_WRITE_FD , &self , sizeof(int));
				}
			}
		}
	}
	else{
		char status = 'N';
		for(LinkList* ptr = head->next ; ptr != tail ; ptr = ptr->next){
			fully_write(ptr->lord->write_fd , cmd , strlen(cmd));
			fully_read(ptr->lord->read_fd , &status , sizeof(char));

			if(status == 'A')child_A = ptr;
			else if(status == 'B')child_B = ptr;
			else if(status == 'S')break;
		}
		char t2p , p2t , t2A , t2B , A2t , B2t;
		if(status == 'S'){
			if(is_WHY(lord->name)){
				unlink(A2B);
				unlink(B2A);
				return;
			}
			t2p = 'S';
			fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
			return;
		}
		if(child_A != NULL && child_B != NULL){
			t2A = t2B = 'C';
			fully_write(child_A->lord->write_fd , &t2A , sizeof(char));
			fully_write(child_B->lord->write_fd , &t2B , sizeof(char));
			fully_read(child_A->lord->read_fd , &A2t , sizeof(char));
			fully_read(child_B->lord->read_fd , &B2t , sizeof(char));
			//fprintf(stderr , "lord->name = %s , A2t = %c\n" , lord->name , A2t);
			if(B2t == 'L')
				child_lose(lord , child_B); // t2A = W => B is lose
			else if(A2t == 'L')
				child_lose(lord , child_A);
			else if(A2t == 'T'){
				print_equal_conquer();
				child_lose(lord , child_A);
				child_lose(lord , child_B);
			}
			if(!is_WHY(lord->name)){
				t2p = 'S';
				fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
				return;
			}
			if(is_WHY(lord->name)){
				unlink(A2B);
				unlink(B2A);
				return;
			}
		}
		else if(child_A != NULL){
			if(is_WHY(lord->name)){
				t2A = 'N';
				fully_write(child_A->lord->write_fd , &t2A , sizeof(char));
				print_fail_target_1(targetB);
				unlink(A2B);
				unlink(B2A);
				return;
			}
			t2p = 'A';
			fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
			fully_read(PARENT_READ_FD , &p2t , sizeof(char));
			t2A = p2t;
			fully_write(child_A->lord->write_fd , &t2A , sizeof(char));
			if(p2t == 'C'){
				fully_read(child_A->lord->read_fd , &A2t , sizeof(char));
				if(A2t == 'L' || A2t == 'T')
					child_lose(lord , child_A);
				t2p = 'S';
				fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
			}
		}
		else if(child_B != NULL){
			if(is_WHY(lord->name)){
				t2B = 'N';
				fully_write(child_B->lord->write_fd , &t2B , sizeof(char));
				print_fail_target_0(targetA);
				unlink(A2B);
				unlink(B2A);
				return;
			}
			t2p = 'B';
			fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
			fully_read(PARENT_READ_FD , &p2t , sizeof(char));
			t2B = p2t;
			fully_write(child_B->lord->write_fd , &t2B , sizeof(char));
			if(p2t == 'C'){
				fully_read(child_B->lord->read_fd , &B2t , sizeof(char));
				if(B2t == 'L' || B2t == 'T')
					child_lose(lord , child_B);
				t2p = 'S';
				fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
			}
		}
		else{
			if(is_WHY(lord->name)){
				print_fail_target_both();
				unlink(A2B);
				unlink(B2A);
				return;
			}
			t2p = 'N';
			fully_write(PARENT_WRITE_FD , &t2p , sizeof(char));
		}
	}

	if(is_WHY(lord->name)){
		unlink(A2B);
		unlink(B2A);
	}
}

		
int main(int argc, char *argv[]) {
    signal(SIGPIPE, SIG_IGN);

    // Hi! Welcome to SP Homework 2, I hope you have fun
    // Basic variables used by every process, you can move these to global variable or delete them as you please.
    char node_info[MAX_LORD_INFO_LEN]; // current process lord_info.
    Lord* lord = malloc(sizeof(Lord));
    FILE* read_fp = NULL;
    // You also need a structure to record the children info, we recommand you implement in linked list. 
    LinkList* head = gennode(lord); //dummy node
    LinkList* tail = gennode(lord);
    head->next = tail;
    tail->prev = head;


    pid_t process_pid = getpid(); // you might need this when using fork()
    if (argc != 2) {
        fprintf(stderr, "Usage: ./monarch [lord_info]\n");
        return 0;
    }
    setvbuf(stdout, NULL, _IONBF, 0); // prevent buffered I/O, equivalent to fflush() after each stdout, study this as you may need to do it for other nodes against their parents.
    
    // Put argument one into lord_info
    strncpy(node_info, argv[1], MAX_LORD_INFO_LEN);
    
    // Start to run the main process (root WHY).
    if(is_WHY(node_info)){
        strncpy(lord->name, node_info,MAX_LORD_NAME_LEN);      // put name into lord structure
        lord->name[3] = '\0';        // in case strcmp messes with you
        read_fp = stdin;             // takes commands from stdin
        lord->fief_size = 10000;     // fief_size is 10000 for why at begining
    }
    // Create child process (other nodes).
    else{
        // extract name and value from info
        // where do you read from?
        // anything else you have to do before you start taking commands?
	extract(lord , node_info);
	read_fp = fdopen(PARENT_READ_FD , "r");

    }

    //TODO:
    /* You may follow SOP if you wish, but it is not guaranteed to consider every possible outcome

    1. Read from parent/stdin
    2. Determine what the command is (Grant, Report, Exchange, Revolt, Conquer, Visit(bonus)), I recommend using strcmp() and/or char check
    3. Find out who should execute the command (extract information received)
    4. Execute the command or tell the target lords to execute the command
        4.1 Command passing may be required here
    5. After previous command is done, repeat step 1.
    */

    char cmd[MAX_FULL_CMD_LEN];
    while(fgets(cmd , MAX_FULL_CMD_LEN , read_fp)){
	    //fprintf(stderr , "lord->name = %s , cmd = %s\n" , lord->name , cmd);
	    if(cmd[strlen(cmd)-1] == '\n')
		    cmd[strlen(cmd) - 1] = '\0';
	    if(strcmp_prefix(cmd , "Grant ")){
		    char parent[MAX_LORD_NAME_LEN] , child_info[MAX_LORD_INFO_LEN];
		    sscanf(cmd , "Grant %s %s" , parent , child_info);
		    Grant(lord , head , tail , parent , child_info);
	    }
	    else if(strcmp_prefix(cmd , "Report ")){
		    char parent[MAX_LORD_NAME_LEN];
		    sscanf(cmd , "Report %s" , parent);
		    Report(lord , head , tail , parent);
	    }
	    else if(strcmp_prefix(cmd , "r-Rep-Report ")){
		    char parent[MAX_LORD_NAME_LEN];
		    sscanf(cmd , "r-Rep-Report %s" , parent);
		    r_Rep_Report(lord , head , tail , parent);
	    }
	    else if(strcmp_prefix(cmd , "Exchange ")){
		    char targetA[MAX_LORD_NAME_LEN] , targetB[MAX_LORD_NAME_LEN];
		    sscanf(cmd , "Exchange %s %s" , targetA , targetB);
		    Exchange(lord , head , tail ,targetA , targetB);
	    }
	    else if(strcmp_prefix(cmd , "Revolt ")){
		    char parent[MAX_LORD_NAME_LEN];
		    sscanf(cmd , "Revolt %s" , parent);
		    bool is_target = Revolt(lord , head , tail , parent);
		    if(is_target){
			    if(is_WHY(lord->name))
				    print_finish();
			    break;
		    }
	    }
	    else if(strcmp_prefix(cmd , "r-Rev-Revolt ")){
		char parent[MAX_LORD_NAME_LEN];
		sscanf(cmd , "r-Rev-Revolt %s" , parent);
		r_Rev_Revolt(lord , head , tail , parent);
		break;
	    }
	    else if(strcmp_prefix(cmd , "Conquer ")){
		    char targetA[MAX_LORD_NAME_LEN] , targetB[MAX_LORD_NAME_LEN];
		    sscanf(cmd , "Conquer %s %s" , targetA , targetB);
		    Conquer(lord , head , tail , targetA , targetB);
	    }

    }



    // Hint: Do not stop the loop before receiving the command "Revolt" and the node in the target's subtree.
    // Please keep in mind that every process runs this exact same program, so think of all the possible cases and implement them

    /* pseudo code
    if(Grant){
        create array[2]
        make pipe
        use fork.
            Hint: Remember to fully understand how fork works, what it copies or doesn't
        check if you are parent or child
        as parent or child, think about what you do next.
            Hint: child needs to run this program again
    }
    else if(Report){
        obtain the info of this subtree, what are their info?
        distribute the info into levels 1 to 6 (refer to Additional Specifications: subtree level <= 6)
        use above distribution to print out level by level
            Q: why do above? can you make each process print itself?
            Hint: we can only print line by line, is DFS or BFS better in this case?
    }
    else if(Revolt){
        perform Report
        terminate the entire subtree
            Q1: what resources have to be cleaned up and why?
            Hint: Check pseudo code above
            Q2: what commands needs to be executed? what are their orders to avoid deadlock or infinite blocking?
            A: (tell child to die, reap child, tell parent you're dead, return (die))
        the parent of target node should update the children info structure
    }
    else if(Exchange){
        remember to make fifo
        find the two targets nodes
        collect the existence status when passing command
        decide the time and the order for exchange data in FIFOs
        root should handle the case when targets not exist
    }
    else if(Conquer){
        remember to make fifo
        find the two targets nodes
        collect the existence status when passing command
        perform Report to collect the total fief size
        exchange total fief size
        winner update the total fief size
        loser perform Revolt to kill the subtree
            Note: the parent of loser should keep waiting for the loser node terminate
        root should handle the case when targets not exist
    } else if(Visit){
        finding the LCA of two target nodes
        bonus has no hints :D
    }
    else{
        there's an error, we only have valid commmands in the test cases
        fprintf(stderr, "%s received error input : %s\n", lord->name, full_cmd); // use this to print out what you received
    }
    */

   // Final print, please leave this in, it may bepart of the test case output
    /*
    if(is_WHY(lord->name)){
        print_finish();
    }*/
    
    return 0;
}
