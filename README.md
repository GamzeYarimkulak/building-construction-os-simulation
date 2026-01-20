# Building Construction Simulation

This project simulates the construction of a multi-storey apartment building using POSIX processes, threads, and synchronization primitives. It demonstrates various operating systems concepts including process creation, thread management, mutexes, semaphores, shared memory, and file locking.

## Overview

The simulation models the construction of a 10-floor building with 4 apartments per floor (40 apartments total). Each apartment goes through five construction phases that must be completed in order:

1. Structural construction (foundation, walls, roof)
2. Plumbing work
3. Electrical work (requires engineer approval)
4. Plastering work
5. Painting work

## Operating Systems Concepts Used

- **Processes (fork)**: Each floor is constructed by a separate process, ensuring floors are built sequentially from bottom to top using semaphores for coordination.

- **Threads (pthread)**: Within each floor, multiple apartments are worked on concurrently using threads. Each construction phase spawns threads for all apartments on that floor.

- **Mutexes**: Used to protect shared resources:
  - Crane access (only one apartment can use the crane at a time for structural work)
  - Plumbing resources (only one plumbing team works at a time)
  - Electrical work per floor (apartments on the same floor must do electrical work sequentially)
  - Log file access (thread-safe logging)

- **Semaphores**: 
  - Floor construction ordering (ensures floors are built bottom-up)
  - Engineer approval (2 engineers available to approve electrical work)
  - Material supply (3 teams can work on plastering simultaneously)

- **Shared Memory**: Floor semaphores are allocated in shared memory so child processes can coordinate floor construction order.

- **File Locking**: The log file uses flock to ensure atomic writes when multiple threads log simultaneously.

## Strike System

The simulation includes a random strike mechanism. Workers have a 10% chance of going on strike during any work phase. When a strike occurs:
- Work stops for 2-5 seconds
- All ongoing operations wait for the strike to end
- Strike events are logged

This demonstrates handling of unpredictable events in concurrent systems.

## Building and Running

### Prerequisites

- GCC compiler with pthread support
- POSIX-compliant operating system (Linux, macOS, WSL)

### Compilation

```bash
make
```

This will create the `building_construction` executable.

### Execution

```bash
./building_construction
```

The program will output progress to the console and write detailed logs to `logs/construction_log.txt`.

### Cleanup

```bash
make clean
```

Removes the executable and log files.

## Demo

A demonstration video of the simulation running is available at:

https://youtu.be/8OrQ6Mb-rIM

## Project Structure

```
.
├── src/
│   └── building_construction.c
├── logs/
│   └── sample_log.txt
├── Makefile
└── README.md
```

## How It Works

1. **Foundation**: The main process lays the foundation before any floor construction begins.

2. **Floor Construction**: The main process forks 10 child processes, one per floor. Each child process waits for its turn using a semaphore that ensures sequential floor construction.

3. **Apartment Work**: Within each floor process, work proceeds in phases:
   - All apartments on a floor complete structural work (threads compete for crane access)
   - Then all apartments do plumbing work (sequential due to shared plumbing resources)
   - Then all apartments do electrical work (requires engineer approval, sequential per floor)
   - Then all apartments do plastering (up to 3 concurrent)
   - Finally all apartments are painted (parallel)

4. **Coordination**: Semaphores coordinate floor ordering, engineer availability, and material supply. Mutexes protect shared equipment and ensure thread-safe logging.

## Limitations and Assumptions

- Construction times are fixed (2 seconds for structural, 1 second for other phases) for simplicity
- Strike duration is random (2-5 seconds)
- The simulation assumes unlimited workers except for engineers and material supply teams
- No error recovery mechanisms for process/thread creation failures
- Log file directory must be writable

## Technical Details

The code demonstrates proper synchronization patterns:
- Mutex usage for critical sections
- Semaphore usage for resource counting and signaling
- Proper cleanup of synchronization primitives
- Thread-safe logging with both mutex and file locking
- Process synchronization using wait() to prevent zombie processes
