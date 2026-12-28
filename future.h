#ifndef FUTURE_H
#define FUTURE_H

#include <pthread.h>
#include <stdbool.h>

/* here i'm creating an abstraction for a 
 * Future type, futures are data structures
 * that would return a result at a later time
 * it promises to return a value when ready
 *
 * (i)   promised resulting value
 * (ii)  ready or pending state
 * (iii) mutexes and cvs for synchronisation
 *
 * those are the building blocks for a future
 * object used in multithreaded programming
 */
typedef struct {
	void* result;
	bool ready;
	pthread_mutex_t mtx;
	pthread_cond_t cv;
} Future;

Future* future_create(void);
void future_set(Future* f, void* value);
void* future_get(Future* f);
void future_destroy(Future* f);

#endif
