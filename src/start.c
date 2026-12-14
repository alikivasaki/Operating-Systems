#include <stdio.h>
#include <stdlib.h>
#include <string.h>    //debug purposes

#include <sys/types.h>   //ppid
#include <unistd.h>    //fork()
#include <sys/wait.h>    //wait()
 
#include "../include/common.h"
#include "../include/semaph.h"
#include "../include/sharedMemory.h"
#include "../include/buffer.h"
#include "../include/enc.h"
#include "../include/channel.h"


/*
    Helper functions for start
*/
void ipc_clear(SharedMemory* shmem, int sem_set_id, int proc_sem_set_id, int shmem_id){
    if(shmem != NULL){
        shared_memory_dt(shmem);
    }
    shared_memory_destroy(shmem_id);
    sem_set_destroy(sem_set_id);   //IPC sem set destroy
    sem_set_destroy(proc_sem_set_id);
}



int main(int argc, char* argv[]){
    /*  
        ΕΙΣΟΔΟΣ (έλεγχος ορισμάτων)
        Το σύστημα εκκινείται ως: ./start -p <πιθανότητα> -n <προσπάθειες>
            - Check 1: Το πρόγραμμα πρέπει να παίρνει 5 ορίσματα (-p, -n included)
            Ορίσματα: argv: [0: start, 1: -p, 2: <πιθανότητα>, 3: -n, 4: <προσπάθειες>] => argc == 5
            - Check 2: 0 <= p <= 1
            - Check 3: N > 0 και ακέραιος 
    */ 
    // Check 1: 5 arguments 
    if(argc != 5){
        fprintf(stderr, "Incorrect use of ./start. \nUsage: ./start -p <probability> -n <attempts>\nwhere 0 <= p <= 1.\n");
        exit(EXIT_FAILURE);   //FAILURE 
    }

    // Μετατροπή p και n από char* (strings) σε αριθμούς
    double p = atof(argv[2]);   //χρησιμοποιούμε atof εφόσον το εύρος p είναι [0, 1] και δεν χρειάζονται longs
    int n = atoi(argv[4]);   // Σχεδιαστική επιλογή 1: για την ώρα θεωρώ ότι το n δεν είναι μεγάλος αριθμός
                             // Σχεδιαστική επιλογή 2: δεν υπάρχει περαιτέρω έλεγχος για το αν δόθηκε ακέραιος κι απλά το όποιο δεκαδικό μέρος αγνοείται


    // /* DEBUG */
    // printf("-- Debug console --\np: %lf\nn: %d\n", p, n);


    // Check 2: p εκτός [0,1] 
    if(p < 0.000000 || p > 1.000000){
        fprintf(stderr, "Probability (p) must be in the range of [0, 1].\n");
        exit(EXIT_FAILURE);    //FAILURE
    }

    // Check 3: n <= 0
    if(n <= 0){
        fprintf(stderr, "Number of attempts (n) must be positive.\n");
        exit(EXIT_FAILURE);   //FAILURE
    }
    
    
    // 1. Create the semaphore set
    int sem_set_id = sem_create(SEM_KEY, NUMBER_OF_SEMS);   // IPC semaphore set 
    int proc_sem_set_id = sem_create(PROC_SEM_KEY, NUMBER_OF_SEMS_PROC);    // PROC semaphore set
        

    // 2. Create shared memory
    int shmem_id = shared_memory_create(SHARED_MEMORY_KEY);


    // 3. Attach to shared memory
    SharedMemory* shmem = shared_memory_at(shmem_id);
    
    //DEBUG PURPOSE
    // MessagePacket packet;
    // strncpy(packet.text, "Friday", TEXT_SIZE);
    // packet.type = DATA;   //carrying data


    // 4. Initialize the fields of shared memory
    shmem->n = n;
    shmem->p = p; 


    // 5. Create child processes (ENC1, ENC2, CHAN)
    ENC_thread_context enc1_context = {0};
    pid_t enc1 = fork();
    switch(enc1){
        case -1:
            perror("fork");
            ipc_clear(shmem, sem_set_id, proc_sem_set_id, shmem_id);
            exit(EXIT_FAILURE);
        
        case 0:   //I am the child
            // 1. Initialize the context
            enc1_context.shmem = shmem;
            enc1_context.sem_set_id = sem_set_id;
            enc1_context.enc_number = 1;   //it is the ENC1

            enc(enc1_context);
            exit(EXIT_SUCCESS);

        default:   //I am the parent
            break;
    }


    ENC_thread_context enc2_context = {0};
    pid_t enc2 = fork();
    switch(enc2){
        case -1:
            perror("fork");
            ipc_clear(shmem, sem_set_id, proc_sem_set_id, shmem_id);
            exit(EXIT_FAILURE);
        
        case 0:   //I am the child
            // 1. Initialize the context
            enc2_context.shmem = shmem;
            enc2_context.sem_set_id = sem_set_id;
            enc2_context.enc_number = 2;  //it is the ENC2

            enc(enc2_context);
            exit(EXIT_SUCCESS);
            
        default:   //I am the parent
            break;
    }


    pid_t channel = fork();
    switch(channel){
        case -1:
            perror("fork");
            ipc_clear(shmem, sem_set_id, proc_sem_set_id, shmem_id);
            exit(EXIT_FAILURE);
        
        case 0:   //I am the child
            chan(shmem, sem_set_id);
            exit(EXIT_SUCCESS);         

        default:   //I am the parent
            break;
    }

    // MessagePacket received_msg;   //DEBUG PURPOSE

    // //DEBUG PURPOSE
    // reader(shmem, sem_set_id, 0, &received_msg);
    // printf("Message: %s\n", received_msg.text);


    // 6. Wait for the process results 
    // Can also be replaces with just wait(NULL);
    waitpid(enc1, NULL, 0);
    waitpid(enc2, NULL, 0);
    waitpid(channel, NULL, 0);


    // 7. Clear all Inter-Process Communication (IPC)
    ipc_clear(shmem, sem_set_id, proc_sem_set_id, shmem_id);
    return 0;
}