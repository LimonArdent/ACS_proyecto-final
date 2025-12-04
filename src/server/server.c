// ===============================================================
//                      SERVIDOR MULTIPUERTO TCP
// ===============================================================
// Este servidor escucha en uno o varios puertos TCP.
// Acepta conexiones concurrentes de clientes, recibe comandos,
// valida si son seguros, los ejecuta y devuelve la salida.
// Incluye manejo de señales (Ctrl+C) y comandos prohibidos.
// ===============================================================

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <stdarg.h>

#include "cmd_exec.h"
#include "../common/net_utils.h"   // setup_server_socket()
#include "../common/common.h"      // BUFFER_SIZE

#define MAX_PORTS 32

// ===============================================================
//                  LISTA DE COMANDOS PROHIBIDOS
// ===============================================================
// Estos comandos no se permiten por motivos de seguridad.
// Se valida el primer token del comando recibido.
static const char *COMANDOS_PROHIBIDOS[] = {
    "rm", "mv", "kill", "shutdown", "reboot", NULL
};

// ===============================================================
//                  VARIABLES GLOBALES DEL SERVIDOR
// ===============================================================
// listener_fds   → sockets de escucha por puerto
// listener_count → número de puertos activos
// stop_requested → bandera para terminar ejecución con Ctrl+C
static int listener_fds[MAX_PORTS];
static int listener_count = 0;
static volatile sig_atomic_t stop_requested = 0;

// ===============================================================
//                  LOGGING SIMPLE (LOG_MSG)
// ===============================================================
// Imprime mensajes formateados en consola para depuración.
static void log_msg(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

// ===============================================================
//              UTILIDAD: ELIMINAR SALTO DE LÍNEA
// ===============================================================
// Quita '\n' o '\r' al final de una cadena recibida.
static void trim_newline(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

// ===============================================================
//              VERIFICACIÓN DE COMANDO PROHIBIDO
// ===============================================================
// Retorna 1 si el comando está en la lista prohibida.
static int is_forbidden(const char *cmd) {
    for (int i = 0; COMANDOS_PROHIBIDOS[i] != NULL; i++) {
        if (strcmp(cmd, COMANDOS_PROHIBIDOS[i]) == 0) return 1;
    }
    return 0;
}

// ===============================================================
//                  MANEJADOR DE CLIENTE (POR HILO)
// ===============================================================
// Cada cliente se atiende en un hilo independiente.
// Flujo:
//   1. Recibir comando.
//   2. Validar si es vacío, salida, ayuda o prohibido.
//   3. Ejecutar comando permitido y enviar salida.
//   4. Cerrar conexión al terminar.
// ===============================================================
void *handle_client(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);

    log_msg("[HILO] Cliente conectado (fd=%d)", client_fd);

    char buffer[BUFFER_SIZE];
    ssize_t n;

    while (!stop_requested) {
        memset(buffer, 0, sizeof(buffer));
        n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

        if (n == 0) {
            log_msg("[HILO] Cliente desconectado (fd=%d)", client_fd);
            break;
        } else if (n < 0) {
            if (errno == EINTR) continue; // interrupción por señal
            perror("recv");
            break;
        }

        trim_newline(buffer);

        // Caso: comando vacío
        if (strlen(buffer) == 0) {
            const char *msg = "Comando vacío.\n";
            send(client_fd, msg, strlen(msg), 0);
            continue;
        }

        log_msg("[HILO] Comando recibido: %s", buffer);

        // Caso: comando de salida
        if (strcmp(buffer, "salir") == 0 || strcmp(buffer, "exit") == 0) {
            const char *msg = "Sesión terminada.\n";
            send(client_fd, msg, strlen(msg), 0);
            break;
        }

        // Caso: comando de ayuda (help / ayuda)
        if (strcmp(buffer, "help") == 0 || strcmp(buffer, "ayuda") == 0) {
            const char *help_msg =
                "=== Ayuda del servidor remoto ===\n"
                "Este servidor ejecuta comandos de shell en el sistema remoto.\n"
                "Ejemplos de comandos: ls, pwd, whoami, date, etc.\n"
                "Comandos para terminar la sesión: salir, exit.\n"
                "Comandos no permitidos por seguridad: rm, mv, kill, shutdown, reboot.\n"
                "Escribe un comando y presiona Enter para ver su salida.\n";
            if (send(client_fd, help_msg, strlen(help_msg), 0) < 0) {
                perror("send(help)");
            }
            // Volver a esperar el siguiente comando del cliente
            continue;
        }

        // Caso: comando prohibido
        char aux[BUFFER_SIZE];
        strncpy(aux, buffer, BUFFER_SIZE);
        aux[BUFFER_SIZE - 1] = '\0';

        char *token = strtok(aux, " \t");
        if (token && is_forbidden(token)) {
            const char *msg = "ERROR: Comando no permitido.\n";
            send(client_fd, msg, strlen(msg), 0);
            log_msg("[HILO] Comando prohibido bloqueado: %s", token);
            continue;
        }

        // Caso: ejecutar comando permitido
        char *salida = NULL;
        size_t out_len = 0;
        if (ejecutar_comando(buffer, &salida, &out_len) == 0 && salida != NULL) {
            send(client_fd, salida, out_len, 0);
            free(salida);
        } else {
            const char *msg = "ERROR al ejecutar comando.\n";
            send(client_fd, msg, strlen(msg), 0);
        }
    }

    close(client_fd);
    log_msg("[HILO] Finalizado (fd=%d)", client_fd);
    return NULL;
}

// ===============================================================
//              HILO ESCUCHADOR POR PUERTO TCP
// ===============================================================
// Cada puerto se atiende en un hilo independiente.
// Acepta conexiones y lanza un hilo por cliente.
// ===============================================================
static void *listener_thread(void *arg) {
    int listen_fd = *(int *)arg;
    free(arg);

    while (!stop_requested) {
        struct sockaddr_in cli;
        socklen_t clen = sizeof(cli);
        int client_fd = accept(listen_fd, (struct sockaddr *)&cli, &clen);

        if (client_fd < 0) {
            if (errno == EINTR) continue; // interrupción por señal
            perror("accept");
            break;
        }

        int *pclient = malloc(sizeof(int));
        if (!pclient) { close(client_fd); continue; }

        *pclient = client_fd;

        pthread_t t;
        pthread_create(&t, NULL, handle_client, pclient);
        pthread_detach(t);
    }

    close(listen_fd);
    return NULL;
}

// ===============================================================
//              MANEJADOR DE SEÑAL SIGINT (Ctrl+C)
// ===============================================================
// Permite cerrar el servidor ordenadamente al presionar Ctrl+C.
// Cierra todos los sockets de escucha activos.
// ===============================================================
static void sigint_handler(int s) {
    (void)s;
    stop_requested = 1;
    log_msg("SIGINT recibido, cerrando listeners...");

    for (int i = 0; i < listener_count; i++) {
        if (listener_fds[i] > 0) {
            shutdown(listener_fds[i], SHUT_RDWR);
            close(listener_fds[i]);
        }
    }
}

// ===============================================================
//                           MAIN
// ===============================================================
// Punto de entrada del servidor.
// Flujo:
//   1. Validar argumentos (puertos).
//   2. Configurar sockets de escucha.
//   3. Lanzar hilos listeners por puerto.
//   4. Esperar hasta que se reciba SIGINT.
// ===============================================================
int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <puerto1> [puerto2] ...\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Instalar manejador de señal Ctrl+C
    signal(SIGINT, sigint_handler);

    // Configurar sockets de escucha para cada puerto
    for (int i = 1; i < argc && listener_count < MAX_PORTS; i++) {
        int puerto = atoi(argv[i]);
        if (puerto <= 0 || puerto > 65535) {
            fprintf(stderr, "Puerto inválido: %s\n", argv[i]);
            continue;
        }

        int fd = setup_server_socket(puerto);
        listener_fds[listener_count++] = fd;

        int *pfd = malloc(sizeof(int));
        if (!pfd) {
            perror("malloc");
            close(fd);
            continue;
        }
        *pfd = fd;

        pthread_t t;
        pthread_create(&t, NULL, listener_thread, pfd);
        pthread_detach(t);

        log_msg("Servidor escuchando en puerto %d (fd=%d)", puerto, fd);
    }

    if (listener_count == 0) {
        fprintf(stderr, "No se pudo abrir ningún puerto.\n");
        return EXIT_FAILURE;
    }

    // Mantener servidor activo hasta que se solicite detener
    while (!stop_requested) sleep(1);

    log_msg("Servidor finalizado.");
    return 0;
}
