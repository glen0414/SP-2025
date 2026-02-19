#include <stdlib.h>
#include <string.h>

#include <pthread.h>

#include <hw4/utils.h>
#include <hw4/sha256.h>

#include "channel.h"

#define BLOCK_SIZE 4096


struct merkle_node{
	char hash[SHA256_LEN + 1];
	int ready;
};

struct file_ctx{
	char filename[21];
	uint32_t total_len;
	size_t block_cnt;
	int max_layer;
	struct merkle_node **arr;//arr[layer][idx]
	int *n_nodes;//n_nodes[layer];
	pthread_mutex_t lock;
	struct file_ctx *next;
	int finish;
};

int merkle_total_layers(uint32_t block_cnt) {
	if (block_cnt == 0) return 0;
	int layers = 0;
	size_t nodes = block_cnt;
	while (1) {
		layers++;
		if (nodes <= 1) break;
		nodes = (nodes + 1) / 2;
	}
	return layers;
}


struct file_ctx* gen_file_ctx(char name[] , int total_len){
	struct file_ctx *f = (struct file_ctx*)malloc(sizeof(struct file_ctx));
	strcpy(f->filename , name);
	f->total_len = total_len;
	f->block_cnt = (f->total_len + BLOCK_SIZE - 1) / BLOCK_SIZE;
	
	f->max_layer = merkle_total_layers(f->block_cnt);
	if(f->max_layer > 0){
		f->arr = (struct merkle_node**)malloc(sizeof(struct merkle_node*) * f->max_layer);
		f->n_nodes = malloc(sizeof(int) * f->max_layer);

		int nodes = f->block_cnt;
		for(int i = 0 ; i < f->max_layer ; i++){
			f->arr[i] = calloc(nodes, sizeof(struct merkle_node));
			f->n_nodes[i] = nodes;
			nodes = (nodes + 1) / 2;
		}
	}
	
	pthread_mutexattr_t attr;
        if(pthread_mutexattr_init(&attr) != 0)ERROR_EXIT("mutex_attr init fail");
	if(pthread_mutex_init(&f->lock , &attr) != 0)ERROR_EXIT("mutex_init fail");
	pthread_mutexattr_destroy(&attr);
	f->next = NULL;
	f->finish = 0;
	return f;
}

struct tasks{
	struct file_ctx *f;
	int layer;
	int idx;
	struct tasks* next;
};

struct tasks* gen_tasks(struct file_ctx* file){
	struct tasks *t = (struct tasks*)malloc(sizeof(struct tasks));
	t->f = file;
	t->next = NULL;
	return t;
}

// global variable
pthread_mutex_t file_list_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t task_list_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t task_empty = PTHREAD_COND_INITIALIZER;

struct file_ctx *f_head;
struct tasks *t_head;

void
process_block(void *buffer, struct message_metadata m, void *cookie)
{
	pthread_mutex_lock(&file_list_lock);
	struct file_ctx *fptr = f_head;
	while(fptr->next != NULL){
		if(strcmp(fptr->next->filename , m.name) == 0)
			break;
		fptr = fptr->next;
	}
	
	//first task of some files
	if(fptr->next == NULL){
		struct file_ctx *new_f = gen_file_ctx(m.name , m.total_len);
		fptr->next = new_f;
		fptr = new_f;
	}
	else
		fptr = fptr->next;
	pthread_mutex_unlock(&file_list_lock);

	//load the task to corresponding file
	pthread_mutex_lock(&task_list_lock);
	
	struct tasks *prev = t_head;
	while(prev->next != NULL)
		prev = prev->next;
	struct tasks *new_t = gen_tasks(fptr);
	prev->next = new_t;
	new_t->layer = 0;
	new_t->idx = m.offset / BLOCK_SIZE;

	//add hash
        pthread_mutex_lock(&fptr->lock);

        sha256(buffer , m.len , fptr->arr[new_t->layer][new_t->idx].hash);
        fptr->arr[new_t->layer][new_t->idx].ready = 1;
	pthread_mutex_unlock(&fptr->lock);
	
	pthread_cond_signal(&task_empty);
	pthread_mutex_unlock(&task_list_lock);

}

void *
worker(void *args __maybe_unused)
{
	while(1){
		pthread_mutex_lock(&task_list_lock);
		while(t_head->next == NULL)
			pthread_cond_wait(&task_empty , &task_list_lock);
		struct tasks *t = t_head->next;
		t_head->next = t->next;
		pthread_mutex_unlock(&task_list_lock);

		struct file_ctx *f = t->f;
		int idx = t->idx;
		int layer = t->layer;
		
		pthread_mutex_lock(&f->lock);
		if (f->finish) { pthread_mutex_unlock(&f->lock); free(t); continue; }

		while(1){
			if(layer == f->max_layer - 1 && f->finish == 0){
				printf("[ANSWER] %s: %s\n" , f->filename , f->arr[layer][idx].hash);
				fflush(stdout);
				f->finish = 1;
				break;
			}

			int sib_idx = (idx % 2 == 0)?idx+1:idx-1;
			if(sib_idx >= f->n_nodes[layer]){
				strcpy(f->arr[layer+1][idx/2].hash , f->arr[layer][idx].hash);
				f->arr[layer+1][idx/2].ready = 1;
				layer++;
				idx /= 2;
				continue;
			}

			if(f->arr[layer][sib_idx].ready == 0){
				f->arr[layer][idx].ready = 1;
				break;
			}

			char hash_cat[(SHA256_LEN + 1) * 2];
			int i = (idx > sib_idx)?sib_idx:idx;
			int j = (idx > sib_idx)?idx:sib_idx;
			strcpy(hash_cat , f->arr[layer][i].hash);
			strcat(hash_cat , f->arr[layer][j].hash);
		
			sha256(hash_cat , strlen(hash_cat) , f->arr[layer+1][idx/2].hash);
			f->arr[layer+1][idx/2].ready = 1;
			idx /= 2;
			layer++;
		}
		pthread_mutex_unlock(&f->lock);
	}
	return NULL;
}

void
spawn_workers(int nr_threads)
{
    /*
     * Note: This function currently does not store thread IDs.
     *       It's just a prototype, feel free to modify.
     */

    pthread_t t;

    for (int i = 0; i < nr_threads; i++) {
        if (pthread_create(&t, NULL, worker, NULL) != 0)
            ERROR_EXIT("`pthread_create` failed\n");
	pthread_detach(t);
    }
}

int
main(int argc, char *argv[])
{
    if (argc != 3)
        ERROR_EXIT("Usage: %s <channel name (<= %d chars)> <threads num ([1:32])>\n",
                   argv[0], CHANNEL_MAX_NAME_LEN);
    if (strlen(argv[1]) > CHANNEL_MAX_NAME_LEN)
        ERROR_EXIT("Usage: %s <channel name (<= %d chars)> <threads num ([1:32])>\n",
                   argv[0], CHANNEL_MAX_NAME_LEN);

    int nr_threads = atoi(argv[2]);
    if (nr_threads < 1 || nr_threads > 32)
        ERROR_EXIT("Usage: %s <channel name (<= %d chars)> <threads num ([1:32])>\n",
                   argv[0], CHANNEL_MAX_NAME_LEN);

    //init
    f_head = gen_file_ctx("" , 0);
    t_head = gen_tasks(f_head);

    spawn_workers(nr_threads);
    subscriber_node(argv[1], process_block, NULL);

    return 0;
}
