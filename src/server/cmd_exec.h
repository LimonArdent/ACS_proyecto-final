#ifndef CMD_EXEC_H
#define CMD_EXEC_H

#include <stddef.h>

// Ejecutará un comando del sistema y escribirá la salida en 'output'.
// Implementación real se hará a partir de días posteriores.
int run_command(const char *cmd, char *output, size_t size);

#endif // CMD_EXEC_H
