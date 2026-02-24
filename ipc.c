#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "ipc.h"

static key_t make_key(void) {
    int fd_exists = open(FTOK_PATH, O_CREAT|O_RDWR, 0666);
    if (fd_exists >= 0) close(fd_exists);

    key_t k = ftok(FTOK_PATH, FTOK_PROJ);
    if (k == -1) { 
        perror("ftok"); 
        exit(1); 
    }
    return k;
}

ipc_ctx_t ipc_init_or_get(void) {
    ipc_ctx_t ctx = {0};
    key_t key = make_key();

    bool created = false;
    ctx.sem_id = semget(key, NUM_SEMAPHORES, IPC_CREAT | IPC_EXCL | 0666);
    if (ctx.sem_id == -1) {
        if (errno != EEXIST) { 
            perror("semget");
            exit(1);
        }
        
        ctx.sem_id = semget(key, NUM_SEMAPHORES, 0666);
        if (ctx.sem_id == -1) { 
            perror("semget existing");
            exit(1);
        }
    } else {
        created = true;
        union semun su;
        unsigned short vals[NUM_SEMAPHORES] = {1};
        su.array = vals;
        if (semctl(ctx.sem_id, 0, SETALL, su) == -1) { 
            perror("semctl SETALL"); 
            exit(1); 
        }
    }

    ctx.shm_id = shmget(key, sizeof(shm_layout_t), IPC_CREAT | 0666);
    if (ctx.shm_id == -1) { 
        perror("shmget"); 
        exit(1); 
    }

    ctx.shm = (shm_layout_t*) shmat(ctx.shm_id, NULL, 0);
    if (ctx.shm == (void*)-1) { 
        perror("shmat"); 
        exit(1); 
    }

    if (created) {
        ctx.shm->max_slots = MAX_SLOTS;
        ctx.shm->next_hint = 0;
        for (int i=0; i<MAX_SLOTS; ++i) {
            ctx.shm->slots[i].pid = 0;
            ctx.shm->slots[i].used = 0;
            ctx.shm->slots[i].msg[0] = '\0';
        }
    }

    return ctx;
}

void ipc_detach(ipc_ctx_t *ctx) {
    if (!ctx || !ctx->shm) return;
    if (shmdt(ctx->shm) == -1) perror("shmdt");
    ctx->shm = NULL;
}

void sem_down(int sem_id, unsigned short semnum) {
    struct sembuf op = { 
        .sem_num = semnum, 
        .sem_op = -1, 
        .sem_flg = 0 
    };

    if (semop(sem_id, &op, 1) == -1) { 
        perror("semop down"); 
        exit(1); 
    }
}

void sem_up(int sem_id, unsigned short semnum) {
    struct sembuf op = { 
        .sem_num = semnum, 
        .sem_op = +1, 
        .sem_flg = 0 
    };
    if (semop(sem_id, &op, 1) == -1) { 
        perror("semop up"); 
        exit(1); 
    }
}