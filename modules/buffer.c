#include "../include/semaph.h"
#include "../include/buffer.h"


//@attention: Ίσως να το βάλω στο semaph.h??
int sem_ef_get(int buffer_number, int ef){
    if(ef == 0){   //empty semaphore of b buffer
        return 2*buffer_number;
    }
    
    return 2*buffer_number +1;   //full sem of b buffer    
}


//From empty->full
void writer(SharedMemory* shmem, int sem_set_id, int buffer_number, MessagePacket* msg){
    sem_down(sem_set_id, sem_ef_get(buffer_number, EMPTY));  //empty sem
    shmem->buffer[buffer_number] = *msg;    //write it on the buffer
    sem_up(sem_set_id, sem_ef_get(buffer_number, FULL));    //γίνεται full o buffer
}


//From full->empty
//Ίσως να θέλει μια αλλαγή ώστε να κάνει και ACK (?). Ή ίσως αυτό να το κάνει και η ENC με checksum
void reader(SharedMemory* shmem, int sem_set_id, int buffer_number, MessagePacket* msg){
    sem_down(sem_set_id, sem_ef_get(buffer_number, FULL));  //full sem
    *msg = shmem->buffer[buffer_number];    //store it as a message from the buffer
    sem_up(sem_set_id, sem_ef_get(buffer_number, EMPTY));   //γίνεται empty o buffer
}