#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "cmd_exec.h"

#define TAM_BUFFER 1024

// Lista de comandos prohibidos (seguridad)
const char *comandos_prohibidos[] = {
    "rm",
    "mv",
    "reboot",
    "shutdown",
    "kill",
    NULL
};

/**
 * @brief Elimina el carácter de nueva línea al final de una cadena.
 * @param str La cadena a limpiar.
 */
void trim_newline(char *str) {
    if (str == NULL) return;
    size_t len = strlen(str);
    if (len > 0 && str[len - 1] == '\n') {
        str[len - 1] = '\0';
    }
}

/**
 * @brief Verifica si un comando está prohibido.
 * @param cmd_to_check El comando limpio (sin argumentos) a verificar.
 * @return 1 si está prohibido, 0 en caso contrario.
 */
int is_command_forbidden(const char *cmd_to_check) {
    for (int i = 0; comandos_prohibidos[i] != NULL; i++) {
        // Solo comparamos el comando base
        if (strcmp(cmd_to_check, comandos_prohibidos[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

//-----------------------------------------------------
//  Configura el socket del servidor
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
// Manejo de un cliente con ejecución de comandos y restricciones
//-----------------------------------------------------
void handle_client(int client_fd)
{
    char buffer[TAM_BUFFER];
    int n;

    while (1)
    {
        memset(buffer, 0, sizeof(buffer));

        // 1. Recibir comando del cliente
        n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (n <= 0)
        {
            printf("Cliente desconectado.\n");
            break;
        }

        buffer[n] = '\0';
        printf("Comando recibido: %s", buffer);

        // Preparamos una copia para las verificaciones (eliminando el '\n')
        char cmd_copy[TAM_BUFFER];
        strncpy(cmd_copy, buffer, TAM_BUFFER - 1);
        cmd_copy[TAM_BUFFER - 1] = '\0';
        trim_newline(cmd_copy);

        // 2. Detección de comandos de salida
        if (strcmp(cmd_copy, "salir") == 0 || strcmp(cmd_copy, "exit") == 0)
        {
            const char *bye_msg = "Sesion terminada por el cliente.\n";
            send(client_fd, bye_msg, strlen(bye_msg), 0);
            printf("Comando de salida detectado (%s). Cerrando conexión.\n", cmd_copy);
            break;
        }

        // 3. Implementación de restricciones (Comandos prohibidos)
        char *token = strtok(cmd_copy, " \t"); // Obtener solo el comando base
        
        if (token != NULL && is_command_forbidden(token))
        {
            const char *error_msg = "ERROR: Comando bloqueado por motivos de seguridad.\n";
            send(client_fd, error_msg, strlen(error_msg), 0);
            printf("ERROR: Intento de comando bloqueado: %s\n", token);
            continue;
        }

        // 4. Ejecutar comando
        char *salida = NULL;
        size_t longitud = 0;
        int exec_status = ejecutar_comando(buffer, &salida, &longitud);

        if (exec_status == 0 && salida != NULL)
        {
            // Enviar salida al cliente en fragmentos
            size_t enviados = 0;
            while (enviados < longitud)
            {
                size_t por_enviar = (longitud - enviados > TAM_BUFFER) ? TAM_BUFFER : longitud - enviados;
                if (send(client_fd, salida + enviados, por_enviar, 0) < 0) {
                    perror("Error al enviar respuesta");
                    break;
                }
                enviados += por_enviar;
            }
            free(salida);
        }
        else
        {
            // 5. Devolver mensaje de error cuando el comando falle
            const char *error_msg = "Error al ejecutar el comando o comando no encontrado.\n";
            send(client_fd, error_msg, strlen(error_msg), 0);
        }
    }

    close(client_fd);
}

//-----------------------------------------------------
//  MAIN DEL SERVIDOR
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
