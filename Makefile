# Compilador y flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pthread -O2

# --- Fuentes del servidor ---
SERVER_SRC = src/server/server.c \
             src/server/cmd_exec.c \
             src/common/net_utils.c

SERVER_OBJ = $(SERVER_SRC:.c=.o)
SERVER_BIN = server

# --- Fuentes del cliente ---
CLIENT_SRC = src/client/client.c \
             src/common/net_utils.c

CLIENT_OBJ = $(CLIENT_SRC:.c=.o)
CLIENT_BIN = client

# --- Default ---
all: $(SERVER_BIN) $(CLIENT_BIN)

# --- Construcción del servidor ---
$(SERVER_BIN): $(SERVER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# --- Construcción del cliente ---
$(CLIENT_BIN): $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# --- Limpieza ---
clean:
	rm -f $(SERVER_OBJ) $(CLIENT_OBJ) $(SERVER_BIN) $(CLIENT_BIN)
	rm -f tests/tmp.out tests/results.log

# --- Tests ---
test:
	@echo "===== Ejecutando tests ====="
	@cd tests && ./run_tests.sh
