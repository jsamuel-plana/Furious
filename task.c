#include "future.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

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

