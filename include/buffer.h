/*
    ΛΕΙΤΟΥΡΓΙΕΣ ΤΟΥ BUFFER (READER/WRITER)
*/
#ifndef BUFFER_H
#define BUFFER_H


#include "sharedMemory.h"
#include "common.h"


// HELPER FUNCTION
// Get the empty/full semaphore of a b buffer
int sem_ef_get(int buffer_number, int ef);   //0 for empty semaphore, 1 for full semaphore


//From empty->full
void writer(SharedMemory* shmem, int sem_set_id, int buffer_number, MessagePacket* msg);

//From full->empty
void reader(SharedMemory* shmem, int sem_set_id, int buffer_number, MessagePacket* msg);

#endif