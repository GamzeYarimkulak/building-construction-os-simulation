# Makefile

CC = gcc
CFLAGS = -Wall -pthread
TARGET = bina_insaati
SRC = bina_insaati.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)