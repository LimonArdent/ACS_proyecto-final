#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "cmd_exec.h"

#define TAM_BUFFER 1024

//-----------------------------------------------------
//  Configura el socket del servidor
//-----------------------------------------------------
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
    setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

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

//-----------------------------------------------------
// Manejo de un cliente: recibir → imprimir → eco
//-----------------------------------------------------
void handle_client(int client_fd)
{
    char buffer[TAM_BUFFER];
    int n;

    while (1)
    {
        memset(buffer, 0, sizeof(buffer));

        // Recibir mensaje del cliente
        n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (n <= 0)
        {
            printf("Cliente desconectado.\n");
            break;
        }

        buffer[n] = '\0';

        // Mostrar lo recibido
        printf("Recibido: %s\n", buffer);

        // ECO: reenviar lo mismo
        send(client_fd, buffer, n, 0);
    }

    close(client_fd);
}

//Dia 4: modificacion de handle_client para que el servidor pueda recibir comandos desde el cliente// 
void handle_client(int client_fd)
{
    char buffer[TAM_BUFFER];
    int n;

    while (1)
    {
        memset(buffer, 0, sizeof(buffer));

        // Recibir comando del cliente
        n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (n <= 0)
        {
            printf("Cliente desconectado.\n");
            break;
        }

        buffer[n] = '\0';
        printf("Comando recibido: %s\n", buffer);

        // Ejecutar comando
        char *salida = NULL;
        size_t longitud = 0;
        if (ejecutar_comando(buffer, &salida, &longitud) == 0 && salida != NULL)
        {
            // Enviar salida al cliente en fragmentos si es necesario
            size_t enviados = 0;
            while (enviados < longitud)
            {
                size_t por_enviar = (longitud - enviados > TAM_BUFFER) ? TAM_BUFFER : longitud - enviados;
                send(client_fd, salida + enviados, por_enviar, 0);
                enviados += por_enviar;
            }
            free(salida);
        }
        else
        {
            const char *error_msg = "Error al ejecutar el comando.\n";
            send(client_fd, error_msg, strlen(error_msg), 0);
        }
    }

    close(client_fd);
}

//-----------------------------------------------------
//  MAIN DEL SERVIDOR
//-----------------------------------------------------
int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Uso: %s <puerto>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int puerto = atoi(argv[1]);
    int sd = setup_server_socket(puerto);

    printf("Esperando conexión...\n");

    struct sockaddr_in client;
    socklen_t lon = sizeof(client);
    int client_fd = accept(sd, (struct sockaddr *)&client, &lon);

    if (client_fd < 0)
    {
        perror("accept");
        close(sd);
        exit(EXIT_FAILURE);
    }

    printf("Cliente conectado.\n");

    // Manejar cliente
    handle_client(client_fd);

    close(sd);
    return 0;
}
