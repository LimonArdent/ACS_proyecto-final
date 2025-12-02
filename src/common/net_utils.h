#ifndef NET_UTILS_H
#define NET_UTILS_H

// Crea y configura el socket del servidor en el puerto indicado.
// Devuelve el descriptor del socket listo para aceptar conexiones.
// En caso de error, imprime un mensaje y termina el programa.
int setup_server_socket(int puerto);

#endif // NET_UTILS_H
