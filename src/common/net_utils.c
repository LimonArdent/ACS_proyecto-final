#include "net_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int create_server_socket(int puerto)
{
    int sd;
    struct sockaddr_in server;

    sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd < 0)
        return -1;

    int opt = 1;
    setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));
    server.sin_family      = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port        = htons(puerto);

    if (bind(sd, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        close(sd);
        return -1;
    }

    if (listen(sd, 16) < 0)
    {
        close(sd);
        return -1;
    }

    return sd;
}

// Wrapper seguro
int setup_server_socket(int puerto)
{
    int sd = create_server_socket(puerto);
    if (sd < 0)
    {
        perror("setup_server_socket");
        exit(EXIT_FAILURE);
    }
    printf("Servidor listo en el puerto %d...\n", puerto);
    return sd;
}
