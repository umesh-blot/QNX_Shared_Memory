# QNX_Shared_Memory
This is a software implementation of a Producer and Consumer using Shared Memory IPC with a condition variable for synchronization on QNX.

## Implementation Inputs
- Shared memory name/key: string (e.g. "/shm_qnx_example")
- Shared memory size: integer (bytes)
- Buffer element size: integer (bytes) for each produced item
- Number of buffer elements: integer (ring buffer capacity)
- Producer input source: file path or stdin
- Consumer output sink: file path or stdout
- Synchronization primitives: mutex and condition variable (created in shared memory)
- Timeout values (optional): seconds for timed wait on condition variable

## Build
- Use the QNX Momentics toolchain or qcc/q++ to compile producer and consumer.

Example:
qcc -Vgcc_ntoarmv7le -o producer producer.c -lrt -lpthread
qcc -Vgcc_ntoarmv7le -o consumer consumer.c -lrt -lpthread

## Run
- Start the consumer first to create/attach to shared memory and wait on the condition variable.
- Start the producer with the shared memory name, buffer size and input source.

Example:
./consumer /shm_qnx_example 4096 64
./producer /shm_qnx_example 4096 64 input.dat

## Shared memory layout (example)
- Header: magic/version
- Mutex
- Condition variable
- Read and write indices (integers)
- Ring buffer data area (number_of_elements * element_size)

## Notes
- Ensure both processes use the same structure definitions and alignment.
- Clean up shared memory on exit to avoid leaks (shm_unlink / shm_open cleanup depending on API).
- Use proper error checking for robust production use.

