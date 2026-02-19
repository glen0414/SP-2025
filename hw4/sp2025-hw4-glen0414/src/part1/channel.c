#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#include <hw4/utils.h>
#include <pthread.h>


#include "channel.h"


struct channel_header{
        int initialized;
        pthread_mutex_t m;
        pthread_cond_t cv_has_free_slot;
        pthread_cond_t cv_has_new_msg;
        uint32_t p_count;
        uint32_t s_count;
        uint64_t next_publish_seq;
        uint32_t slots_count;
};

struct msg_slot{
        uint32_t state;//0:FREE , 1:RESERVED , 2:PUBLISHED
        uint32_t refcnt;
        uint64_t seq;
        struct message_metadata msg_meta;
        char buf[4096];
};

struct channel{
        struct channel_header ch;
        struct msg_slot slots[];
};



static void lock_init_gate(int fd){
	struct flock fl = {
		.l_type = F_WRLCK,
		.l_whence = SEEK_SET,
		.l_start = 0,
		.l_len = 1,
	};
	if(fcntl(fd , F_SETLKW , &fl) < 0)
		ERROR_EXIT("fcntl lock failed");
}

static void unlock_init_gate(int fd){
	struct flock fl = {
		.l_type = F_UNLCK,
		.l_whence = SEEK_SET,
		.l_start = 0,
		.l_len = 1,
	};
	if(fcntl(fd , F_SETLK , &fl) < 0)
		ERROR_EXIT("fcntl unlock failed");
}

static void init(struct channel *v){
	
	memset(v , 0 , CHANNEL_SHM_SIZE);

	pthread_mutexattr_t attr;
	if(pthread_mutexattr_init(&attr) != 0)ERROR_EXIT("mutex_attr init fail");
	if(pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED) != 0)ERROR_EXIT("mutex_attr set pshared fail");
	if(pthread_mutex_init(&v->ch.m, &attr) != 0)ERROR_EXIT("mutex init fail");
	pthread_mutexattr_destroy(&attr);

	pthread_condattr_t cattr;
	if(pthread_condattr_init(&cattr) != 0)ERROR_EXIT("condaddr init fail");
	if(pthread_condattr_setpshared(&cattr, PTHREAD_PROCESS_SHARED) != 0)ERROR_EXIT("condattr set shared fail");
	if(pthread_cond_init(&v->ch.cv_has_free_slot , &cattr) != 0)ERROR_EXIT("cond init fail");
	if(pthread_cond_init(&v->ch.cv_has_new_msg , &cattr) != 0)ERROR_EXIT("cond init fail");
	pthread_condattr_destroy(&cattr);

	v->ch.s_count = 0;// if the caller is subscriber , then add it in subscriber_node
	v->ch.p_count = 0;
	v->ch.next_publish_seq = 0;

	size_t off_slots = offsetof(struct channel, slots);
	v->ch.slots_count = (CHANNEL_SHM_SIZE - off_slots) / sizeof(struct msg_slot);

	v->ch.initialized = 1;
}


struct channel* map(char *channel_name , int *out_fd){
	int fd = open(channel_name , O_RDWR | O_CREAT , 0666);
	if(fd < 0)
		ERROR_EXIT("open failed");

	lock_init_gate(fd);
	ftruncate(fd , CHANNEL_SHM_SIZE);

	void *base = mmap(NULL , CHANNEL_SHM_SIZE , PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	struct channel *v = (struct channel*)base;

	if(v->ch.initialized != 1)
		init(v);
	
	unlock_init_gate(fd);
	
	*out_fd = fd;
	return v;
}

void finish(struct channel *v , int fd){
	
	pthread_mutex_destroy(&v->ch.m);
	
	pthread_cond_destroy(&v->ch.cv_has_free_slot);
	pthread_cond_destroy(&v->ch.cv_has_new_msg);
	
	if(munmap(v , CHANNEL_SHM_SIZE) < 0)ERROR_EXIT("unmap fail");
	close(fd);
}


void
publisher_node(char *channel_name, produce_function_type pf, void *cookie)
{
	int fd;
	struct channel* v = map(channel_name , &fd);
	pthread_mutex_lock(&v->ch.m);
	v->ch.p_count++;
	pthread_mutex_unlock(&v->ch.m);
	
	puts("The publisher node has joined the channel.");
	fflush(stdout);

	while(1){
		//prepare msg
		pthread_mutex_lock(&v->ch.m);
		int idx = -1;
		for(uint32_t i = 0 ; i < v->ch.slots_count ; i++){
			if(v->slots[i].state == 0){
				idx = i;
				break;
			}
		}
		while(idx == -1){
			pthread_cond_wait(&v->ch.cv_has_free_slot , &v->ch.m);
			for(uint32_t i = 0 ; i < v->ch.slots_count ; i++){
				if(v->slots[i].state == 0){
					idx = i;
					break;
				}
			}
		}
		v->slots[idx].state = 1;
		uint64_t my_seq = v->ch.next_publish_seq;
		pthread_mutex_unlock(&v->ch.m);
		
		if(pf((void*)v->slots[idx].buf , &v->slots[idx].msg_meta , cookie) < 0){
			pthread_mutex_lock(&v->ch.m);
			v->slots[idx].state = 0;
			pthread_cond_signal(&v->ch.cv_has_free_slot);
			v->ch.p_count--;
			pthread_mutex_unlock(&v->ch.m);
			break;
		}
		else{
			pthread_mutex_lock(&v->ch.m);
			v->slots[idx].state = 2;
			v->slots[idx].refcnt = v->ch.s_count;
			v->slots[idx].seq = my_seq;
			v->ch.next_publish_seq++;
			
			pthread_cond_broadcast(&v->ch.cv_has_new_msg);
			pthread_mutex_unlock(&v->ch.m);
		}
	}
	
	if(v->ch.s_count == 0 && v->ch.p_count == 0)
		finish(v , fd);

}

void
subscriber_node(char *channel_name, consume_function_type cf, void *cookie)
{
	int fd;
	struct channel* v = map(channel_name , &fd);
	pthread_mutex_lock(&v->ch.m);
	v->ch.s_count++;
	pthread_mutex_unlock(&v->ch.m);

	puts("The subscriber node has joined the channel.");
    	fflush(stdout);

	uint64_t local_seq = 0;
	while(1){
		//test msg exist
		pthread_mutex_lock(&v->ch.m);
		int idx;
		while(local_seq == v->ch.next_publish_seq)
			pthread_cond_wait(&v->ch.cv_has_new_msg , &v->ch.m);
		for(uint32_t i = 0 ; i < v->ch.slots_count ; i++){
			if(v->slots[i].state == 2 && v->slots[i].seq == local_seq){
				idx = i;
				break;
			}
		}
		pthread_mutex_unlock(&v->ch.m);

		cf((void*)v->slots[idx].buf , v->slots[idx].msg_meta , cookie);

		pthread_mutex_lock(&v->ch.m);
		v->slots[idx].state = 0;
		pthread_cond_broadcast(&v->ch.cv_has_free_slot);
		local_seq++;
		pthread_mutex_unlock(&v->ch.m);

	}

	if(v->ch.s_count == 0 && v->ch.p_count == 0)
                finish(v , fd);

}
