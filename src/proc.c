#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include "../include/common.h"
#include "../include/semaph.h"
#include "../include/sharedMemory.h"
#include "../include/buffer.h"


typedef struct{
    SharedMemory* shmem;
    int sem_set_id;   //IPC sem set
    int proc_sem_set_id;    //PROC sem set
    int to_enc;   //which ENC will receive the sent message from P
    int from_enc;   //which ENC sends the message
    int reply_sem;   //0 for P1, 1 for P2 (proc_number -1)
    messageType reply;    //for proc_receives
    int proc_number;   //which P
} PROC_Context;



/* Threads */
// 1. User input
void* user_input(void* arg){
    PROC_Context* context = (PROC_Context*)arg;
    MessagePacket msg_packet = {0};
    Message input_msg[TEXT_SIZE];
    char* input_result;
    int isData;
    int isDelivered;   //μεταδόθηκε επιτυχώς μετά τις n προσπάθειες; 

    while(1){
        input_result = fgets(input_msg, TEXT_SIZE, stdin);     //fgets: we don't want '\n'
        if(input_result == NULL){   //if fgets doesn't read anything, treat as TERM
            msg_packet.type = TERM;
            writer(context->shmem, context->sem_set_id, context->to_enc, &msg_packet);
            printf("P%d terminates due to Ctrl + D.\n", context->proc_number);
            exit(EXIT_SUCCESS);
        }
        input_msg[strcspn(input_msg, "\n")] = '\0';   //Αφαίρεση του newline
        isData = strcmp(input_msg, "TERM");

        switch(isData){
            case 0:   //TERM (user typed TERM)
                msg_packet.type = TERM;
                writer(context->shmem, context->sem_set_id, context->to_enc, &msg_packet);
                printf("P%d terminates from TERM user signal.\n", context->proc_number);
                exit(EXIT_SUCCESS); 
            default:   //DATA
                // 1. Προετοιμασία του πακέτου μηνύματος
                msg_packet.type = DATA;
                strcpy(msg_packet.text, input_msg);
                isDelivered = 0;   //δεν έχει μεταδοθεί ακόμα

                // 2. Λειτουργία Μετάδοσης / Επαναμετάδοσης
                for(int i = 0; i < context->shmem->n; i++){
                    // i) Μετάδοση
                    writer(context->shmem, context->sem_set_id, context->to_enc, &msg_packet);
                    sem_down(context->proc_sem_set_id, context->reply_sem);

                    // ii) Επαναμετάδοση
                    if(context->reply == NACK){
                        continue;
                    }
                    else{
                        isDelivered = 1;
                        break;
                    }
                }

                if(!isDelivered){
                    printf("Message not delivered after %d attempts.\n", context->shmem->n);
                }
                break;
        }
    }

    return NULL;
}


// 2. PROC receives a message
void* proc_receives(void* arg){
    PROC_Context* context = (PROC_Context*)arg;
    MessagePacket msg_packet;

    while(1){
        reader(context->shmem, context->sem_set_id, context->from_enc, &msg_packet);   //read from ENC
        
        switch(msg_packet.type){
            case DATA:
                printf("[P%d sent] %s\n", (context->proc_number == 1)? 2:1, msg_packet.text);
                fflush(stdout);   //καθαρισμός stdout
                break;
            
            case TERM:
                printf("P%d terminates.\n", context->proc_number);
                fflush(stdout);    //καθαρισμός stdout
                _exit(EXIT_SUCCESS);

            case ACK:   // ACK|NACK
                context->reply = msg_packet.type;   //ACK|NACK κάντο απάντηση για thread εισόδου (χρήσιμο για επαναμετάδοση με NACKs)
                sem_up(context->proc_sem_set_id, context->reply_sem);
                break;
            case NACK:
                context->reply = msg_packet.type;   //ACK|NACK κάντο απάντηση για thread εισόδου (χρήσιμο για επαναμετάδοση με NACKs)
                sem_up(context->proc_sem_set_id, context->reply_sem);
                break;
        }
    }
    return NULL;
}



int main(int argc, char* argv[]){
    /*
        Σαν όρισμα η ./proc παίρνει 1 ή 2 ανάλογα με το ποια P είναι
    */
    // Check 1: 2 ορίσματα (όνομα + 1ο όρισμα)
    if(argc != 2){
        fprintf(stderr, "Invalid usage of ./proc\nUsage: ./proc <1 or 2>\n");
        exit(EXIT_FAILURE);
    }

    int proc_number = atoi(argv[1]);   //convert 1st argument as integer

    // Check 2: proc_number must be either 1 or 2 
    if(proc_number != 1 && proc_number != 2){
        fprintf(stderr, "Invalid number of proc. Must be either 1 or 2.\n");
        exit(EXIT_FAILURE);
    }


    // 1. Σύνδεση με το IPC (με τα κλειδιά SHEM_KEY, SHARED_MEMORY_KEY)
    // i) Semaphore set
    int sem_set_id = sem_set_get(SEM_KEY);
    int proc_sem_set_id = sem_set_get(PROC_SEM_KEY);

    // ii) Shared Memory
    int shmem_id = shared_memory_id(SHARED_MEMORY_KEY);
    SharedMemory* shmem = shared_memory_at(shmem_id);


    // 2. Αρχικοποίηση PROC Context 
    // Επιλογή ENCs
    int from_enc, to_enc;
    if(proc_number == 1){   //for P1
        from_enc = ENC1_P1;
        to_enc = P1_ENC1;
    }
    else{    //for P2
        from_enc = ENC2_P2;
        to_enc = P2_ENC2;
    }

    PROC_Context context = {
        .shmem = shmem,
        .sem_set_id = sem_set_id,
        .proc_sem_set_id = proc_sem_set_id,
        .to_enc = to_enc,
        .from_enc = from_enc,
        .reply_sem = proc_number -1,
        .proc_number = proc_number
    };


    // 3. Δημιουργία threads (input και receive)
    // i) Εισόδου από τον χρήστη (input)
    pthread_t thread1;
    int thread1_result = pthread_create(&thread1, NULL, &user_input, &context);
    if(thread1_result != 0){
        fprintf(stderr, "PROC: User input thread failed to be created.\n");
        exit(EXIT_FAILURE);
    }

    // ii) Receiver από ENCx
    pthread_t thread2;
    int thread2_result = pthread_create(&thread2, NULL, &proc_receives, &context);
    if(thread2_result != 0){
        fprintf(stderr, "PROC: P receives thread failed to be created.\n");
        exit(EXIT_FAILURE);
    }


    // 4. Thread joins
    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);


    // 5. Ολοκλήρωση λειτουργίας proc
    shared_memory_dt(shmem);

    return 0;
}