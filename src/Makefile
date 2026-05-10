CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -pthread
LDFLAGS = -pthread

BIN_DIR = ../bin
SRCS    = parking.c parking_race.c parking_deadlock.c parking_starvation.c
BINS    = $(BIN_DIR)/parking $(BIN_DIR)/parking_race $(BIN_DIR)/parking_deadlock $(BIN_DIR)/parking_starvation

all: $(BIN_DIR) $(BINS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/parking: parking.c common.h
	$(CC) $(CFLAGS) parking.c -o $@ $(LDFLAGS)

$(BIN_DIR)/parking_race: parking_race.c common.h
	$(CC) $(CFLAGS) parking_race.c -o $@ $(LDFLAGS)

$(BIN_DIR)/parking_deadlock: parking_deadlock.c common.h
	$(CC) $(CFLAGS) parking_deadlock.c -o $@ $(LDFLAGS)

$(BIN_DIR)/parking_starvation: parking_starvation.c common.h
	$(CC) $(CFLAGS) parking_starvation.c -o $@ $(LDFLAGS)

clean:
	rm -rf $(BIN_DIR)

.PHONY: all clean
