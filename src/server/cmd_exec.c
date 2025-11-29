#ifndef CMD_EXEC_H
#define CMD_EXEC_H

#include <stddef.h>

int ejecutar_comando(const char *cmd, char **out_buf, size_t *out_len);

#endif

