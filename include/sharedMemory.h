/*
    Για τη Shared memory (8 buffers, 2 semaphores ο καθένας)
*/
#ifndef SHAREDMEMORY_H
#define SHAREDMEMORY_H

#include <sys/types.h>
#include "common.h"


typedef struct{
    MessagePacket buffer[NUMBER_OF_BUFFERS];   //8 buffers for all the system
    int n;   //όρισμα 1 της start.c
    double p;   //όρισμα 2 της start.c
}SharedMemory;



int shared_memory_create(key_t key);
int shared_memory_id(key_t key);
SharedMemory* shared_memory_at(int id);   //attach a proccess from shared memory
void shared_memory_dt(SharedMemory* shmem);   //detach a proccess from shared memory 
void shared_memory_destroy(int id);

#endif