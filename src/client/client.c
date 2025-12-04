#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <ctype.h>   // isspace

#define BUFFER_SIZE 1024

/**
 * Comprueba si una línea es vacía o contiene solo espacios/blancos.
 */
static int linea_vacia(const char *s) {
    if (s == NULL) {
        return 1;
    }
    while (*s) {
        if (!isspace((unsigned char)*s)) {
            return 0; // hay al menos un carácter no blanco
        }
        s++;
    }
    return 1;
}

/**
 * Función principal del cliente.
 * Recibe IP y puerto desde la línea de comandos, se conecta al servidor,
 * y permite enviar comandos en un bucle interactivo.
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
    memset(&servidor, 0, sizeof(servidor));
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
    printf("Escribe comandos de shell y presiona Enter.\n");
    printf("Usa 'salir' o 'exit' para terminar la sesión.\n\n");

    // Bucle de comandos
    char buffer[BUFFER_SIZE];
    int fin_sesion = 0;

    while (!fin_sesion) {
        printf("Comando> ");
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            printf("Entrada finalizada por el usuario.\n");
            break;
        }

        // Ignorar líneas vacías o solo con espacios
        if (linea_vacia(buffer)) {
            continue;
        }

        size_t longitud = strlen(buffer);
        if (longitud == 0) {
            continue; // nada que enviar
        }

        // Marcar si este comando es salir/exit (lo mandamos al servidor igual)
        int es_salida = (strncmp(buffer, "salir", 5) == 0 ||
                         strncmp(buffer, "exit", 4) == 0);

        // Enviar comando al servidor (incluye "salir"/"exit")
        if (send(sockfd, buffer, longitud, 0) < 0) {
            perror("Error al enviar");
            break;
        }

        // Recibir respuesta del servidor (posiblemente en varios trozos)
        while (1) {
            int bytes_recibidos = recv(sockfd, buffer, BUFFER_SIZE - 1, 0);
            if (bytes_recibidos < 0) {
                perror("Error al recibir");
                fin_sesion = 1;
                break;
            }
            if (bytes_recibidos == 0) {
                // El servidor cerró la conexión
                printf("Conexión cerrada por el servidor.\n");
                fin_sesion = 1;
                break;
            }

            buffer[bytes_recibidos] = '\0';  // Asegurar fin de cadena
            printf("Respuesta> %s", buffer);

            // Heurística sencilla:
            // si recibimos menos de BUFFER_SIZE - 1 bytes, asumimos que
            // el servidor terminó de enviar la respuesta de este comando.
            if (bytes_recibidos < BUFFER_SIZE - 1) {
                break;
            }
        }

        // Si el comando fue salir/exit, cerramos después de mostrar la respuesta
        if (es_salida) {
            printf("Comando de salida enviado. Cerrando cliente...\n");
            break;
        }
    }

    // Cerrar socket
    close(sockfd);
    return 0;
}
