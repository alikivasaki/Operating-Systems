/*
    ------------- FROM semop MANUAL ---------------
    - Each semaphore (System V semaphore set):

           unsigned short  semval;    // semaphore value 
           unsigned short  semzcnt;   // waiting for zero 
           unsigned short  semncnt;   // waiting for increase 
           pid_t           sempid;    // PID of process that last
                                       modified the semaphore value 

    - struct sembuf:
        unsigned short sem_num;      // semaphore number 
           short          sem_op;    // semaphore operation 
           short          sem_flg;   // operation flags 
*/
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/ipc.h>    // ορίζει το σύστημα ICP (semaphores, shared memory, message queues)
#include <sys/sem.h>    // βασικές λειτουργίες σημαφόρων

#include "../include/semaph.h"


//This union is defined for semctl
union sem_u{
    unsigned short *array;   //for all semaphores in SETALL/GETALL
};


// This function is modified to work for both sem sets (IPC/PROC)
// Warning: This function wouldn't work properly if NUMBER_OF_SEMS == NUMBER_OF_SEMS_PROC
int sem_create(key_t key, int sem_number){
    semUnion semHandle;
    unsigned short values[sem_number];
    int result_semctl;

    // 1. Create a set of semaphores in the kernel
    int id = semget(key, sem_number, IPC_CREAT | 0600);

    // Successful creation of set?
    if(id == -1){
        fprintf(stderr, "Creation of semaphores set failed.\n");
        exit(EXIT_FAILURE);
    }

    // 2. Initial values of semaphores (depening on the set)
    for(int i = 0; i < sem_number; i++){    //for every semaphore
        if(i % 2 == 0 && sem_number == NUMBER_OF_SEMS){   //empty semaphore (only for IPC sem set)
            values[i] = 1;   //firstly the buffers are empty
        }
        else{    //full semaphores of IPC and PROC semaphores
            values[i] = 0;    
        }
    }
    semHandle.array = values;
    result_semctl = semctl(id, 0, SETALL, semHandle);   //set semaphore values in the core
    
    // Successful passing?
    if(result_semctl == -1){
        fprintf(stderr, "Value of semaphore failed to pass into kernel's set.\n");
        sem_set_destroy(id);   //αν αποτύχει η SETALL, καταστρέφεται το set
        exit(EXIT_FAILURE);
    }

    return id;
}


// Specific semaphore down
void sem_down(int id, int semIndicator){
    // Check if semIndicator is in the range [0, NUMBER_OF_SEMS -1] 
    if(semIndicator < 0 || semIndicator >= NUMBER_OF_SEMS){
        fprintf(stderr, "Indicator of semaphore out of range [0, NUMBER_OF_SEMS]\n");
        exit(EXIT_FAILURE);
    }

    // 1. Filled according to note in the BOF (struct sembuf)
    struct sembuf operation = {
        operation.sem_num = semIndicator,   
        operation.sem_op = -1,
        operation.sem_flg = 0
    };

    // 2. Update semaphore (specific)
    while(semop(id, &operation, 1) == -1){          //while καθώς μπορεί διακοπεί η εκτέλεση του από εξωτερική παρεμβολή
        if (errno != EINTR){    //Ctrl + D
            fprintf(stderr, "Semaphore is unexpectedly down.\n"); 
            exit(EXIT_FAILURE); 
        } 
    }
}


void sem_up(int id, int semIndicator){
    int result_semop;
   
    // 1. Filled according to note in the BOF (struct sembuf)
    struct sembuf operation = {
        operation.sem_num = semIndicator,
        operation.sem_op = 1,
        operation.sem_flg = 0
    };

    // 2. Update semaphore (specific)
    result_semop = semop(id, &operation, 1);
    if(result_semop == -1){
        fprintf(stderr, "Semaphore is unexpectedly up.\n"); 
        exit(EXIT_FAILURE); 
    }
}


void sem_set_destroy(int id){
    semctl(id, 0, IPC_RMID);  //διαγραφή όλων των semaphores με το IPC_RMID
}



int sem_set_get(key_t key){
    int id = semget(key, 0, 0);
    if(id == -1){   //Απέτυχε να γίνει retrieved το semaphore set 
        fprintf(stderr, "Semaphore set not found.\n");
        exit(EXIT_FAILURE);
    }
    return id;
}

