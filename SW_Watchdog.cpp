#include "SW_COMMON.h"

WDG_DATA *data;

/**
 * @brief Dequeue an item from the shared queue with timeout
 * @param item Pointer to store the dequeued item
 * @return 1 if item successfully dequeued, 0 on timeout or empty
 */
int dequeue_item_wait(struct QueueItem *item)
{
	struct timespec timeout;
	int result;
	
	pthread_mutex_lock(&data->mutex);
	
	// Set timeout to QUEUE_CHECK_TIMEOUT_MS from now
	clock_gettime(CLOCK_REALTIME, &timeout);
	timeout.tv_nsec += (QUEUE_CHECK_TIMEOUT_MS * 1000000);  // Convert ms to ns
	if (timeout.tv_nsec >= 1000000000) {
		timeout.tv_sec += 1;
		timeout.tv_nsec -= 1000000000;
	}
	
	// Wait for signal or timeout
	while (data->queue_count <= 0) {
		result = pthread_cond_timedwait(&data->cond, &data->mutex, &timeout);
		if (result == ETIMEDOUT) {
			pthread_mutex_unlock(&data->mutex);
			return 0;  // Timeout - no items
		}
	}
	
	// Dequeue the item
	if (data->queue_count > 0) {
		memcpy(item, &data->queue[data->queue_head], sizeof(struct QueueItem));
		data->queue_head = (data->queue_head + 1) % QUEUE_SIZE;
		data->queue_count--;
		pthread_mutex_unlock(&data->mutex);
		return 1;  // Item dequeued
	}
	
	pthread_mutex_unlock(&data->mutex);
	return 0;  // Queue is empty
}

/**
 * @brief Consumer thread - dequeues items from shared queue
 * @param arg Thread argument (unused)
 */
void *state_0(void *arg)
{
	(void)arg;  // Mark as intentionally unused
	
	// Bind this thread to CONSUMER_CORE
	unsigned runmask = 1 << CONSUMER_CORE;
	if (ThreadCtl(_NTO_TCTL_RUNMASK, (void*)runmask) == -1) {
		perror("SW_WDG: ThreadCtl");
		return NULL;
	}
	printf("SW_WDG: Consumer thread started on core %d\n", CONSUMER_CORE);
	printf("SW_WDG: Waiting for items (max %dms wait)\n", QUEUE_CHECK_TIMEOUT_MS);

	struct QueueItem item;

	while (1)
	{
		// Wait for item with timeout, wakes up immediately if item arrives
		if (dequeue_item_wait(&item)) {
			printf("SW_WDG: Item processed: %s (Queue: %d items)\n", item.data, data->queue_count);
		}
	}

	return NULL;
}


int main()
{
    printf("SW_WDG: Watchdog process starting...\n");
    
    // Try to open existing shared memory first (if SW_Producer is already running)
    int fd = shm_open(SHARED_MEM_NAME, O_RDWR, 0666);
    
    if (fd == -1) {
        // Shared memory doesn't exist, create a new one
        printf("SW_WDG: Creating new shared memory\n");
        shm_unlink(SHARED_MEM_NAME);  // Clean up any stale reference
        
        fd = shm_open(SHARED_MEM_NAME, O_CREAT | O_RDWR, 0666);
        if (fd == -1) {
            perror("shm_open");
            return 1;
        }
        if (ftruncate(fd, sizeof(WDG_DATA)) == -1) {
            perror("ftruncate");
            return 1;
        }
        
        data = (WDG_DATA *)mmap(0, sizeof(WDG_DATA), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (data == MAP_FAILED) {
            perror("mmap");
            return 1;
        }

        // Initialize synchronization primitives
        int ret = pthread_mutex_init(&data->mutex, NULL);
        if (ret != EOK) {
            fprintf(stderr, "pthread_mutex_init failed: %s\n", strerror(ret));
            return 1;
        }

        ret = pthread_cond_init(&data->cond, NULL);
        if (ret != EOK) {
            fprintf(stderr, "pthread_cond_init failed: %s\n", strerror(ret));
            return 1;
        }

        // Initialize queue
        data->queue_head = 0;
        data->queue_tail = 0;
        data->queue_count = 0;
        memset(data->queue, 0, sizeof(data->queue));
        data->initialized = 1;
        
        printf("SW_WDG: Shared memory initialized\n");
    } else {
        // Shared memory exists, reconnect to it
        printf("SW_WDG: Connecting to existing shared memory\n");
        
        data = (WDG_DATA *)mmap(0, sizeof(WDG_DATA), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (data == MAP_FAILED) {
            perror("mmap");
            return 1;
        }
        
        // Wait for initialization flag (in case SW_Producer is initializing)
        int retry_count = 0;
        while (!data->initialized && retry_count < 50) {
            usleep(100000);  // Wait 100ms
            retry_count++;
        }
        
        if (!data->initialized) {
            fprintf(stderr, "SW_WDG: Timeout waiting for shared memory initialization\n");
            return 1;
        }
        
        printf("SW_WDG: Reconnected (Queue: %d items)\n", data->queue_count);
    }

    // Start consumer thread
	pthread_t thread_id;
	pthread_create(&thread_id, NULL, state_0, NULL);

    // Wait for consumer thread to complete (runs until killed)
    pthread_join(thread_id, NULL);
    
    printf("SW_WDG: Process exiting\n");
    return 0;
}