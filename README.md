# ACS_PROYECTO_FINAL – Cliente/Servidor en C

## Estructura del proyecto

- `src/server/`: código del servidor.
- `src/client/`: código del cliente.
- `src/common/`: código compartido (constantes y utilidades de red).
- `tests/`: casos de prueba técnicos.

## Compilación

El proyecto utiliza un `Makefile` para automatizar la construcción. Desde la raíz del proyecto, ejecuta:

```bash
make
bash'''
## Como ejecutar el Servidor

El servidor debe iniciarse primero, por lo que se requiere especificar el puerto TCP donde escuchará conexiones.
```sintaxis
./server <PUERTO>

## Como ejecutar el Cliente

Una vez que el servidor esté corriendo, abre una nueva terminal para el cliente, para ello se requiere la dirección IP del servidor y el puerto.
```sintaxis
./client <IP_SERVIDOR> <PUERTO>

