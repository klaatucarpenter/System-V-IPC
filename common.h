#ifndef COMMON_H
#define COMMON_H

#include <sys/types.h>

#define MAX_SLOTS 16
#define MSG_SIZE  128

#define SEM_MUTEX  0    //mutual exclusion
#define NUM_SEMAPHORES 1


typedef struct {
    pid_t pid;
    int   used;           // 0 – free, 1 – used
    char  msg[MSG_SIZE];
} slot_t;

typedef struct {
    int max_slots;        
    int next_hint;        
    slot_t slots[MAX_SLOTS];
} shm_layout_t;

#endif