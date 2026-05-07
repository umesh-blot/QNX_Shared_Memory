#include "SW_COMMON.h"

WDG_DATA *data;

/**
 * @brief Enqueue an item to the shared queue and signal the consumer
 * @param msg Message to enqueue
 * @return 1 if successfully enqueued, 0 if queue is full
 */
int enqueue_item(const char *msg)
{
	pthread_mutex_lock(&data->mutex);
	
	if (data->queue_count >= QUEUE_SIZE) {
		pthread_mutex_unlock(&data->mutex);
		return 0;  // Queue is full
	}
	
	strncpy(data->queue[data->queue_tail].data, msg, QUEUE_MSG_SIZE - 1);
	data->queue[data->queue_tail].data[QUEUE_MSG_SIZE - 1] = '\0';  // Ensure null termination
	data->queue_tail = (data->queue_tail + 1) % QUEUE_SIZE;
	data->queue_count++;
	
	// Signal the condition variable to wake up waiting consumer
	pthread_cond_signal(&data->cond);
	
	pthread_mutex_unlock(&data->mutex);
	return 1;  // Item enqueued
}

/**
 * @brief Producer thread - enqueues items to shared queue
 * @param arg Thread argument (unused)
 */
void *state_1(void *arg)
{
	(void)arg;  // Mark as intentionally unused
	
	// Bind this thread to PRODUCER_CORE
	unsigned runmask = 1 << PRODUCER_CORE;
	if (ThreadCtl(_NTO_TCTL_RUNMASK, (void*)runmask) == -1) {
		perror("SW_Producer: ThreadCtl");
		return NULL;
	}
	printf("SW_Producer: Producer thread started on core %d\n", PRODUCER_CORE);
	printf("SW_Producer: Generating items every %dms\n", PRODUCER_INTERVAL_MS);

	int msg_count = 0;
	char msg_buffer[QUEUE_MSG_SIZE];

	while (1)
	{
		// Generate item at PRODUCER_INTERVAL_MS
		usleep(PRODUCER_INTERVAL_MS * 1000);
		
		// Create a message
		snprintf(msg_buffer, sizeof(msg_buffer), "Message_%d", msg_count++);
		
		// Try to enqueue the item and signal consumer
		if (enqueue_item(msg_buffer)) {
			printf("SW_Producer: Enqueued: %s (Queue: %d items)\n", msg_buffer, data->queue_count);
		} else {
			printf("SW_Producer: Queue full, dropped: %s\n", msg_buffer);
		}
	}

	return NULL;
}


int main()
{
    printf("SW_Producer: Producer process starting...\n");
    
    int fd = shm_open(SHARED_MEM_NAME, O_RDWR, 0666);
    if (fd == -1) {
        fprintf(stderr, "SW_Producer: Shared memory not found. Start SW_WDG first.\n");
        return 1;
    }
    
    data = (WDG_DATA *)mmap(0, sizeof(WDG_DATA), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    // Wait for SW_WDG to initialize shared memory
    int retry_count = 0;
    while (!data->initialized && retry_count < 100) {
        usleep(100000);  // Wait 100ms and retry
        retry_count++;
    }

    if (!data->initialized) {
        fprintf(stderr, "SW_Producer: Timeout waiting for initialization\n");
        return 1;
    }

    printf("SW_Producer: Connected to shared memory\n");

    // Start producer thread
    pthread_t thread_id;
	pthread_create(&thread_id, NULL, state_1, NULL);

    // Wait for producer thread to complete (runs until killed)
    pthread_join(thread_id, NULL);
    
    printf("SW_Producer: Process exiting\n");
    return 0;
}
