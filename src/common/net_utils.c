#include "net_utils.h"

#include <stdio.h>       // perror, printf
#include <stdlib.h>      // exit, EXIT_FAILURE
#include <string.h>      // memset
#include <unistd.h>      // close
#include <arpa/inet.h>   // struct sockaddr_in, htons, INADDR_ANY
#include <sys/socket.h>  // socket, setsockopt, bind, listen

int setup_server_socket(int puerto)
{
    int sd;
    struct sockaddr_in server;

    sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt");
        close(sd);
        exit(EXIT_FAILURE);
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(puerto);

    if (bind(sd, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("bind");
        close(sd);
        exit(EXIT_FAILURE);
    }

    if (listen(sd, 1) < 0)
    {
        perror("listen");
        close(sd);
        exit(EXIT_FAILURE);
    }

    printf("Servidor listo en el puerto %d...\n", puerto);

    return sd;
}
