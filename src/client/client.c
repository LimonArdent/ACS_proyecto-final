// ===============================================================
//                      CLIENTE TCP INTERACTIVO
// ===============================================================
// Se conecta a un servidor vía sockets TCP, envía comandos,
// recibe respuestas y maneja cierre ordenado con "salir"/"exit".
// Incluye validación de líneas vacías/blancos para mejor UX.
// ===============================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <ctype.h>   // isspace

#define BUFFER_SIZE 1024

// ===============================================================
//            UTILIDAD: DETECTAR LÍNEA VACÍA O SOLO BLANCOS
// ===============================================================
// Retorna 1 si la cadena es NULL, vacía o contiene solo espacios/tabulaciones.
// Ayuda a evitar enviar "comandos vacíos" al servidor.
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

// ===============================================================
//                           MAIN
// ===============================================================
// Flujo:
//   1) Validar IP y puerto.
//   2) Crear socket y conectar al servidor.
//   3) Bucle interactivo: leer → filtrar → enviar → recibir.
//   4) Cierre ordenado al recibir "salir"/"exit" o cierre remoto.
int main(int argc, char *argv[]) {
    // Validar argumentos: se espera IP y puerto
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <IP> <PUERTO>\n", argv[0]);
        return 1;
    }

    const char *ip = argv[1];
    int puerto = atoi(argv[2]);

    // ===============================================================
    //                  CREACIÓN DEL SOCKET TCP
    // ===============================================================
    // SOCK_STREAM para TCP; AF_INET para IPv4.
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Error al crear socket");
        return 1;
    }

    // ===============================================================
    //                 CONFIGURACIÓN DE LA DIRECCIÓN
    // ===============================================================
    // Cargar familia, puerto y convertir IP de texto a binario.
    struct sockaddr_in servidor;
    memset(&servidor, 0, sizeof(servidor));
    servidor.sin_family = AF_INET;
    servidor.sin_port = htons(puerto);
    if (inet_pton(AF_INET, ip, &servidor.sin_addr) <= 0) {
        perror("Dirección IP inválida");
        close(sockfd);
        return 1;
    }

    // ===============================================================
    //                        CONEXIÓN
    // ===============================================================
    // Intentar conectar con el servidor remoto.
    if (connect(sockfd, (struct sockaddr *)&servidor, sizeof(servidor)) < 0) {
        perror("Error al conectar");
        close(sockfd);
        return 1;
    }

    printf("Conectado al servidor %s:%d\n", ip, puerto);
    printf("Escribe comandos de shell y presiona Enter.\n");
    printf("Usa 'salir' o 'exit' para terminar la sesión.\n\n");

    // ===============================================================
    //                    BUCLE DE COMANDOS
    // ===============================================================
    // Lee entradas del usuario, ignora vacías, envía al servidor
    // y muestra la respuesta (posible recepción en varios trozos).
    char buffer[BUFFER_SIZE];
    int fin_sesion = 0;

    while (!fin_sesion) {
        // Prompt simple para interacción
        printf("Comando> ");
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            // EOF o cierre de stdin: terminar de forma limpia
            printf("Entrada finalizada por el usuario.\n");
            break;
        }

        // Ignorar líneas vacías o solo con espacios
        if (linea_vacia(buffer)) {
            continue;
        }

        // Longitud del comando a enviar (incluye el '\n' si viene de fgets)
        size_t longitud = strlen(buffer);
        if (longitud == 0) {
            continue; // nada que enviar (caso defensivo)
        }

        // Marcar si este comando es salir/exit (lo mandamos al servidor igual)
        int es_salida = (strncmp(buffer, "salir", 5) == 0 ||
                         strncmp(buffer, "exit", 4) == 0);

        // ===============================================================
        //                    ENVÍO DE COMANDO
        // ===============================================================
        // Se envía tal cual fue leído; el servidor se encarga del procesamiento.
        if (send(sockfd, buffer, longitud, 0) < 0) {
            perror("Error al enviar");
            break;
        }

        // ===============================================================
        //                 RECEPCIÓN DE RESPUESTA
        // ===============================================================
        // Leer en bucle porque la respuesta puede llegar en fragmentos.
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

        // ===============================================================
        //                  CIERRE ORDENADO (SALIR/EXIT)
        // ===============================================================
        // Tras imprimir la respuesta del servidor, se cierra la sesión.
        if (es_salida) {
            printf("Comando de salida enviado. Cerrando cliente...\n");
            break;
        }
    }

    // ===============================================================
    //                        CIERRE DEL SOCKET
    // ===============================================================
    // Liberar el descriptor de socket para terminar de forma limpia.
    close(sockfd);
    return 0;
}
