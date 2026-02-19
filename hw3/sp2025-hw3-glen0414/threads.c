#include "threadtools.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void fibonacci(int id, int arg) {
    thread_setup(id, arg);

    for (RUNNING->i = 1; RUNNING->i <= RUNNING->arg; RUNNING->i++) {
        if (RUNNING->i <= 2) {
            RUNNING->x = RUNNING->y = 1;
        } else {
            /* We don't need to save tmp, so it's safe to declare it here. */
            int tmp = RUNNING->y;
            RUNNING->y = RUNNING->x + RUNNING->y;
            RUNNING->x = tmp;
        }
        printf("%d %d\n", RUNNING->id, RUNNING->y);
        sleep(1);

        if (RUNNING->i == RUNNING->arg) {
            thread_exit(0);
        } else {
            thread_yield();
        }
    }
}

void stir(int id, int arg) {
    // TODO
	thread_setup(id , arg);
	RUNNING->y = (RUNNING->arg & 0xffff); // N
	RUNNING->x = (RUNNING->arg >> 16);// type

	//fprintf(stderr , "type = %d , N = %d\n" , RUNNING->x , RUNNING->y);
	/* num[i] = STIR(i , k)*/
	for(int idx = 0 ; idx <= 10 ; idx++)
		RUNNING->num[idx] = 0;
	
	if(RUNNING->x == 1){
		for(RUNNING->i = 0 ; RUNNING->i <= RUNNING->y ; RUNNING->i++){
			RUNNING->num[0] = 0;
			RUNNING->num[RUNNING->i] = 1;// if i = 0 , num[0] = 1
			for(int k = RUNNING->i-1 ; k > 0 ; k--){
				//STRL(i , k) = STRL(i-1 , k) * (i-1) + STRL(i-1 , k-1)
				RUNNING->num[k] = RUNNING->num[k] * (RUNNING->i-1) + RUNNING->num[k-1];
			}

			printf("%d " , RUNNING->id);
			for(int j = 0 ; j <= RUNNING->i ; j++)
				printf("%d%c" , RUNNING->num[j] , (j == RUNNING->i)?'\n':' ');
			sleep(1);

			if(RUNNING->i == RUNNING->y)
				thread_exit(0);
			else
				thread_yield();
		}
	}
	else if(RUNNING->x == 2){
		for(RUNNING->i = 0 ; RUNNING->i <= RUNNING->y ; RUNNING->i++){
			RUNNING->num[0] = 0;
			RUNNING->num[RUNNING->i] = 1;
			for(int k = RUNNING->i-1 ; k > 0 ; k--){
				//STRL(i , k) = STRL(i-1 , k) * k + STRL(i-1 , k-1)
				RUNNING->num[k] = RUNNING->num[k] * k + RUNNING->num[k-1];
			}

			printf("%d " , RUNNING->id);
			for(int j = 0 ; j <= RUNNING->i ; j++)
				printf("%d%c" , RUNNING->num[j] , (j == RUNNING->i)?'\n':' ');
			sleep(1);

			if(RUNNING->i == RUNNING->y)
				thread_exit(0);
			else
				thread_yield();
		}
	}
}


void worker(int id, int arg) {
    // TODO
	thread_setup(id , arg);
	RUNNING->x = RUNNING->arg >> 16;// left
	RUNNING->y = (RUNNING->arg & 0xffff);// right
	RUNNING->z = 0;// summation

	for(RUNNING->i = RUNNING->x ; RUNNING->i <= RUNNING->y ; RUNNING->i++){
		RUNNING->z += RUNNING->i;
		printf("%d %d\n" , RUNNING->id , RUNNING->z);
		sleep(1);

		if(RUNNING->i == RUNNING->y)
			thread_exit(RUNNING->z);
		else
			thread_yield();
	}
}

void coordinator(int id, int arg) {
    // TODO
	thread_setup(id , arg);
	RUNNING->x = RUNNING->arg >> 16;// sum_n
	RUNNING->y = (RUNNING->arg & 0xffff);// sum_k
	RUNNING->z = 0;

	for(RUNNING->i = 1 ; RUNNING->i <= RUNNING->y ; RUNNING->i++){
		int retval = 0;
		thread_join(RUNNING->id + RUNNING->i , retval);
		RUNNING->z += retval;
		printf("%d %d\n" , RUNNING->id , RUNNING->z);
		sleep(1);

		if(RUNNING->i == RUNNING->y)
			thread_exit(0);
		else
			thread_yield();
	}
}

