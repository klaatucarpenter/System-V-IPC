#ifndef IPC_H
#define IPC_H

#include "common.h"

#define FTOK_PATH "/tmp/ipc_producer_consumer_example"
#define FTOK_PROJ  'M'

typedef struct {
    int shm_id;  
    int sem_id;  
    shm_layout_t *shm; 
} ipc_ctx_t;

ipc_ctx_t ipc_init_or_get(void);
void ipc_detach(ipc_ctx_t *ctx);
void sem_down(int sem_id, unsigned short semnum);
void sem_up(int sem_id, unsigned short semnum);

#endif