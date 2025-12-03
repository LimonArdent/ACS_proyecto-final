#ifndef NET_UTILS_H
#define NET_UTILS_H

// Crea un socket servidor genérico en el puerto indicado.
// Hace bind(), listen() y devuelve el descriptor.
// En caso de error, devuelve -1.
int create_server_socket(int puerto);

// Wrapper seguro que en caso de error termina el programa.
int setup_server_socket(int puerto);

#endif // NET_UTILS_H
