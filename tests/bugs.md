# Bugs encontrados
Fecha: 2025-12-03

Formato:
- id: identificador único
- descripcion: breve descripción del bug
- pasos: pasos para reproducir
- estado: pendiente / resuelto
- notas: información adicional

---

- id: BUG-001
  descripcion: El servidor original se quedaba esperando solo una conexión y no aceptaba más (single accept).
  pasos:
    1. Ejecutar servidor en puerto 9000.
    2. Conectar dos clientes secuenciales.
  estado: resuelto
  notas: Se cambió a modelo multi-listener y thread per client.

- id: BUG-002
  descripcion: Bind fallaba si el puerto se había usado recientemente (EADDRINUSE).
  pasos:
    1. Iniciar y detener servidor rápidamente en el mismo puerto.
  estado: resuelto
  notas: Se activó SO_REUSEADDR.

- id: BUG-003
  descripcion: Cuando el cliente enviaba una cadena sin '\n', la comprobación de comandos prohibidos podía fallar (tokenización).
  pasos:
    1. Enviar "rm -rf /" sin newline.
  estado: pendiente
  notas: Revisar trimming y tokenización; añadir pruebas unitarias.

- id: BUG-004
  descripcion: Faltaba manejo de SIGINT para cerrar listeners limpiamente, lo que bloqueaba puerto.
  pasos:
    1. Ctrl-C detener servidor.
    2. Intentar bind en mismo puerto inmediatamente.
  estado: resuelto
  notas: Añadido sigint handler para cerrar listeners.

