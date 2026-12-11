/*
 * twins_dynamic.c - HW1 Part B: DYNAMIC (work queue) partition with POSIX threads
 *
 * Count the twin prime pairs (p, p+2) with p+2 <= N, and find the largest
 * pair, using T threads. The candidates p = 2 .. N-2 are handed out in small
 * chunks of CHUNK candidates. A thread that finishes its chunk asks for the
 * next one, so fast threads simply take more chunks:
 *
 *     [2 .. N-2]  ->  chunk 0 | chunk 1 | chunk 2 | chunk 3 | ...
 *                     whoever is free takes the next chunk
 *
 * Usage: ./bin/twins_dynamic N T [CHUNK]      (default CHUNK = 1000)
 *
 * Rules
 *   - Use POSIX threads and a pthread mutex. No OpenMP, no atomics.
 *   - Do not change common.h or the output line (print_result).
 *   - Each thread keeps its OWN count and largest. No shared counter.
 *   - Must work for any N >= 0, T >= 1, CHUNK >= 1.
 *
 * Search for "TODO" - there are 3 places to fill in.
 */
#include <pthread.h>
#include <string.h>
#include "common.h"

/* Shared work queue state. Only touch next_start while holding `lock`. */
static long next_start;   /* first candidate not handed out yet      */
static long limit;        /* one past the last candidate (n - 1)     */
static long chunk;        /* candidates per chunk                    */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    int  id;       /* thread index 0 .. T-1                         */
    long count;    /* OUTPUT: twin pairs found by this thread       */
    long largest;  /* OUTPUT: largest p found by this thread, 0 if none */
} dyn_arg_t;

/*
 * Hand the caller the next chunk [*lo, *hi).
 * Returns 1 if a chunk was given, 0 if there is no work left.
 */
static int get_chunk(long *lo, long *hi)
{
    /* TODO 1: lock the mutex, take [next_start, min(next_start + chunk, limit)),
     *         advance next_start, unlock. Return 0 if next_start >= limit.
     *         Keep the locked part as short as possible, and make sure
     *         EVERY path unlocks the mutex.                                  */
    long start, end;
    int got = 0;
    
    pthread_mutex_lock(&lock);
    start = next_start;
    if (start < limit) {
        end = (start + chunk < limit) ? start + chunk : limit;
        next_start = end;
        got = 1;
    }

    pthread_mutex_unlock(&lock);
    if (got) {
        *lo = start;
        *hi = end;
    }
    return got;
}

static void *worker(void *p)
{
    dyn_arg_t *a = (dyn_arg_t *)p;

    /* TODO 2: repeatedly call get_chunk(); for each candidate p in the chunk,
     *         test p and p+2 with is_prime(). Keep the count and the largest
     *         p in LOCAL variables; stop when get_chunk() returns 0.
     *         Store them in a->count and a->largest at the end.              */
    long cnt = 0;
    long big = 0;
    long lo, hi;

    while (get_chunk(&lo, &hi)) {
        for (long x = lo; x < hi; x++) {
            if (is_prime(x) && is_prime(x + 2)) {
                cnt++;
                big = x;
            }
        }
    }
    a->count = cnt;
    a->largest = big;

    return NULL;
}

int main(int argc, char **argv)
{
    long n = (argc > 1) ? parse_long(argv[1], "N", 0) : DEFAULT_N;
    int  t = (argc > 2) ? (int)parse_long(argv[2], "T", 1) : 4;
    chunk  = (argc > 3) ? parse_long(argv[3], "CHUNK", 1) : 1000;

    next_start = 2;
    limit      = n - 1;          /* candidates are p = 2 .. n-2 */

    pthread_t *tid  = malloc(sizeof(pthread_t) * (size_t)t);
    dyn_arg_t *args = malloc(sizeof(dyn_arg_t) * (size_t)t);
    if (tid == NULL || args == NULL) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    double t0 = now_sec();

    /* TODO 3: create t threads running worker(&args[i]) (set args[i].id),
     *         join them all, then add up args[i].count into total and take
     *         the MAXIMUM of args[i].largest into largest.                   */
    for (int i = 0; i < t; i++) {
        args[i].id = i;
        args[i].count = 0;
        args[i].largest = 0;
        int rc = pthread_create(&tid[i], NULL, worker, &args[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create (thread %d): %s\n", i, strerror(rc));
            for (int j = 0; j < i; j++) 
                pthread_join(tid[j], NULL);
            free(tid);
            free(args);
            return EXIT_FAILURE;
        }
    }

    long total = 0;
    long largest = 0;
    for (int i = 0; i < t; i++) {
        int rc = pthread_join(tid[i], NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join (thread %d): %s\n", i, strerror(rc));
            free(tid);
            free(args);
            return EXIT_FAILURE;
        }
        total += args[i].count;
        if (args[i].largest > largest) {
            largest = args[i].largest;
        }
    }

    double t1 = now_sec();

    print_result(total, largest, t1 - t0);

    free(tid);
    free(args);
    return 0;
}
