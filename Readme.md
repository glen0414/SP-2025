# NTU CSIE: Systems Programming (SP) - Complete Course Projects

This repository contains my full implementations for the Systems Programming course at NTU (Spring 2025). The projects systematically explore Linux system architecture, inter-process communication, and concurrent programming.

## 🚀 Course Assignments Overview

### HW1: CSIENOTE (File Systems & I/O)
- Developed a structured note-taking system utilizing Linux system calls for file manipulation.
- Implemented efficient record retrieval and text-based data management using Standard C.

### HW2: Process Lifecycle & IPC
- Explored process creation and synchronization using `fork()`, `exec()`, and `wait()`.
- Implemented IPC mechanisms to facilitate robust communication and data transfer between parent and child processes efficiently.

### HW3: User-Level Thread Library (Context Switching)
- Designed a multitasking environment by simulating threads at the user level.
- Leveraged `setjmp` and `longjmp` for manual **Context Switching** and CPU state preservation.
- Architected a non-preemptive scheduler with **Ready** and **Waiting** queues to handle thread synchronization (`thread_join`).

### HW4: High-Performance Multithreading & Shared Memory
- Engineered a low-latency **Publisher-Subscriber system** utilizing **POSIX Shared Memory** for zero-copy data exchange.
- Optimized data integrity verification through multi-threaded **Merkle Tree** computations.
- Focused on minimizing synchronization overhead and maximizing throughput in high-concurrency environments.

## 🛠 Tech Stack & Tools
- **Language:** C (C11 Standard)
- **Platform:** Ubuntu Linux
- **Key Concepts:** System Calls, IPC, POSIX Threads, Shared Memory, Context Switching, Multitasking.
