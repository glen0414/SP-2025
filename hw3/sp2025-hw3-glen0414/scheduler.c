#include "threadtools.h"
#include <sys/signal.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdbool.h>

/*
 * Print out the signal you received.
 * If SIGALRM is received, reset the alarm here.
 * This function should not return. Instead, call siglongjmp(sched_buf, 1).
 */
void sighandler(int signo) {
    // TODO
	if(signo == SIGTSTP)
		printf("caught SIGTSTP\n");
	else if(signo == SIGALRM){
		printf("caught SIGALRM\n");
		alarm(timeslice);
	}
	//just 
	sigprocmask(SIG_SETMASK, &base_mask, NULL);
	siglongjmp(sched_buf , 1);
}

/*
 * Prior to calling this function, both SIGTSTP and SIGALRM should be blocked.
 */
void scheduler() {
    // TODO
	int jmpVal = sigsetjmp(sched_buf , 1);
	//fprintf(stderr , "rq_size = %d\n" , rq_size);
	if(jmpVal == 0){
		rq_current = 0;
		siglongjmp(RUNNING->environment , 1);
	}
	else{
		//process waiting queue
		int idx = 0;
		while(idx < wq_size){
			int waiting_for = waiting_queue[idx]->waiting_for;
			if(waiting_for == -1){
				ready_queue[rq_size++] = waiting_queue[idx];
				for(int j = idx ; j < wq_size-1 ; j++)
					waiting_queue[j] = waiting_queue[j+1];
				wq_size--;
			}
			else
				idx++;
		}

		//process the nonempty case
		bool empty = false;
		if(jmpVal == 1)
			rq_current = (rq_current == rq_size-1)?0:rq_current+1;
		else if(jmpVal == 2){
			waiting_queue[wq_size++] = RUNNING;
			if(rq_size == 1){
				rq_size = 0;
				empty = true;
			}
			else{
				if(rq_current == rq_size-1){
					rq_current = 0;
					rq_size--;
				}
				else{
					ready_queue[rq_current] = ready_queue[rq_size-1];
					rq_size--;
				}
			}
		}
		else if(jmpVal == 3){
			int id = RUNNING->id;
			free(RUNNING);
			for(int i = 0 ; i < wq_size ; i++){
				if(waiting_queue[i]->waiting_for == id)
					waiting_queue[i]->waiting_for = -1;
			}
			if(rq_size == 1){
				rq_size = 0;
				empty = true;
			}
			else{
				if(rq_current == rq_size-1){
					rq_current = 0;
					rq_size--;
				}
				else{
					ready_queue[rq_current] = ready_queue[rq_size-1];
					rq_size--;
				}
			}
		}

		//ready queue is empty
		if(empty){
			if(wq_size == 0)
				return;
			else{
				int idx = 0;
				while(idx < wq_size){
					int waiting_for = waiting_queue[idx]->waiting_for;
					if(waiting_for == -1){
						ready_queue[rq_size++] = waiting_queue[idx];
						for(int j = idx ; j < wq_size-1 ; j++)
							waiting_queue[j] = waiting_queue[j+1];
						wq_size--;
					}
					else
						idx++;
				}
				rq_current = 0;
			}
		}
		//just ensure the signal is block
		sigprocmask(SIG_SETMASK, &base_mask, NULL);
		//fprintf(stderr , "rq_current = %d\n" , rq_current);
		siglongjmp(RUNNING->environment , 1);
	}
}

















