#include "future.h"

#include <stdlib.h>

/* every task is a function so we create
 * a definition for a function pointer which
 * apparently returns a void pointer and takes
 * in a void pointer as an argument too, we also
 * take in different parameters in the struct
 *
 * (i)   function pointer
 * (ii)  arguments passed to the func
 * (iii) Futures object holding mtx and cv
 * (iv)  pointer to the next taskN
 *
 * this would help us to properly work on our
 * thread pool and initialise a task object
 */

typedef void* (*task_func) (void* arg);
typedef struct TaskN {
	task_func func;
	void* args;
	Future* future;
	struct TaskN* next;
} TaskN;

/* a threadpool struct datastructure that would
 * hold the details of our pool initialisation
 * including the workers, number of threads, the
 * start and end of each task node denoted TaskN
 * and the process synchronisation primitives
 */

typedef struct Threadpool {
	pthread_t* workers;
	int number_of_threads;
	TaskN* task_start;
	TaskN* task_end;
	pthread_mutex_t mtx;
	pthread_cond_t cv;
	bool stop;
} Threadpool;

static void* worker_loop(void* arg) {
	Threadpool* pool = (Threadpool*) arg;
	while (true) {
		pthread_mutex_lock(&pool->mtx);
		while (!pool->stop && pool->task_start == NULL)
			pthread_cond_wait(&pool->cv, &pool->mtx);
		if (pool->stop && pool->task_start == NULL){
			pthread_mutex_unlock(&pool->mtx);
			return NULL;
		}
		TaskN* task = pool->task_start;
		pool->task_start = task->next;
		if (pool->task_start == NULL)
			pool->task_end = NULL;
		pthread_mutex_unlock(&pool->mtx);
		void* res = task->func(task->args);
		if (task->future)
			future_set(task->future, res);
		free(task);
	}
	return NULL;
}

Threadpool* threadpool_create(int num_threads){
	Threadpool* pool = malloc(sizeof(Threadpool));
	if (!pool) return NULL;

	pool->number_of_threads = num_threads;
	pool->workers = malloc(sizeof(pthread_t) * num_threads);
	pool->task_start = NULL;
	pool->task_end = NULL;
	pool->stop = false;
	pthread_mutex_init(&pool->mtx, NULL);
	pthread_cond_init(&pool->cv, NULL);

	for(int i = 0; i < num_threads; i++)
		pthread_create(&pool->workers[i], NULL, worker_loop, pool);
	return pool;
}

void threadpool_destroy(Threadpool* pool){
	if (!pool) return;

	pthread_mutex_lock(&pool->mtx);
	pool->stop = true;
	pthread_cond_broadcast(&pool->cv);
	pthread_mutex_unlock(&pool->mtx);

	for (int i = 0; i < pool->num_threads; i++)
		pthread_join(pool->workers[i], NULL);

	pthread_mutex_destroy(&pool->mtx);
	pthread_cond_destroy(&pool->cv);
	free(pool->workers);
	free(pool);
}
