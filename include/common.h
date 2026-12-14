/*
    MESSAGES  (Και διάφορες global μεταβλητές)
*/
#ifndef COMMON_H
#define COMMON_H


#define TEXT_SIZE 256
#define CHECKSUM_SIZE 16   //according to MD5 
#define NUMBER_OF_BUFFERS 8    //@attention: να το βάλω μήπως στο sharedMemory.h εφόσον εκείνο αφορά?

#define SEM_KEY 0x1111  // IPC Semaphores set
#define PROC_SEM_KEY 0x2222   // Semaphores που χρησιμοποιεί μόνο η PROC 
#define SHARED_MEMORY_KEY 0x3333   //shared memory


//ENC Buffers Names, each assigned to a number 0-7
enum { P1_ENC1, ENC1_P1, CHANNEL_ENC1, ENC1_CHANNEL, P2_ENC2, ENC2_P2, CHANNEL_ENC2, ENC2_CHANNEL };

//Message Types
typedef enum { ACK, NACK, DATA, TERM } messageType;

typedef char Message;

typedef unsigned char ChecksumType;


typedef struct{
    messageType type;
    Message text[TEXT_SIZE];
    ChecksumType checksum[CHECKSUM_SIZE];
}MessagePacket;



#endif