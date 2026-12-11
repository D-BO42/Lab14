CC = gcc
CFLAGS ?= -Wall -Wextra

CLIENT = tcp_client
SERVER = tcp_server

.PHONY: all client server clean

all: $(CLIENT) $(SERVER)

client: $(CLIENT)

server: $(SERVER)

$(CLIENT): TCP_Client2.c
	$(CC) $(CFLAGS) -o $@ $<

$(SERVER): TCP_Server2.c
	$(CC) $(CFLAGS) -pthread -o $@ $<

clean:
	rm -f $(CLIENT) $(SERVER)
