#include "SW_COMMON.h"

WDG_DATA *data;

// Signal handlers for timers
void timer_handler_0(int sig) {
	// Handler for SW_WDG timer - interrupts pthread_cond_wait
}

void timer_handler_1(int sig) {
	// Handler for SW_Producer timer - interrupts pthread_cond_wait
}

void *state_0(void *arg)
{
	// Bind this thread to core 0
	unsigned runmask = 1 << 0;  // Core 0
	if (ThreadCtl(_NTO_TCTL_RUNMASK, (void*)runmask) == -1) {
		perror("SW_WDG: ThreadCtl");
		return NULL;
	}
	printf("SW_WDG: Thread bound to core 0\n");

	timer_t timer_id;
	struct sigevent event;
	struct itimerspec timer_spec;

	// Set up signal handlers
	signal(SIGUSR1, timer_handler_0);

	// Set up timer to send signals every 100ms
	memset(&event, 0, sizeof(event));
	event.sigev_notify = SIGEV_SIGNAL;
	event.sigev_signo = SIGUSR1;
	event.sigev_value.sival_int = 0;

	if (timer_create(CLOCK_REALTIME, &event, &timer_id) == -1) {
		perror("SW_WDG: timer_create");
		return NULL;
	}

	// Start timer: 100ms repeating
	timer_spec.it_value.tv_sec = 0;
	timer_spec.it_value.tv_nsec = 100000000;  // 100ms
	timer_spec.it_interval.tv_sec = 0;
	timer_spec.it_interval.tv_nsec = 100000000;  // 100ms

	if (timer_settime(timer_id, 0, &timer_spec, NULL) == -1) {
		perror("SW_WDG: timer_settime");
		return NULL;
	}

	printf("SW_WDG: Timer started (100ms interval)\n");

	while (1)
	{
		// Lock mutex before waiting
		pthread_mutex_lock(&data->mutex);

		// Wait for state change or timer signal
		if (data->state != 0)
		{
			pthread_cond_wait(&data->cond, &data->mutex);
			// May return EINTR when timer signal wakes us
		}

		if (data->state == 0)
		{
			printf("SW_WDG: Timer triggered - transit 0 -> 1\n");
			data->state = 1;
			pthread_cond_broadcast(&data->cond);
		}

		pthread_mutex_unlock(&data->mutex);
	}

	timer_delete(timer_id);
	return (NULL);
}

int main() {
    std::cout << "Hello QNX from C++!" << std::endl;
    
    // Clean up old shared memory
    shm_unlink("/my_shm");
    
    int fd = shm_open("/my_shm", O_CREAT | O_RDWR, 0666);
    if (fd == -1) 
    {
        perror("shm_open");
        return 1;
    }
    if (ftruncate(fd, sizeof(WDG_DATA)) == -1) 
    {
        perror("ftruncate");
        return 1;
    }
    data = (WDG_DATA *)mmap(0, sizeof(WDG_DATA), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) 
    {
        perror("mmap");
        return 1;
    }

    int ret;

	ret = pthread_mutex_init(&data->mutex, NULL);
	if (ret != EOK)
	{
		fprintf(stderr, "pthread_mutex_init failed: %s\n", strerror(ret));
		exit(EXIT_FAILURE);
	}

	ret = pthread_cond_init(&data->cond, NULL);
	if (ret != EOK)
	{
		fprintf(stderr, "pthread_cond_init failed: %s\n", strerror(ret));
		exit(EXIT_FAILURE);
	}

	data->state = 0;
	data->initialized = 1;

	pthread_t thread_id;
	pthread_create(&thread_id, NULL, state_0, NULL);

	// Wait for worker thread to complete
    pthread_join(thread_id, NULL);
	printf("SW_WDG: Main exiting\n");
    return 0;
}