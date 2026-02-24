# Short Text Message Exchange via Shared Memory (System V IPC)

Implement a set of programs that enable the exchange of short text messages using **shared memory**, synchronized with **System V IPC semaphores**.  
The shared memory is used by processes as an **array of structures** containing two fields: the **process PID** and a **fixed-size text message**.

## Writer program: `producer [k] message`

* creates or gains access to IPC objects (shared memory segment and semaphores) and initializes them,
* writes the process PID and the message to **row `k`** of the shared memory array  
  *(or to the first free row when invoked without `k`).*

## Reader program: `consumer [k]`

* gains access to the IPC objects,
* reads and removes data from the specified **row `k`** of the shared memory array and prints it to `stdout`  
  *(or, when invoked without argument `k`, sequentially reads all rows and prints them to `stdout` **without deleting** the data).*

## Synchronization requirements

Implement a correct synchronization scheme for accessing the critical section for both operations and demonstrate its correctness.

---
# Polecenia Make
### Build programs
```sh
make all
```
### Run tests
```sh
make test
```
### Clean executables
```sh
make clean
```
