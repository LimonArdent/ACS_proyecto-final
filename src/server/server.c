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
#include <stdarg.h>

#include "cmd_exec.h"
#include "../common/net_utils.h"
#include "../common/common.h"

#define TAM_BUFFER 1024
#define MAX_PORTS 32

// --- Lista de comandos prohibidos ---
static const char *comandos_prohibidos[] = {
    "rm", "mv", "reboot", "shutdown", "kill", NULL
};

static int listener_fds[MAX_PORTS];
static int listener_count = 0;
static volatile sig_atomic_t stop_requested = 0;

// ---------- Logging ----------
static void log_msg(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

// ---------- Utilidades ----------
static void trim_newline(char *str)
{
    if (!str) return;
    size_t n = strlen(str);
    while (n > 0 && (str[n-1] == '\n' || str[n-1] == '\r'))
        str[--n] = '\0';
}

static int is_command_forbidden(const char *cmd)
{
    for (int i = 0; comandos_prohibidos[i]; i++)
        if (strcmp(cmd, comandos_prohibidos[i]) == 0)
            return 1;
    return 0;
}

// -------------------------------------------------------
//                  MANEJO DE CLIENTE
// -------------------------------------------------------
static void *handle_client(void *arg)
{
    int client_fd = *(int *)arg;
    free(arg);

    char buffer[TAM_BUFFER];
    log_msg("Cliente conectado (fd=%d).", client_fd);

    while (!stop_requested)
    {
        ssize_t n = recv(client_fd, buffer, sizeof(buffer)-1, 0);
        if (n <= 0)
            break;

        buffer[n] = '\0';
        trim_newline(buffer);

        if (strlen(buffer) == 0)
        {
            send(client_fd, "Comando vacío.\n", 15, 0);
            continue;
        }

        log_msg("[fd %d] CMD: %s", client_fd, buffer);

        if (!strcmp(buffer, "salir") || !strcmp(buffer, "exit"))
        {
            send(client_fd, "Cerrando sesión.\n", 18, 0);
            break;
        }

        // Verificar comando prohibido
        char tmp[TAM_BUFFER];
        strncpy(tmp, buffer, sizeof(tmp));
        tmp[sizeof(tmp)-1] = '\0';

        char *token = strtok(tmp, " \t");
        if (token && is_command_forbidden(token))
        {
            send(client_fd, "ERROR: comando prohibido.\n", 27, 0);
            continue;
        }

        // Ejecutar
        char *salida = NULL;
        size_t out_len = 0;

        if (ejecutar_comando(buffer, &salida, &out_len) == 0 && salida)
        {
            send(client_fd, salida, out_len, 0);
            free(salida);
        }
        else
        {
            send(client_fd, "ERROR ejecutando comando.\n", 27, 0);
        }
    }

    close(client_fd);
    log_msg("Cliente desconectado (fd=%d).", client_fd);
    return NULL;
}

// -------------------------------------------------------
//                HILO LISTENER POR PUERTO
// -------------------------------------------------------
static void *listener_thread(void *arg)
{
    int listen_fd = *(int *)arg;
    free(arg);

    while (!stop_requested)
    {
        struct sockaddr_in cli;
        socklen_t cl = sizeof(cli);

        int client_fd = accept(listen_fd, (struct sockaddr*)&cli, &cl);
        if (client_fd < 0)
        {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }

        int *pfd = malloc(sizeof(int));
        *pfd = client_fd;

        pthread_t th;
        pthread_create(&th, NULL, handle_client, pfd);
        pthread_detach(th);
    }

    close(listen_fd);
    return NULL;
}

// -------------------------------------------------------
//                   SIGNAL HANDLER
// -------------------------------------------------------
static void sigint_handler(int s)
{
    (void)s;
    stop_requested = 1;

    for (int i = 0; i < listener_count; i++)
    {
        shutdown(listener_fds[i], SHUT_RDWR);
        close(listener_fds[i]);
        listener_fds[i] = -1;
    }
}

// -------------------------------------------------------
//                        MAIN
// -------------------------------------------------------
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s <PUERTO1> [PUERTO2 ...]\n", argv[0]);
        exit(1);
    }

    // Instalar SIGINT
    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);

    listener_count = 0;

    // Crear listeners
    for (int i = 1; i < argc && listener_count < MAX_PORTS; i++)
    {
        int puerto = atoi(argv[i]);
        if (puerto <= 0 || puerto > 65535)
        {
            fprintf(stderr, "Puerto inválido: %s\n", argv[i]);
            continue;
        }

        int sd = create_server_socket(puerto);
        if (sd < 0)
        {
            fprintf(stderr, "No se pudo abrir puerto %d\n", puerto);
            continue;
        }

        listener_fds[listener_count++] = sd;

        int *pfd = malloc(sizeof(int));
        *pfd = sd;

        pthread_t th;
        pthread_create(&th, NULL, listener_thread, pfd);
        pthread_detach(th);

        log_msg("Servidor escuchando en puerto %d (fd=%d).", puerto, sd);
    }

    if (listener_count == 0)
    {
        fprintf(stderr, "No se abrió ningún puerto.\n");
        exit(1);
    }

    while (!stop_requested)
        sleep(1);

    log_msg("Servidor finalizado.");
    return 0;
}
