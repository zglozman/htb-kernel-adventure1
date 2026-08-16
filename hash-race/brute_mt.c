#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define TARGET 0x03319f75u
#define NTHREADS 4

static inline uint32_t hash(const char *buf, int len)
{
    uint32_t r = 0;
    for (int i = 0; i < len; i++)
    {
        uint32_t tmp = (r + buf[i]) * 0x401;
        r = tmp ^ (tmp >> 6) ^ buf[i];
    }
    return r;
}

/* Mirrors the original: 4 raw bytes little-endian, hashed with strlen()
 * semantics (stop at first 0x00 byte), 0 to 0xffffffff inclusive. */
void *worker(void *arg)
{
    uint64_t tid = (uint64_t)arg;
    for (uint64_t i = tid; i <= 0xffffffffULL; i += NTHREADS)
    {
        char buf[4];
        *(uint32_t *)buf = (uint32_t)i;
        int len = 0;
        while (len < 4 && buf[len] != 0) len++;
        if (hash(buf, len) == TARGET)
            printf("[thread %llu] match: %08x\n", (unsigned long long)tid, (uint32_t)i);
    }
    return NULL;
}

int main(void)
{
    pthread_t t[NTHREADS];
    for (uint64_t i = 0; i < NTHREADS; i++)
        pthread_create(&t[i], NULL, worker, (void *)i);
    for (int i = 0; i < NTHREADS; i++)
        pthread_join(t[i], NULL);
    return 0;
}
