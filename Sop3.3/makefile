CC = gcc

CFLAGS = -std=gnu99 -Wall -Wextra -g -O0 -fsanitize=address,undefined
LDFLAGS = -g -O0 -fsanitize=address,undefined
LDLIBS = -lpthread -lm

TARGET = main
SRC = main.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJ)

.PHONY: all clean
