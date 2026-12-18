/*
    pf_task.h: Abstractions for structured concurrency

USAGE
    Define this in your source:

    #define PF_TASK_IMPLEMENTATION
    #define "pf_task.h"

    This library depends on `pf.h`, so that file must be placed alongside it.

HOW TO USE
    See usage.c in the root of the repository for a simple example.

SHORT NAMES
    For convenience of use, the library exposes shorter declarations not
    qualified with the "pf_" prefix. If these conflict with the names in your
    code, define this flag before including the header:

    #define PF_TASK_NO_SHORT_NAMES
*/

#ifndef PF_TASK_H
#define PF_TASK_H

#if !defined(__STDC_VERSION__) || (__STDC_VERSION__ < 201112L)
#error C11 support required!
#endif

#ifdef __STDC_NO_THREADS__
#error C11 threads required!
#endif

#ifdef __STDC_NO_ATOMICS__
#error C11 atomics required!
#endif

#ifndef PF_TASK_NO_SHORT_NAMES
#define task_t pf_task_t
#define task_init pf_task_init
#define task_spawn_worker pf_task_spawn_worker
#define task_await_worker pf_task_await_worker
#define task_deinit pf_task_deinit

#define TASK PF_TASK
#define SPAWN PF_SPAWN
#define AWAIT PF_AWAIT
#endif

#include <stdatomic.h>
#include <stdbool.h>
#include <string.h>
#include <threads.h>

#include "pf.h"

typedef struct _pf_worker_t _pf_worker_t;
struct _pf_worker_t {
    thrd_t thrd;
    atomic_bool done;
};

// A 'namespace' or 'nursery' within which worker functions can be 'spawned' to
// run concurrently and selectively awaited if needed.
// When a task ends, all the workers spawned in it end as well.
// This structure as well as the operations on it are NOT threadsafe! This is
// by design; the task is supposed to CONTAIN concurrent work rather than itself
// be used concurrently.
typedef struct pf_task_t pf_task_t;
struct pf_task_t {
    atomic_bool done;
    pf_list_t(_pf_worker_t) workers;
};

// Create a task.
pf_task_t pf_task_init(void);

// Run `fn` taking argument `arg` concurrently within the task `t`.
// Returns a handle to the task which can be used to await it with
// pf_task_await_worker.
// Allocates internal memory using `allocator`.
// Not threadsafe.
size_t pf_task_spawn_worker(pf_task_t *t, const pf_allocator_t *allocator,
                            thrd_start_t fn, void *arg);

// Wait for a worker with the handle `id` spawned within `t` to complete.
// Not threadsafe.
int pf_task_await_worker(pf_task_t *t, size_t id);

// End a task.
// `allocator` must be the same as the one used to spawn workers, if any were
// spawned.
// Not threadsafe.
void pf_task_deinit(pf_task_t *t, const pf_allocator_t *allocator);

// Expands to a block which prepares a task and inserts `BLOCK`, to create a
// space for spawning and awaiting workers. Once `BLOCK` ends the task is
// deinitialized and all concurrent tasks are joined at once.
// `BLOCK` MUST be a `{}` block, or any construct that ends with one (like a
// braced `for` loop or `if` statement).
#define PF_TASK(allocator_ptr, BLOCK)                \
    do {                                             \
        pf_task_t __t = pf_task_init();              \
        const pf_allocator_t *__a = (allocator_ptr); \
        BLOCK                                        \
        pf_task_deinit(&__t, allocator_ptr);         \
    } while (0)

// Spawns the worker `fn` concurrently with `arg` passed to it and returns a
// handle to the concurrent task that `AWAIT` can consume.
// This MUST be called inside a `TASK` block.
#define PF_SPAWN(fn, arg) pf_task_spawn_worker(&__t, __a, fn, arg)

// Waits for a task spawned by `SPAWN` to complete and returns the return value
// of the worker.
// This MUST be called inside a `TASK` block.
#define PF_AWAIT(id) pf_task_await_worker(&__t, id)

#endif // PF_TASK_H

#ifdef PF_TASK_IMPLEMENTATION
#ifndef _PF_TASK_IMPLEMENTED
#define _PF_TASK_IMPLEMENTED

// Make sure pf.h itself is available!
#ifndef PF_IMPLEMENTATION
#define PF_IMPLEMENTATION
#include "pf.h"
#endif

pf_task_t pf_task_init(void)
{
    return (pf_task_t) {
        .done = false,
        .workers = pf_list_init(_pf_worker_t),
    };
}

static bool _pf_task_done(pf_task_t *t)
{ return atomic_load(&t->done); }

size_t pf_task_spawn_worker(pf_task_t *t, const pf_allocator_t *allocator,
                            thrd_start_t fn, void *arg)
{
    if (_pf_task_done(t))
        pf_panic("attempt to spawn a worker in an already deinit-ed task");

    pf_list_append(allocator, t->workers,
                   ((_pf_worker_t) {
                       .done = false,
                   }));
    size_t id = pf_list_len(t->workers) - 1;

    if (thrd_create(&t->workers[id].thrd, fn, arg) != thrd_success)
        pf_fatal("failed to spawn thread");

    return id;
}

int pf_task_await_worker(pf_task_t *t, size_t id)
{
    if (_pf_task_done(t))
        pf_panic("attempt to await a worker in an already deinit-ed task");

    if (atomic_load(&t->workers[id].done) == true) return -1;

    thrd_t thrd = t->workers[id].thrd;
    int res;
    if (thrd_join(thrd, &res) != thrd_success)
        pf_fatal("failed to join thread");
    atomic_store(&t->workers[id].done, true);
    return res;
}

void pf_task_deinit(pf_task_t *t, const pf_allocator_t *allocator)
{
    if (_pf_task_done(t))
        pf_panic("attempt to deinit an already deinit-ed task");

    size_t len = pf_list_len(t->workers);
    for (size_t i = 0; i < len; i++) {
        pf_task_await_worker(t, i);
    }
    atomic_store(&t->done, true);
    pf_list_deinit(allocator, t->workers);
}

#endif // _PF_TASK_IMPLEMENTED
#endif // PF_TASK_IMPLEMENTATION
