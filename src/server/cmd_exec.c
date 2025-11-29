#include "cmd_exec.h"

// Día 1: implementación dummy para evitar warnings/errores de link.

int run_command(const char *cmd, char *output, size_t size) {
    (void)cmd; // evitar warnings por variable no usada
    if (size > 0 && output != NULL) {
        output[0] = '\0';
    }
    return 0;
}
