#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>
#include <pthread.h>

#include "../include/common.h"
#include "../include/buffer.h"
#include "../include/enc.h"


//Buffers for which enc?
SingleENCBuffers ENCBuffers[2] = {
    //Buffers for ENC1
    {
        .from_p = P1_ENC1,
        .to_p = ENC1_P1,
        .from_channel = CHANNEL_ENC1,
        .to_channel = ENC1_CHANNEL
    },
    //Buffers for ENC2
    {
        .from_p = P2_ENC2,
        .to_p = ENC2_P2,
        .from_channel = CHANNEL_ENC2,
        .to_channel = ENC2_CHANNEL
    }
};


void hash_md5(MessagePacket* msg_packet, ChecksumType* digest){
    // Hash function arguments
    size_t count = strlen(msg_packet->text);
    unsigned int size;
    
    // Hash
    int hash_result = EVP_Digest(msg_packet->text, count, digest, &size, EVP_md5(), NULL);
    if(hash_result != 1){
        fprintf(stderr, "MD5 hash function failed.\n");
        exit(EXIT_FAILURE);
    }
}


int checksum_compare(MessagePacket* msg_packet, ChecksumType* digest){
    return !memcmp(msg_packet->checksum, digest, CHECKSUM_SIZE);    //! because we want 1 for match, 0 for mismatch
}


/*
    ENC Threads
*/
//Thread 1
void* from_channel_to_p(void* arg){
    ENC_thread_context* context = (ENC_thread_context*) arg;
    MessagePacket msg_packet;
    MessagePacket forward = {0};    //δημιουργία forward και καθαρισμός σκουπιδιών
    ChecksumType digest[CHECKSUM_SIZE];
    int is_compared;
    
    while(1){
        // 1. Take the message from the channel
        reader(context->shmem, context->sem_set_id, context->buffers.from_channel, &msg_packet);

        // 2. Check message type
        switch(msg_packet.type){
            case ACK:  //Απευθείας προώθηση ACK στο επόμενο κανάλι (προς P)
                writer(context->shmem, context->sem_set_id, context->buffers.to_p, &msg_packet);
                break;
            
            case NACK:  //Απευθείας προώθηση NACK στο επόμενο κανάλι (προς P)
                writer(context->shmem, context->sem_set_id, context->buffers.to_p, &msg_packet);
                break;
            
            case TERM:  //Απευθείας προώθηση TERM στο επόμενο κανάλι (προς P)
                writer(context->shmem, context->sem_set_id, context->buffers.to_p, &msg_packet);
                exit(EXIT_SUCCESS);
            
            case DATA:    
                hash_md5(&msg_packet, digest);    
                is_compared = checksum_compare(&msg_packet, digest);
                
                if(is_compared){   //Αν δεν αλλοιώθηκε, προώθησε κανονικά το μήνυμα στο p
                    memset(msg_packet.checksum, 0, CHECKSUM_SIZE);     //με βάση την εκφώνηση: Αφαίρεση checksum
                    writer(context->shmem, context->sem_set_id, context->buffers.to_p, &msg_packet);
                }
                // Το forward πακέτο δεν χρειάζεται τα άλλα πεδία, μόνο το σήμα ACK|NACK
                forward.type = (is_compared)? ACK:NACK;    // ACK|NACK selection
                
                writer(context->shmem, context->sem_set_id, context->buffers.to_channel, &forward);
            } 
    }

    return NULL;
}



//Thread 2
void* from_p_to_channel(void* arg){
    ENC_thread_context* context = (ENC_thread_context*)arg;
    MessagePacket msg_packet;
    ChecksumType digest[CHECKSUM_SIZE];

    while(1){
        reader(context->shmem, context->sem_set_id, context->buffers.from_p, &msg_packet);   //listen P_ENC buffer
        
        switch(msg_packet.type){
            case TERM:
                writer(context->shmem, context->sem_set_id, context->buffers.to_channel, &msg_packet);    //προώθησέ το στο channel
                exit(EXIT_SUCCESS);

            case DATA:
                /*Κάνει μονο μια δουλειά: δημιουργεί checksum*/
                hash_md5(&msg_packet, digest);
                memcpy(msg_packet.checksum, digest, CHECKSUM_SIZE);
                writer(context->shmem, context->sem_set_id, context->buffers.to_channel, &msg_packet);
                break;
                
            default:   //ACK|NACK -> για το warning της -Wextra/-Wall
                fprintf(stderr, "Invalid message type in thread 2 of enc.\n");
                exit(EXIT_FAILURE);
        }
    }   
    return NULL;
}





// ENC
void enc(ENC_thread_context context){
    //Ακραία περίπτωση: enc_number out of boundaries (πρέπει να είναι 1 ή 2)
    if(context.enc_number != 1 && context.enc_number != 2){
        fprintf(stderr, "ENC number out of boundaries. Must be either 1 or 2.\n");
        exit(EXIT_FAILURE);
    }

    context.buffers = ENCBuffers[context.enc_number - 1];   //access τα buffers του ENC1/ENC2
    
    // 1. Thread 1: from channel to p
    pthread_t thread1;   //from_channel_to_p thread
    int thread1_result = pthread_create(&thread1, NULL, &from_channel_to_p, &context);
    if(thread1_result != 0){
        fprintf(stderr, "ENC%d from channel to P%d failed to be created.\n", context.enc_number, context.enc_number);
        exit(EXIT_FAILURE);
    }

    // 2. Thread 2: from p to channel (to be built)
    pthread_t thread2;
    int thread2_result = pthread_create(&thread2, NULL, &from_p_to_channel, &context); 
    if(thread2_result != 0){
        fprintf(stderr, "ENC%d from P%d to channel failed to be created.\n", context.enc_number, context.enc_number);
        exit(EXIT_FAILURE);
    }

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
}




