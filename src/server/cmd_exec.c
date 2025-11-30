#include <stdio.h>    // FILE, popen, pclose
#include <stdlib.h>   // malloc, realloc, free
#include <string.h>
#include "cmd_exec.h"

// Declaraciones explícitas para evitar 'implicit declaration' con -std=c11
FILE *popen(const char *command, const char *type);
int pclose(FILE *stream);

int ejecutar_comando(const char *cmd, char **out_buf, size_t *out_len)
{
    *out_buf = NULL;
    *out_len = 0;

    FILE *fp = popen(cmd, "r");
    if (!fp)
        return -1;

    size_t cap = 4096;
    char *buffer = malloc(cap);
    if (!buffer)
    {
        pclose(fp);
        return -1;
    }

    size_t len = 0;
    int c;

    while ((c = fgetc(fp)) != EOF)
    {
        if (len + 1 >= cap)
        {
            cap *= 2;
            char *nuevo = realloc(buffer, cap);
            if (!nuevo)
            {
                free(buffer);
                pclose(fp);
                return -1;
            }
            buffer = nuevo;
        }
        buffer[len++] = (char)c;
    }

    pclose(fp);

    buffer[len] = '\0';

    *out_buf = buffer;
    *out_len = len;

    return 0;
}
