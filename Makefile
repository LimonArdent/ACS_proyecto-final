CC = gcc
CFLAGS = -Wall -Wextra -std=c11

SERVER_SRC = src/server/server.c src/server/cmd_exec.c src/common/net_utils.c
CLIENT_SRC = src/client/client.c src/common/net_utils.c

SERVER_OBJ = $(SERVER_SRC:.c=.o)
CLIENT_OBJ = $(CLIENT_SRC:.c=.o)

all: server client

server: $(SERVER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

client: $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(SERVER_OBJ) $(CLIENT_OBJ) server client
