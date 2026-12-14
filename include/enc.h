/*
    Hash function: MD5 (OpenSSL/evp.h)
*/
#ifndef ENC_H
#define ENC_H

#include "common.h"
#include "sharedMemory.h"


// Each buffer of enc (range: 0-7)
typedef struct{
    int from_p;
    int to_p;
    int from_channel;
    int to_channel; 
} SingleENCBuffers;


typedef struct{
    SharedMemory* shmem;
    SingleENCBuffers buffers;
    int sem_set_id;
    int enc_number;
}ENC_thread_context;


void hash_md5(MessagePacket* msg_packet, ChecksumType* digest);
int checksum_compare(MessagePacket* msg_packet, ChecksumType* digest);

//ENC Threads
void* from_channel_to_p(void* arg);
void* from_p_to_channel(void* arg); 


void enc(ENC_thread_context context);

#endif