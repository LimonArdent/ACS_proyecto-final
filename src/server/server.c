// server.c (versión refactorizada)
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

// ----------------------------
//  Lista de comandos prohibidos
// ----------------------------
static const char *COMANDOS_PROHIBIDOS[] = {
    "rm",
    "mv",
    "kill",
    "shutdown",
    "reboot",
    NULL
};

// ----------------------------
// Variables globales
// ----------------------------
static int listener_fds[MAX_PORTS];
static int listener_count = 0;
static volatile sig_atomic_t stop_requested = 0;

// ----------------------------
// Logging sencillo
// ----------------------------
static void log_msg(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

// ----------------------------
// Utilidad: elimina salto de línea
// ----------------------------
static void trim_newline(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

// ----------------------------
// Verificar comando prohibido
// ----------------------------
static int is_forbidden(const char *cmd) {
    for (int i = 0; COMANDOS_PROHIBIDOS[i] != NULL; i++) {
        if (strcmp(cmd, COMANDOS_PROHIBIDOS[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

// ===============================================================
//                MANEJADOR DEL CLIENTE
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
            if (errno == EINTR) continue;
            perror("recv");
            break;
        }

        trim_newline(buffer);
        if (strlen(buffer) == 0) {
            const char *msg = "Comando vacío.\n";
            send(client_fd, msg, strlen(msg), 0);
            continue;
        }

        log_msg("[HILO] Comando recibido: %s", buffer);

        // Salida del cliente
        if (strcmp(buffer, "salir") == 0 || strcmp(buffer, "exit") == 0) {
            const char *bye = "Sesión terminada.\n";
            send(client_fd, bye, strlen(bye), 0);
            break;
        }

        // Verificar si es prohibido
        char aux[BUFFER_SIZE];
        strncpy(aux, buffer, BUFFER_SIZE);
        aux[BUFFER_SIZE - 1] = '\0';

        char *token = strtok(aux, " \t");
        if (token && is_forbidden(token)) {
            const char *err = "ERROR: Comando no permitido.\n";
            send(client_fd, err, strlen(err), 0);
            continue;
        }

        // Ejecutar comando
        char *salida = NULL;
        size_t out_len = 0;
        int status = ejecutar_comando(buffer, &salida, &out_len);

        if (status == 0 && salida != NULL) {
            send(client_fd, salida, out_len, 0);
            free(salida);
        } else {
            const char *err = "ERROR al ejecutar comando.\n";
            send(client_fd, err, strlen(err), 0);
        }
    }

    close(client_fd);
    log_msg("[HILO] Finalizado (fd=%d)", client_fd);
    return NULL;
}

// ===============================================================
//                HILO LISTENER POR PUERTO
// ===============================================================
static void *listener_thread(void *arg) {
    int listen_fd = *(int *)arg;
    free(arg);

    while (!stop_requested) {
        struct sockaddr_in cli;
        socklen_t clen = sizeof(cli);
        int client_fd = accept(listen_fd, (struct sockaddr *)&cli, &clen);

        if (client_fd < 0) {
            if (errno == EINTR) continue;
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
//               MANEJADOR DE CTRL+C (SIGINT)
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
int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <puerto1> [puerto2] ...\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Instalar señal
    signal(SIGINT, sigint_handler);

    for (int i = 1; i < argc && listener_count < MAX_PORTS; i++) {
        int puerto = atoi(argv[i]);
        if (puerto <= 0 || puerto > 65535) {
            fprintf(stderr, "Puerto inválido: %s\n", argv[i]);
            continue;
        }

        int fd = setup_server_socket(puerto);
        listener_fds[listener_count++] = fd;

        int *pfd = malloc(sizeof(int));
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

    while (!stop_requested) sleep(1);

    log_msg("Servidor finalizado.");
    return 0;
}
