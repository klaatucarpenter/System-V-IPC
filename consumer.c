#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ipc.h"

static void usage(const char *prog){
    fprintf(stderr, "Usage: %s [k]\n", prog);
}

int main(int argc, char **argv) {
    bool have_k = false; 
    int k = -1;
    if (argc >= 2) {
        char *end = NULL; 
        long val = strtol(argv[1], &end, 10);
        if (*end == '\0') { 
            have_k = true; 
            k = (int)val; 
        }
        else { 
            usage(argv[0]); 
            return 1; 
        }
    }

    ipc_ctx_t ctx = ipc_init_or_get();

    if (have_k) {
        if (k < 0 || k >= ctx.shm->max_slots) {
            fprintf(stderr, "Wrong index k=%d (range 0..%d).\n", k, ctx.shm->max_slots-1);
            ipc_detach(&ctx); 
            return 2;
        }
        for (;;) {
            sem_down(ctx.sem_id, SEM_MUTEX);
            if (ctx.shm->slots[k].used) {
                printf("[k=%d] PID=%d MSG=\"%s\"\n", k, (int)ctx.shm->slots[k].pid, ctx.shm->slots[k].msg);
                ctx.shm->slots[k].used = 0;
                ctx.shm->slots[k].pid = 0;
                ctx.shm->slots[k].msg[0] = '\0';
                sem_up(ctx.sem_id, SEM_MUTEX);
                break;
            }
            sem_up(ctx.sem_id, SEM_MUTEX);
            usleep(1000 * 50);
        }
    } else {
        sem_down(ctx.sem_id, SEM_MUTEX);
        int printed = 0;
        for (int i = 0; i < ctx.shm->max_slots; i++) {
            if (ctx.shm->slots[i].used) {
                printf("[k=%d] PID=%d MSG=\"%s\"\n", i, (int)ctx.shm->slots[i].pid, ctx.shm->slots[i].msg);
                printed++;
            }
        }
        sem_up(ctx.sem_id, SEM_MUTEX);
        if (!printed) fprintf(stderr, "No data to display.\n");
    }

    ipc_detach(&ctx);
    return 0;
}