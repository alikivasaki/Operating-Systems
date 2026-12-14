#ifndef SEMAPH_H
#define SEMAPH_H

#include <sys/types.h>  // ορίζει βασικούς τύπους: ppid, key για το set των semaphores κτλ

#define NUMBER_OF_SEMS 16   //2 sem per buffer, 8 buffers (2x8 = 16)
#define NUMBER_OF_SEMS_PROC 2  //PROC uses 2 semaphores
#define EMPTY 0   //empty semaphore
#define FULL 1    //full semaphore

//@attention: Μπορεί να πρέπει να την έχω εδώ τη δομή για να την βλέπουν p1/p2
typedef union sem_u semUnion;   // για semctl - χειρισμών sem στην προσωρινή μνήμη

int sem_create(key_t, int);   //Δημιουργία semaphore

void sem_down(int sem_set_id, int semIndicator);    
void sem_up(int sem_set_id, int semIndicator);
void sem_set_destroy(int);    // Διαγραφή semaphore

int sem_set_get(key_t);   //επιστρέφει το set id του set των σημαφόρων στο core

#endif