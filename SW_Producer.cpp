#include "SW_COMMON.h"

WDG_DATA *data;


void *state_1(void *arg)
{
	// Bind this thread to core 2
	unsigned runmask = 1 << 2;  // Core 2
	if (ThreadCtl(_NTO_TCTL_RUNMASK, (void*)runmask) == -1) {
		perror("SW_Producer: ThreadCtl");
		return NULL;
	}
	printf("SW_Producer: Thread bound to core 2\n");

	if (timer_settime(timer_id, 0, &timer_spec, NULL) == -1) {
		perror("SW_Producer: timer_settime");
		return NULL;
	}

	printf("SW_Producer: Timer started (200ms interval)\n");

	while (1)
	{
		// Lock mutex before waiting
		pthread_mutex_lock(&data->mutex);

		// Wait for state change or timer signal
		if (data->state != 1)
		{
			pthread_cond_wait(&data->cond, &data->mutex);
			// May return EINTR when timer signal wakes us
		}

		if (data->state == 1)
		{
			printf("SW_Producer: Timer triggered - transit 1 -> 0\n");
			data->state = 0;
			pthread_cond_broadcast(&data->cond);
		}

		pthread_mutex_unlock(&data->mutex);
	}

	timer_delete(timer_id);
	return (NULL);
}

int main() {
    std::cout << "Producer: Starting..." << std::endl;
    
    int fd = shm_open("/my_shm", O_RDWR, 0666);
    if (fd == -1) 
    {
        perror("Producer: shm_open");
        return 1;
    }
    
    data = (WDG_DATA *)mmap(0, sizeof(WDG_DATA), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) 
    {
        perror("Producer: mmap");
        return 1;
    }

    // Wait for SW_WDG to initialize shared memory and create channel/connection
    int retry_count = 0;
    while (!data->initialized && retry_count < 100)
    {
        usleep(100000);  // Wait 100ms and retry
        retry_count++;
    }

    if (!data->initialized)
    {
        fprintf(stderr, "SW_Producer: Timeout waiting for SW_WDG initialization\n");
        return 1;
    }

    printf("SW_Producer: Shared memory initialized\n");

    pthread_t thread_id;
	pthread_create(&thread_id, NULL, state_1, NULL);

    // Wait for worker thread to complete
    pthread_join(thread_id, NULL);
    
    return 0;
}
