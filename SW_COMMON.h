#ifndef SW_COMMON_H
#define SW_COMMON_H

#include <stdio.h>
#include <unistd.h>
#include <sys/neutrino.h>
#include <pthread.h>
#include <sched.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <iostream>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/dispatch.h>
#include <time.h>

#define QUEUE_SIZE 10
#define QUEUE_MSG_SIZE 256
#define QUEUE_CHECK_TIMEOUT_MS 300
#define PRODUCER_INTERVAL_MS 200
#define CONSUMER_CORE 0
#define PRODUCER_CORE 2
#define SHARED_MEM_NAME "/my_shm"

struct QueueItem
{
    char data[QUEUE_MSG_SIZE];
};

struct WDG_DATA
{
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    volatile int initialized;
    
    // Queue structure
    struct QueueItem queue[QUEUE_SIZE];
    volatile int queue_head;
    volatile int queue_tail;
    volatile int queue_count;
};

extern WDG_DATA *data;

#endif
