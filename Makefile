CC = gcc
CFLAGS = -Wall -Wextra -std=c23 -g -O3
LDFLAGS = -lreadline

rt: main.c
	$(CC) $(CFLAGS) -o rt main.c $(LDFLAGS)

clean:
	rm -f rt
