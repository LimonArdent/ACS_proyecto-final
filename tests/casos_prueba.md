titulo: "Casos de prueba - Proyecto Cliente/Servidor"
fecha: "2025-12-03"

objetivo: >
  Verificar el comportamiento del sistema cliente–servidor para conexión correcta e incorrecta,
  envío de comandos y recepción de respuestas, manejo de comandos prohibidos, uso de comandos de
  salida (salir / exit), manejo de entradas vacías y cierre inesperado del servidor.

casos:
  - id: "CP-001"
    nombre: "Conexión exitosa al servidor"
    objetivo: >
      Comprobar que el cliente puede conectarse al servidor cuando este está activo en el puerto correcto.
    precondiciones:
      - "El servidor no está siendo usado por otro proceso en el puerto 5000."
    pasos:
      - "En una terminal, ejecutar: ./server 5000"
      - "En otra terminal, ejecutar: ./client 127.0.0.1 5000"
    resultado_esperado:
      - "El servidor muestra: 'Servidor listo en el puerto 5000...' y luego 'Cliente conectado.'"
      - "El cliente muestra: 'Conectado al servidor 127.0.0.1:5000'"
      - "No se muestran errores de conexión."

  - id: "CP-002"
    nombre: "Conexión fallida (servidor no disponible)"
    objetivo: >
      Verificar que el cliente maneja correctamente el caso en que el servidor no está en ejecución.
    precondiciones:
      - "No hay ningún proceso server ejecutándose en el puerto 5000."
    pasos:
      - "Ejecutar en una terminal: ./client 127.0.0.1 5000"
    resultado_esperado:
      - "El cliente muestra un mensaje de error del tipo 'Error al conectar' y termina su ejecución."
      - "No se producen bloqueos ni mensajes confusos."

  - id: "CP-003"
    nombre: "Conexión con puerto incorrecto"
    objetivo: >
      Comprobar el comportamiento cuando el cliente intenta conectarse a un puerto distinto al que escucha el servidor.
    precondiciones:
      - "El servidor está ejecutándose en el puerto 5000."
    pasos:
      - "Iniciar el servidor: ./server 5000"
      - "En otra terminal, ejecutar el cliente en el puerto 6000: ./client 127.0.0.1 6000"
    resultado_esperado:
      - "El cliente no consigue conectarse y muestra 'Error al conectar'."
      - "El servidor no registra ninguna conexión nueva para el puerto 6000."

  - id: "CP-004"
    nombre: "Envío de comando simple (echo)"
    objetivo: >
      Verificar que el cliente puede enviar un comando y que el servidor devuelve la salida correspondiente.
    precondiciones:
      - "Servidor y cliente conectados correctamente (como en CP-001)."
    pasos:
      - "En una terminal, ejecutar: ./server 5000"
      - "En otra terminal, ejecutar: ./client 127.0.0.1 5000"
      - "En el cliente, escribir: echo hola"
    resultado_esperado:
      - "En el servidor se muestra: 'Comando recibido: echo hola'"
      - "En el cliente se muestra: 'Respuesta> hola' (con salto de línea u otro formato similar)."

  - id: "CP-005"
    nombre: "Comando con salida más larga (ls -l)"
    objetivo: >
      Comprobar que el cliente es capaz de recibir respuestas que ocupen más de un buffer,
      usando el bucle de recv para reconstruir la salida completa.
    precondiciones:
      - "Servidor ejecutándose y cliente conectado como en CP-004."
    pasos:
      - "En el cliente, escribir: ls -l"
    resultado_esperado:
      - "El servidor recibe el comando y lo ejecuta con la función ejecutar_comando."
      - "El cliente muestra el listado largo de archivos del directorio actual."
      - "La salida no se corta a mitad de texto, incluso si se recibe en varios fragmentos."

  - id: "CP-006"
    nombre: "Comando prohibido (rm, shutdown, etc.)"
    objetivo: >
      Verificar que el servidor bloquea comandos considerados peligrosos según la lista de comandos_prohibidos.
    precondiciones:
      - "Servidor y cliente conectados."
      - "Lista de comandos prohibidos configurada (por ejemplo: rm, mv, reboot, shutdown, kill)."
    pasos:
      - "En el cliente, escribir: rm -rf algo"
    resultado_esperado:
      - "El servidor detecta el comando base 'rm' como prohibido y NO lo ejecuta."
      - "En la salida del servidor se registra algo como: 'ERROR: Intento de comando bloqueado: rm'."
      - "El cliente recibe: 'ERROR: Comando bloqueado por motivos de seguridad.'"

  - id: "CP-007"
    nombre: "Comando inválido (no existe)"
    objetivo: >
      Comprobar el comportamiento cuando el usuario introduce un comando inexistente.
    precondiciones:
      - "Servidor y cliente conectados."
    pasos:
      - "En el cliente, escribir: asdfghjkl"
    resultado_esperado:
      - "El servidor intenta ejecutar el comando y falla."
      - "El cliente recibe un mensaje del tipo: 'Error al ejecutar el comando o comando no encontrado.'"
      - "La sesión continúa activa y se pueden seguir enviando otros comandos."

  - id: "CP-008"
    nombre: "Línea vacía o solo espacios"
    objetivo: >
      Verificar que el cliente no envía comandos vacíos al servidor y que esto no afecta la sesión.
    precondiciones:
      - "Servidor y cliente conectados."
    pasos:
      - "En el cliente, en el prompt 'Comando>', presionar solo Enter sin escribir nada."
      - "Repetir con una línea que contenga solo espacios y luego Enter."
    resultado_esperado:
      - "El cliente no envía nada al servidor para estas entradas."
      - "En la terminal del servidor no aparece 'Comando recibido' para estas líneas."
      - "La sesión continúa normalmente para los comandos posteriores."

  - id: "CP-009"
    nombre: "Comando de salida (salir / exit)"
    objetivo: >
      Comprobar que los comandos 'salir' o 'exit' cierran la sesión de forma ordenada en cliente y servidor.
    precondiciones:
      - "Servidor y cliente conectados."
    pasos:
      - "En el cliente, escribir: salir"
      - "Repetir la prueba con: exit"
    resultado_esperado:
      - "El servidor responde con un mensaje del tipo: 'Sesion terminada por el cliente.'"
      - "El cliente muestra esa respuesta con el prefijo 'Respuesta>'."
      - "Después, el cliente imprime algo como: 'Comando de salida enviado. Cerrando cliente...'"
      - "Cliente y servidor cierran el socket asociado y la sesión termina de forma controlada."

  - id: "CP-010"
    nombre: "Cierre del servidor durante la sesión"
    objetivo: >
      Verificar la reacción del cliente cuando el servidor se detiene mientras hay una conexión activa.
    precondiciones:
      - "Servidor y cliente conectados, con al menos un comando ya ejecutado correctamente."
    pasos:
      - "Con la sesión activa, ejecutar uno o dos comandos normales (por ejemplo, pwd, ls) para comprobar la comunicación."
      - "En la terminal donde corre el servidor, detenerlo manualmente con Ctrl+C."
      - "Regresar al cliente e intentar escribir un nuevo comando después de que el servidor se haya detenido."
    resultado_esperado:
      - "En algún momento al enviar o recibir, el cliente detecta que la conexión ha sido cerrada."
      - "El cliente muestra un mensaje del tipo: 'Conexión cerrada por el servidor.' o un error en recv."
      - "El cliente termina la ejecución de forma controlada, sin quedarse bloqueado ni mostrar comportamientos inesperados."

resumen_tabla:
  - id: "CP-001"
    entrada_cliente: "./client 127.0.0.1 5000"
    estado_servidor: "Servidor escuchando en el puerto 5000"
    salida_esperada_cliente: "Mensaje de conexión exitosa (Conectado al servidor 127.0.0.1:5000)"

  - id: "CP-002"
    entrada_cliente: "./client 127.0.0.1 5000"
    estado_servidor: "Servidor no ejecutándose"
    salida_esperada_cliente: "Mensaje de 'Error al conectar' y finalización del cliente"

  - id: "CP-003"
    entrada_cliente: "./client 127.0.0.1 6000"
    estado_servidor: "Servidor ejecutándose solo en el puerto 5000"
    salida_esperada_cliente: "Mensaje de 'Error al conectar'"

  - id: "CP-004"
    entrada_cliente: "echo hola"
    estado_servidor: "Conexión activa con un cliente"
    salida_esperada_cliente: "Respuesta> hola"

  - id: "CP-005"
    entrada_cliente: "ls -l"
    estado_servidor: "Conexión activa con un cliente"
    salida_esperada_cliente: "Listado completo de archivos en formato largo"

  - id: "CP-006"
    entrada_cliente: "rm -rf algo"
    estado_servidor: "Conexión activa; lista de comandos prohibidos cargada"
    salida_esperada_cliente: "Respuesta> ERROR: Comando bloqueado por motivos de seguridad."

  - id: "CP-007"
    entrada_cliente: "asdfghjkl"
    estado_servidor: "Conexión activa"
    salida_esperada_cliente: "Mensaje indicando error al ejecutar el comando o comando no encontrado"

  - id: "CP-008"
    entrada_cliente: "Línea vacía o solo espacios"
    estado_servidor: "Conexión activa"
    salida_esperada_cliente: "No se muestra 'Respuesta>' asociada; la sesión continúa normal"

  - id: "CP-009"
    entrada_cliente: "salir o exit"
    estado_servidor: "Conexión activa"
    salida_esperada_cliente: >
      Mensaje de sesión terminada desde el servidor y mensaje del cliente
      indicando cierre de la sesión, seguido de la terminación del programa.

  - id: "CP-010"
    entrada_cliente: "Intento de nuevo comando tras detener el servidor"
    estado_servidor: "Servidor detenido manualmente con Ctrl+C"
    salida_esperada_cliente: >
      Mensaje de conexión cerrada por el servidor o error de recepción,
      seguido de la finalización controlada del cliente.
