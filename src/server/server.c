// server.c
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
#include <fcntl.h>

#include "cmd_exec.h"
#include "../common/net_utils.h" // opcional, si tienes utilidades propias

#define TAM_BUFFER 1024
#define MAX_PORTS 32

// Lista de comandos prohibidos (seguridad)
const char *comandos_prohibidos[] = {
    "rm",
    "mv",
    "reboot",
    "shutdown",
    "kill",
    NULL
};

// Globals para cierre ordenado
static int listener_fds[MAX_PORTS];
static int listener_count = 0;
static volatile sig_atomic_t stop_requested = 0;

// Logging simple (puede ampliarse a archivo)
static void log_msg(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

/**
 * @brief Elimina el carácter de nueva línea al final de una cadena.
 */
void trim_newline(char *str) {
    if (str == NULL) return;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len = strlen(str);
    }
}

/**
 * @brief Verifica si un comando está prohibido.
 */
int is_command_forbidden(const char *cmd_to_check) {
    if (!cmd_to_check) return 0;
    for (int i = 0; comandos_prohibidos[i] != NULL; i++) {
        if (strcmp(cmd_to_check, comandos_prohibidos[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

/**
 * @brief Manejador para cliente (hilo).
 */
void *handle_client_thread(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);
    char buffer[TAM_BUFFER];
    ssize_t n;

    log_msg("Hilo cliente: handler iniciado (fd=%d).", client_fd);

    while (!stop_requested) {
        memset(buffer, 0, sizeof(buffer));
        n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (n == 0) {
            log_msg("Cliente desconectado (fd=%d).", client_fd);
            break;
        } else if (n < 0) {
            if (errno == EINTR) continue;
            perror("recv");
            break;
        }

        buffer[n] = '\0';
        // trim y validaciones
        trim_newline(buffer);
        if (strlen(buffer) == 0) {
            const char *empty_msg = "No se recibio comando.\n";
            send(client_fd, empty_msg, strlen(empty_msg), 0);
            continue;
        }

        log_msg("Comando recibido (fd=%d): %s", client_fd, buffer);

        // Detec. comandos de salida
        if (strcmp(buffer, "salir") == 0 || strcmp(buffer, "exit") == 0) {
            const char *bye_msg = "Sesion terminada por el cliente.\n";
            send(client_fd, bye_msg, strlen(bye_msg), 0);
            log_msg("Comando de salida detectado (fd=%d). Cerrando conexion.", client_fd);
            break;
        }

        // Verificar comando prohibido: tomar primer token
        char cmd_copy[TAM_BUFFER];
        strncpy(cmd_copy, buffer, sizeof(cmd_copy)-1);
        cmd_copy[sizeof(cmd_copy)-1] = '\0';
        char *token = strtok(cmd_copy, " \t");
        if (token != NULL && is_command_forbidden(token)) {
            const char *error_msg = "ERROR: Comando bloqueado por motivos de seguridad.\n";
            send(client_fd, error_msg, strlen(error_msg), 0);
            log_msg("ERROR: intento de comando prohibido (fd=%d): %s", client_fd, token);
            continue;
        }

        // Ejecutar comando mediante la funcion proporcionada por cmd_exec
        char *salida = NULL;
        size_t longitud = 0;
        int exec_status = ejecutar_comando(buffer, &salida, &longitud);

        if (exec_status == 0 && salida != NULL) {
            // Enviar salida en fragmentos
            size_t enviados = 0;
            while (enviados < longitud) {
                size_t por_enviar = (longitud - enviados > TAM_BUFFER) ? TAM_BUFFER : longitud - enviados;
                ssize_t s = send(client_fd, salida + enviados, por_enviar, 0);
                if (s <= 0) {
                    perror("send");
                    break;
                }
                enviados += s;
            }
            free(salida);
        } else {
            const char *error_msg = "Error al ejecutar el comando o comando no encontrado.\n";
            send(client_fd, error_msg, strlen(error_msg), 0);
            log_msg("Error al ejecutar comando (fd=%d). exec_status=%d", client_fd, exec_status);
        }
    }

    close(client_fd);
    log_msg("Hilo cliente terminado (fd=%d).", client_fd);
    return NULL;
}

/**
 * @brief Hilo listener que acepta conexiones en un puerto y crea hilos cliente.
 */
void *listener_thread(void *arg) {
    int listen_fd = *(int *)arg;

    while (!stop_requested) {
        struct sockaddr_in client_addr;
        socklen_t addrlen = sizeof(client_addr);
        int client_fd = accept(listen_fd, (struct sockaddr *)&client_addr, &addrlen);
        if (client_fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }

        // Opcional: set non-blocking on client if deseas
        int *pclient = malloc(sizeof(int));
        if (!pclient) {
            close(client_fd);
            continue;
        }
        *pclient = client_fd;

        pthread_t t;
        if (pthread_create(&t, NULL, handle_client_thread, pclient) != 0) {
            perror("pthread_create");
            close(client_fd);
            free(pclient);
            continue;
        }
        pthread_detach(t);
    }

    close(listen_fd);
    return NULL;
}

/**
 * @brief Crea socket de escucha en puerto dado. (fallback si no existe net_utils)
 */
int create_listener(int puerto) {
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd < 0) {
        perror("socket");
        return -1;
    }

    int opt = 1;
    setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in serv;
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = INADDR_ANY;
    serv.sin_port = htons(puerto);

    if (bind(sd, (struct sockaddr *)&serv, sizeof(serv)) < 0) {
        perror("bind");
        close(sd);
        return -1;
    }

    if (listen(sd, 16) < 0) {
        perror("listen");
        close(sd);
        return -1;
    }

    return sd;
}

void sigint_handler(int signo) {
    (void)signo;
    stop_requested = 1;
    log_msg("SIGINT recibido: solicitando cierre de servidores...");
    // cerramos descriptors de escucha para desbloquear accept
    for (int i = 0; i < listener_count; ++i) {
        if (listener_fds[i] > 0) {
            shutdown(listener_fds[i], SHUT_RDWR);
            close(listener_fds[i]);
            listener_fds[i] = -1;
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <puerto1> [<puerto2> ...]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // instalar handler
    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);

    listener_count = 0;

    // Crear listeners para cada puerto pasado en argv
    for (int i = 1; i < argc && listener_count < MAX_PORTS; ++i) {
        int puerto = atoi(argv[i]);
        if (puerto <= 0 || puerto > 65535) {
            fprintf(stderr, "Puerto invalido: %s (se omitira)\n", argv[i]);
            continue;
        }

        int sd = create_listener(puerto);
        if (sd < 0) {
            fprintf(stderr, "No se pudo iniciar listener en puerto %d\n", puerto);
            continue;
        }

        listener_fds[listener_count++] = sd;

        pthread_t tl;
        int *pfd = malloc(sizeof(int));
        if (!pfd) { close(sd); continue; }
        *pfd = sd;

        if (pthread_create(&tl, NULL, listener_thread, pfd) != 0) {
            perror("pthread_create listener");
            close(sd);
            free(pfd);
            continue;
        }
        pthread_detach(tl);

        log_msg("Servidor escuchando en puerto %d (fd=%d).", puerto, sd);
    }

    if (listener_count == 0) {
        fprintf(stderr, "No se pudo abrir ningun puerto. Saliendo.\n");
        exit(EXIT_FAILURE);
    }

    // main sleeps while hilos trabajan, hasta SIGINT
    while (!stop_requested) {
        sleep(1);
    }

    log_msg("Servidor principal finalizando.");
    return 0;
}
