# QNX_Shared_Memory
This project implements a high-performance Producer-Consumer pattern on QNX using Shared Memory IPC. It consists of a **Watchdog (Consumer)** and a **Producer** process synchronized via POSIX primitives stored directly in shared memory.

## Prerequisites
- **OS**: QNX Neutrino RTOS.
- **SDK**: QNX Software Development Platform (SDP) 8.0.
- **Hardware**: Multi-core target (e.g., Raspberry Pi 4 or QNX VM) for core affinity features.

## Implementation Inputs
- **Shared Memory Name**: Defined as `SHARED_MEM_NAME` in `SW_COMMON.h`.
- **Data Structure**: `WDG_DATA` containing a mutex, condition variable, and a ring buffer.
- **Core Affinity**: Threads are bound to specific cores using `ThreadCtl` (`PRODUCER_CORE` and `CONSUMER_CORE`).
- **Synchronization**: `pthread_mutex` for mutual exclusion and `pthread_cond` for signaling.
- **Timing & Timeouts**:
  - **Producer Frequency**: Data is generated every **200ms** (`PRODUCER_INTERVAL_MS`) using `usleep`.
  - **Watchdog Mechanism**: The consumer (Watchdog) uses a **300ms** (`QUEUE_CHECK_TIMEOUT_MS`) timeout via `pthread_cond_timedwait` with `CLOCK_REALTIME` to detect stalls.
  - **Initialization Polling**: The Producer waits up to **10 seconds** (100 retries @ 100ms) for the shared memory segment to be initialized by the Watchdog.

## Build
- **Windows**: Ensure the path to your QNX SDK environment script (e.g., `call D:\QNX_800\qnxsdp-env.bat`) is correctly configured in `build-qnx.bat` before running it.
- **Linux/QNX**: Run `make` directly in a QNX-aware terminal.

### Build System Integration
- **Variables**: The `build-qnx.bat` exports `CFLAGS` and `CXXFLAGS`. The `Makefile` should use `override` or `+=` to ensure these include paths are not lost.
- **Output Directory**: The build system is expected to output binaries to `build/aarch64le-debug/`.
- **Target Architecture**: The current deployment script is hardcoded for `aarch64le` (ARM64 Little Endian).

### Automated Deployment
The `build-qnx.bat` script automatically transfers the binaries to a target device via `scp`:
- **Target IP**: `169.254.149.71`
- **Destination**: `/data/home/root`
- **Note**: Ensure SSH keys are configured or be prepared to enter the password during the build process.

The build produces:
- `SW_Producer`: The data generation process.
- `SW_WDG`: The watchdog/consumer process.

## Run
- **Step 1**: Start the Watchdog first to initialize the shared memory segment.
  ```bash
  ./SW_WDG
  ```
- **Step 2**: Start the Producer in a separate terminal or background.
  ```bash
  ./SW_Producer
  ```

## Shared memory layout
| Component | Type | Description |
| :--- | :--- | :--- |
| `mutex` | `pthread_mutex_t` | Protects the ring buffer indices and count |
| `cond` | `pthread_cond_t` | Signals consumer when data is available |
| `initialized` | `volatile int` | Flag set by Watchdog to signal memory is ready |
| `queue` | `QueueItem[10]` | The actual ring buffer storage |
| `queue_head` | `volatile int` | Current read index |
| `queue_tail` | `volatile int` | Current write index |
| `queue_count`| `volatile int` | Number of items currently in the queue |

## Notes
- **Core Binding**: The application assumes a multi-core system. Ensure `PRODUCER_CORE` and `CONSUMER_CORE` are valid indices for your target hardware.
- **Initialization**: `SW_Producer` will wait for `data->initialized` to become true before starting its production loop.
- **Cleanup**: `SW_WDG` performs a `shm_unlink` before creation to ensure a clean state if a previous instance crashed.

## Troubleshooting
- **Permission Denied**: Ensure the user has rights to `/dev/shmem/`.
- **Sync Issues**: If the producer/consumer hang despite data being sent, verify that the `PTHREAD_PROCESS_SHARED` attribute is correctly applied (see Technical Feedback).
