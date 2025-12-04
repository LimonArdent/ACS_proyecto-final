// ===============================================================
//                  MÓDULO DE EJECUCIÓN DE COMANDOS
// ===============================================================
// Este archivo implementa la función ejecutar_comando(), que recibe
// un comando en texto, lo ejecuta en el sistema usando popen()
// y devuelve la salida completa al servidor.
// ===============================================================

#include <stdio.h>    // FILE, popen, pclose
#include <stdlib.h>   // malloc, realloc, free
#include <string.h>
#include "cmd_exec.h"

// ===============================================================
//                  EJECUTAR COMANDO DEL SISTEMA
// ===============================================================
// Parámetros:
//   cmd      → cadena con el comando a ejecutar
//   out_buf  → puntero donde se almacenará la salida capturada
//   out_len  → longitud de la salida capturada
//
// Retorno:
//   0  → éxito
//  -1  → error (fallo al ejecutar o al reservar memoria)
//
// Flujo:
//   1. Abrir un proceso con popen() para ejecutar el comando.
//   2. Leer la salida carácter por carácter.
//   3. Guardar la salida en un buffer dinámico.
//   4. Cerrar el proceso y devolver la salida.
// ===============================================================
int ejecutar_comando(const char *cmd, char **out_buf, size_t *out_len)
{
    *out_buf = NULL;   // Inicializar puntero de salida
    *out_len = 0;      // Inicializar longitud

    // Abrir proceso para ejecutar el comando en modo lectura
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;   // Si falla, devolver error

    // Reservar memoria inicial para el buffer
    size_t cap = 4096;    // Capacidad inicial (4 KB)
    char *buffer = malloc(cap);
    if (!buffer) {
        pclose(fp);
        return -1;
    }

    size_t len = 0;   // Longitud actual de datos leídos
    int c;            // Variable para cada carácter leído

    // ===============================================================
    //                  BUCLE DE LECTURA DE SALIDA
    // ===============================================================
    // Se lee carácter por carácter hasta EOF.
    // Si el buffer se llena, se duplica con realloc().
    // ===============================================================
    while ((c = fgetc(fp)) != EOF)
    {
        if (len + 1 >= cap) {
            cap *= 2;   // Duplicar capacidad
            char *nuevo = realloc(buffer, cap);
            if (!nuevo) {
                free(buffer);
                pclose(fp);
                return -1;
            }
            buffer = nuevo;
        }
        buffer[len++] = (char)c;   // Guardar carácter en el buffer
    }

    // Cerrar proceso
    pclose(fp);

    // Terminar la cadena con '\0' para que sea imprimible
    buffer[len] = '\0';

    // Asignar resultados a los parámetros de salida
    *out_buf = buffer;
    *out_len = len;

    return 0;   // Éxito
}
