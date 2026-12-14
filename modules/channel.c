#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>    //for getpid
#include <time.h>    //for time
#include <string.h>


#include "../include/channel.h"
#include "../include/buffer.h"


void* chan_thread(void* arg){
    CHAN_Context* context = (CHAN_Context*)arg;
    MessagePacket msg_packet;
    int text_length;   //χρησιμοποιείται για την αλλοίωση στον τύπο DATA
    double random_number;    //χρησιμοποιείται για την αλλοίωση στον τύπο DATA
    char new_char;

    while(1){
        reader(context->shmem, context->sem_set_id, context->from_enc, &msg_packet);

        switch(msg_packet.type){
            case ACK:
                writer(context->shmem, context->sem_set_id, context->to_enc, &msg_packet);
                break;

            case NACK:
                writer(context->shmem, context->sem_set_id, context->to_enc, &msg_packet);
                break;  

            case TERM:
                writer(context->shmem, context->sem_set_id, context->to_enc, &msg_packet);
                exit(EXIT_SUCCESS);

            case DATA:
                // A. Αλλοίωση text
                text_length = strlen(msg_packet.text);
                for(int i = 0; i < text_length; i++){
                    random_number = rand_r(&context->seed) / (RAND_MAX + 1.0);   //generate a random number (χρησιμοποιείται seed για να είναι όσο πιο τυχαίο γίνεται)
                    
                    // Αν random_number < p, αλλοίωσε 
                    if(random_number < context->shmem->p){
                        new_char = 32 + rand_r(&context->seed)% 95;
                        if(new_char == msg_packet.text[i]){
                            new_char++;
                        }
                        msg_packet.text[i] = new_char;
                    }
                }

                // B. Αλλοίωση checksum
                for(int i = 0; i < CHECKSUM_SIZE; i++){
                    random_number = rand_r(&context->seed) / (RAND_MAX + 1.0);

                    // Αν random_number < p, αλλοίωσε 
                    if(random_number < context->shmem->p){
                        ChecksumType new_byte = rand_r(&context->seed) % 256;
                        if(new_byte == msg_packet.checksum[i]){
                            new_byte++;    //next char
                        }
                        msg_packet.checksum[i] = new_byte;
                    }
                }

                writer(context->shmem, context->sem_set_id, context->to_enc, &msg_packet);
                break;
        }
    }
    return NULL;
}




void chan(SharedMemory* shmem, int sem_set_id){
    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)getpid();
    
    // 1. Δημιουργία context για κάθε παραλήπτη
    CHAN_Context to_enc2 = {
        .shmem = shmem,
        .sem_set_id = sem_set_id,
        .from_enc = ENC1_CHANNEL,
        .to_enc = CHANNEL_ENC2,
        .seed = seed
    };

    CHAN_Context to_enc1 = {
        .shmem = shmem,
        .sem_set_id = sem_set_id,
        .from_enc = ENC2_CHANNEL,
        .to_enc = CHANNEL_ENC1,
        .seed = seed + 1    //διαφορετικό από το προηγούμενο context
    };


    // 2. Δημιουργία threads
    // Thread 1: ENC1->CHANNEL->ENC2
    pthread_t thread1;
    int thread1_result = pthread_create(&thread1, NULL, &chan_thread, &to_enc2);
    if(thread1_result != 0){
        fprintf(stderr, "CHAN thread ENC1->CHAN->ENC2 failed to be created.\n");
        exit(EXIT_FAILURE);
    }

    // Thread 2: ENC2->CHANNEL->ENC1
    pthread_t thread2;
    int thread2_result = pthread_create(&thread2, NULL, &chan_thread, &to_enc1);
    if(thread2_result != 0){
        fprintf(stderr, "CHAN thread ENC2->CHAN->ENC1 failed to be created.\n");
        exit(EXIT_FAILURE);
    }    

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
}