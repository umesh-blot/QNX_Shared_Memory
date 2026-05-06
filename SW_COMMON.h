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

struct WDG_DATA
{
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    volatile int state;
    int seed_i32;
    volatile int counter;
    volatile int producer_ready;
    volatile int consumer_ready;
    char message[256];
    volatile int message_ready;
    volatile int initialized;
};

extern WDG_DATA *data;


#endif
