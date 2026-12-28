# Furious
> Futures and a thread pool in C, built on POSIX threads.

Furious is a small C project that builds the core pieces of asynchronous programming from scratch. A **future** stands in for a value that will be ready later, and a **thread pool** runs tasks on a fixed set of worker threads and delivers each result through a future. The design is similar to `std::future` in C++.

## Features
- [x] [Future](future.c) that blocks the caller until a result is ready
- [x] [Task object](task.c) holding a function, its argument and its future
- [ ] [Thread pool](task.c)
  - [x] Pool creation
  - [x] Worker loop
  - [ ] Task submission
  - [ ] Shutdown and cleanup
- [x] [Makefile](makefile)
- [x] [Shared header](future.h)
- [ ] Tests and examples

## How it works

```
task -> queue -> worker thread -> future_set -> future_get returns the result
```

1. A task is added to the end of the pool's queue.
2. An idle worker wakes up, takes the task from the front of the queue and runs it outside the lock, so other workers can carry on.
3. The worker stores the return value in the task's future with `future_set`.
4. Any thread waiting in `future_get` wakes up and receives the value.

Step 1 is the part that has no function yet.

## Future

A `Future` holds a result pointer, a ready flag, a mutex and a condition variable.

| Function | What it does |
| --- | --- |
| `future_create()` | Allocates a pending future. Returns `NULL` if allocation fails |
| `future_set(f, value)` | Stores the result, marks the future ready and wakes every waiting thread |
| `future_get(f)` | Waits until the future is ready, then returns the result |
| `future_destroy(f)` | Frees the future. Passing `NULL` is safe |

- `future_get` can be called more than once, and from several threads. Each call returns the same pointer.
- `future_get` has no timeout, so it waits forever if the result is never set.
- The future does not own its result. If the result was allocated, the caller must free it.
- Only destroy a future when no thread is still using it.

### Example

One thread produces a value while `main` waits for it:

```c
#include <stdio.h>
#include <unistd.h>
#include "future.h"

static void* produce(void* arg) {
	static int answer = 42;
	sleep(1);
	future_set((Future*) arg, &answer);
	return NULL;
}

int main(void) {
	Future* f = future_create();
	if (!f) return 1;

	pthread_t thread;
	if (pthread_create(&thread, NULL, produce, f) != 0) {
		future_destroy(f);
		return 1;
	}

	int* result = future_get(f);   /* waits about one second */
	printf("result: %d\n", *result);

	pthread_join(thread, NULL);
	future_destroy(f);
	return 0;
}
```

Save it as `example.c` in the project folder, [build the library](#building), then compile and run it:

```bash
cc -std=c11 -Wall example.c build/libfurious.a -o example -pthread
```

```bash
./example
```

It prints `result: 42`.

## Thread pool

A `Threadpool` holds the worker threads, a linked list of tasks, a stop flag, and a mutex and condition variable that protect the queue.

- **Tasks:** a `TaskN` stores a function of type `void* (*)(void*)`, its argument, an optional future and a pointer to the next task. Tasks run in first-in, first-out order.
- **Workers:** `threadpool_create(n)` starts `n` workers. Each one sleeps while the queue is empty, so idle workers do not use CPU time.
- **Stopping:** when the stop flag is set, workers finish the tasks left in the queue before they exit.

## Building

```bash
make
```

This builds a static library, `build/libfurious.a`. To remove the build files, run `make clean`.

## Requirements

- A C11 compiler and make
- POSIX threads (Linux or macOS)
- The libcurl headers, because `future.c` includes `curl/curl.h`. Nothing uses libcurl yet, so it does not need to be linked

## Current limitations

- There is no function to add a task to the pool, or to stop the pool and free it.
- `threadpool_create` does not check whether allocating the workers or starting a thread failed.
