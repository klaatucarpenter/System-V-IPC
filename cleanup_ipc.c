#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include "ipc.h"

int main(void){
    int fd_exists = open(FTOK_PATH, O_CREAT|O_RDWR, 0666);
    if (fd_exists >= 0) close(fd_exists);

    key_t key = ftok(FTOK_PATH, FTOK_PROJ);
    if (key == -1) {
        perror("ftok");
        return 1; 
    }

    int semid = semget(key, 0, 0666);
    if (semid != -1) {
        if (semctl(semid, 0, IPC_RMID) == -1) perror("semctl IPC_RMID");
    }
    int shmid = shmget(key, 0, 0666);
    if (shmid != -1) {
        if (shmctl(shmid, IPC_RMID, NULL) == -1) perror("shmctl IPC_RMID");
    }
    return 0;
}
