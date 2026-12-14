#ifndef CHANNEL_H
#define CHANNEL_H

#include "common.h"
#include "sharedMemory.h"


typedef struct{
    SharedMemory* shmem;
    int sem_set_id;
    int from_enc;
    int to_enc;
    unsigned int seed;
} CHAN_Context;


void* chan_thread(void* arg);

void chan(SharedMemory* shmem, int sem_set_id);





#endif