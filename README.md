# ACS_PROYECTO_FINAL – Cliente/Servidor TCP en C

## 1. Descripción general

Este proyecto implementa una arquitectura **cliente–servidor** sobre TCP utilizando el lenguaje C.

- El **servidor**:
  - Escucha en **uno o varios puertos TCP** (multipuerto).
  - Acepta **múltiples clientes concurrentes** usando hilos (un hilo por cliente).
  - Recibe comandos de texto, los valida, los ejecuta en el sistema remoto y devuelve la salida.
  - Bloquea ciertos **comandos peligrosos** por motivos de seguridad.
  - Ofrece un comando especial de **ayuda** (`help` / `ayuda`).
  - Soporta cierre ordenado mediante la señal **SIGINT** (Ctrl+C).

- El **cliente**:
  - Se conecta a la IP y puerto especificados.
  - Permite al usuario escribir comandos de shell de forma interactiva.
  - Muestra la salida enviada por el servidor.
  - Permite finalizar la sesión con los comandos `salir` o `exit`.

---

## 2. Estructura del proyecto

```text
ACS_proyecto-final/
├── Makefile
├── README.md
├── src/
│   ├── server/
│   │   ├── server.c       // Servidor multipuerto + hilos + señales
│   │   ├── cmd_exec.c     // Ejecuta comandos y captura salida
│   │   └── cmd_exec.h
│   ├── client/
│   │   ├── client.c       // Cliente interactivo TCP
│   │   └── client.h
│   └── common/
│       ├── common.h       // Constantes compartidas (BUFFER_SIZE, etc.)
│       ├── net_utils.c    // Utilidades de red (socket de escucha)
│       └── net_utils.h
└── tests/
    └── casos_prueba.md    // Casos de prueba del sistema


