#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024

/**
 * Función principal del cliente.
 * Recibe IP y puerto desde la línea de comandos, se conecta al servidor,
 * y permite enviar comandos en un bucle tipo eco.
 */
int main(int argc, char *argv[]) {
    // Validar argumentos: se espera IP y puerto
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <IP> <PUERTO>\n", argv[0]);
        return 1;
    }

    const char *ip = argv[1];
    int puerto = atoi(argv[2]);

    // Crear socket TCP
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Error al crear socket");
        return 1;
    }

    // Configurar dirección del servidor
    struct sockaddr_in servidor;
    servidor.sin_family = AF_INET;
    servidor.sin_port = htons(puerto);
    if (inet_pton(AF_INET, ip, &servidor.sin_addr) <= 0) {
        perror("Dirección IP inválida");
        close(sockfd);
        return 1;
    }

    // Conectar al servidor
    if (connect(sockfd, (struct sockaddr *)&servidor, sizeof(servidor)) < 0) {
        perror("Error al conectar");
        close(sockfd);
        return 1;
    }

    printf("Conectado al servidor %s:%d\n", ip, puerto);

    // Bucle de comandos tipo eco
    char buffer[BUFFER_SIZE];
    while (1) {
        printf("Comando> ");
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            printf("Entrada inválida.\n");
            break;
        }

        // Verificar si el usuario desea salir
        if (strncmp(buffer, "salir", 5) == 0 || strncmp(buffer, "exit", 4) == 0) {
            printf("Desconectando del servidor...\n");
            break;
        }

        // Enviar comando al servidor
        if (send(sockfd, buffer, strlen(buffer), 0) < 0) {
            perror("Error al enviar");
            break;
        }

        // Recibir respuesta del servidor
        int bytes_recibidos = recv(sockfd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_recibidos <= 0) {
            printf("Conexión cerrada por el servidor.\n");
            break;
        }

        buffer[bytes_recibidos] = '\0';  // Asegurar fin de cadena
        printf("Respuesta> %s", buffer);
    }

    // Cerrar socket
    close(sockfd);
    return 0;
}
