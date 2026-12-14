# setup
CC      = gcc
CFLAGS  = -Wall -Wextra -pthread -Iinclude
LDLIBS  = -lcrypto -pthread

# Αρχεία
COMMON_SRC = modules/semaph.c modules/sharedMemory.c modules/buffer.c
START_SRC  = src/start.c modules/enc.c modules/channel.c $(COMMON_SRC)
PROC_SRC   = src/proc.c $(COMMON_SRC)

# Εκτελέσιμα
all: start proc

start: $(START_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

proc: $(PROC_SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

# Βοηθητικά
clean:
	rm -f start proc *.o


