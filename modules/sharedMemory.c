#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>   //for shared memory
#include "../include/sharedMemory.h"



//Επιστρέφει το id του shared memory
int shared_memory_create(key_t key){
    // 1. Δημιουργία shared memory
    int id = shmget(key, sizeof(SharedMemory), IPC_CREAT | 0600);
    if(id == -1){    //failure
        fprintf(stderr, "Shared memory failed to create.\n");
        exit(EXIT_FAILURE);
    }

    return id;
}


// Get the id of the shared memory
int shared_memory_id(key_t key){
    int id = shmget(key, 0, 0);
    if(id == -1){    //failure
        fprintf(stderr, "Shared memory wasn't found.\n");
        exit(EXIT_FAILURE);
    }
    return id;
}


// Σημείωση: Την καλούν τα start και proc
SharedMemory* shared_memory_at(int id){
    void* pointer = shmat(id, NULL, 0);
    if(pointer == (void*)-1){   //failed to attach
        fprintf(stderr, "Failed to attach the proccess to shared memory.\n");
        exit(EXIT_FAILURE);
    }
    return pointer;
}


void shared_memory_dt(SharedMemory* shmem){
    int result = shmdt(shmem);
    if(result == -1){
        fprintf(stderr, "Process failed to detach from shared memory.\n");
        // exit(EXIT_FAILURE);
    }
}


void shared_memory_destroy(int id){
    shmctl(id, IPC_RMID, 0);
}