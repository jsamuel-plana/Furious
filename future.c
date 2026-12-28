#include "future.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

Future* future_create(void) {
	Future* f = malloc(sizeof(Future));
	if (!f) return NULL;
	f->result = NULL;
	f->ready = false;
	pthread_mutex_init(&f->mtx, NULL);
	pthread_cond_init(&f->cv, NULL);
	return f;
}

void future_set(Future* f, void* value){
	pthread_mutex_lock(&f->mtx);
	f->result = value;
	f->ready = true;
	pthread_cond_broadcast(&f->cv);
	pthread_mutex_unlock(&f->mtx);
}

/* here we lock the future and then check
 * for the state of the future, is it in
 * ready or pending state, then we wait
 * for it if its not ready ...
 *
 * (i)   Lock future 
 * (ii)  check readiness
 * (iii) wait or fetch result
 */
void* future_get(Future* f){
	pthread_mutex_lock(&f->mtx);
	while(!f->ready)
		pthread_cond_wait(&f->cv, &f->mtx);
	void* result = f->result;
	pthread_mutex_unlock(&f->mtx);
	return result;
}

void future_destroy(Future* f){
	if (!f) return;
	pthread_mutex_destroy(&f->mtx);
	pthread_cond_destroy(&f->cv);
	free(f);
}
