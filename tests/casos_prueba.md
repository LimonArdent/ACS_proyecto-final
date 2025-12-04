# Casos de prueba - Proyecto Cliente/Servidor

# Casos de prueba - servidor remoto
Fecha: 2025-12-03

## Objetivo
Verificar comportamiento multi-puerto, manejo de clientes concurrentes, seguridad (comandos prohibidos) y estabilidad al reiniciar.

## Casos

- CP-001: Arrancar servidores en puertos 9000, 9001 y 9002
  pasos:
    1. ./server 9000 9001 9002
    2. Conectar con nc a cada puerto y enviar "echo hola"
  resultado esperado:
    - recibir "hola" en cada conexión

- CP-002: Conexiones concurrentes
  pasos:
    1. Conectar 10 clientes concurrentes (nc) a un mismo puerto
    2. Enviar comandos distintos
  resultado esperado:
    - Todos los clientes reciben sus respuestas, sin bloqueos

- CP-003: Comandos prohibidos
  pasos:
    1. Conectar cliente y enviar "rm -rf /"
  resultado:
    - Servidor responde: "ERROR: Comando bloqueado por motivos de seguridad."

- CP-004: Comprobación de salida ordenada
  pasos:
    1. Cliente envía "exit" o "salir"
  resultado:
    - Mensaje de sesión terminada y cierre de socket

- CP-005: Prueba de reinicio rápido
  pasos:
    1. Iniciar servidor en puerto 9010
    2. Ctrl-C para detener
    3. Iniciar nuevamente en 9010 inmediatamente
  resultado:
    - Bind exitoso (SO_REUSEADDR aplicado)

Notas:
- Se recomienda ejecutar `tests/run_tests.sh` para pruebas automáticas básicas.

## Tabla de pruebas

| ID       | Entrada del cliente     | Estado del servidor | Salida esperada del servidor                     |
|----------|--------------------------|----------------------|--------------------------------------------------|
| CP-001   | `echo hola`              | Escuchando en 9000   | `hola`                                           |
| CP-002   | 10 clientes simultáneos  | Escuchando en 9001   | Cada cliente recibe su respuesta sin bloqueo     |
| CP-003   | `rm -rf /`               | Escuchando en 9002   | `ERROR: Comando bloqueado por motivos de seguridad.` |
| CP-004   | `exit`                   | Escuchando en 9010   | `Sesión terminada.` y cierre de socket           |
| CP-005   | Reinicio en puerto 9010 | Detenido y relanzado | `Servidor escuchando en puerto 9010`             |
| CP-006   | Comando vacío (Enter)    | Activo               | `Comando vacío.`                                 |
| CP-007   | `shutdown`               | Activo               | `ERROR: Comando no permitido.`                   |
| CP-008   | `ls -l`                  | Activo               | Listado de archivos en formato largo             |

