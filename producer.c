#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "ipc.h"

static void usage(const char *prog){
    fprintf(stderr, "Usage: %s [k] message\n", prog);
}

int main(int argc, char **argv) {
    if (argc < 2) { 
        usage(argv[0]); 
        return 1; 
    }

    bool have_k = false;
    int k = -1;
    const char *msg = NULL;
    char buf[MSG_SIZE];

    if (argc >= 3) {
        char *end = NULL;
        long val = strtol(argv[1], &end, 10);
        if (*end=='\0') { 
            have_k = true; 
            k = (int)val; 
        }
    }

    if (have_k) {
        buf[0]='\0';
        for (int i = 2; i < argc; i++) {
            if ((int)strlen(buf) + (int)strlen(argv[i]) + 2 >= MSG_SIZE) break;
            if (i > 2) strcat(buf, " ");
            strcat(buf, argv[i]);
        }
        msg = buf;
    } else {
        buf[0]='\0';
        for (int i = 1; i < argc; i++) {
            // +1 for space, +1 for '\0'
            if ((int)strlen(buf) + (int)strlen(argv[i]) + 2 >= MSG_SIZE) break;
            if (i>1) strcat(buf, " ");
            strcat(buf, argv[i]);
        }
        msg = buf;
    }

    if (!msg || msg[0]=='\0') { 
        fprintf(stderr, "Empty message.\n"); 
        return 1; 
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
            if (!ctx.shm->slots[k].used) {
                ctx.shm->slots[k].pid = getpid();
                ctx.shm->slots[k].used = 1;
                snprintf(ctx.shm->slots[k].msg, MSG_SIZE, "%s", msg);
                sem_up(ctx.sem_id, SEM_MUTEX);
                break;
            }
            sem_up(ctx.sem_id, SEM_MUTEX);
            usleep(1000 * 50); // 50 ms
        }
        printf("Written to slot k=%d.\n", k);
    } else {
        sem_down(ctx.sem_id, SEM_MUTEX);
        int placed = -1;
        int start = ctx.shm->next_hint % ctx.shm->max_slots;
        for (int i = 0; i < ctx.shm->max_slots; i++) {
            int idx = (start + i) % ctx.shm->max_slots;
            if (!ctx.shm->slots[idx].used) {
                ctx.shm->slots[idx].pid = getpid();
                ctx.shm->slots[idx].used = 1;
                snprintf(ctx.shm->slots[idx].msg, MSG_SIZE, "%s", msg);
                ctx.shm->next_hint = (idx + 1) % ctx.shm->max_slots;
                placed = idx;
                break;
            }
        }
        sem_up(ctx.sem_id, SEM_MUTEX);
        if (placed >= 0) printf("Written to first free slot: k=%d.\n", placed);
        else fprintf(stderr, "Error: SPACES > 0, but no free slot found.\n");
    }

    ipc_detach(&ctx);
    return 0;
}