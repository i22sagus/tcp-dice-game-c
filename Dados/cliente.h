// Función del fichero:
// Este fichero es una cabecera para el cliente TCP del juego. Su propósito es proporcionar
// definiciones (constantes), incluir las cabeceras del sistema necesarias y declarar
// prototipos de funciones auxiliares que facilitan la lectura del código y la reutilización.
// Por qué se realiza así:
// - Separar las declaraciones en un .h permite que el código esté mejor organizado y que
//   varias unidades de compilación (por ejemplo, cliente.c y posibles utilidades) compartan
//   las mismas constantes y prototipos sin duplicación.
// - Incluir comentarios detallados línea a línea ayuda a que personas sin experiencia
//   entiendan qué hace cada definición y por qué se necesita.

// Evitar inclusiones múltiples: guardas el fichero con include guards.
// La macro CLIENTE_H se define la primera vez que se incluye el fichero; si se intenta
// incluir de nuevo, el contenido queda protegido por el #ifndef/#endif.
#ifndef CLIENTE_H
#define CLIENTE_H

// Incluir cabeceras estándar necesarias para declaraciones en este header.
// <stdio.h> se usa para FILE/printf si alguna función declarada lo requiere.
#include <stdio.h>
// <sys/types.h> define tipos básicos del sistema (por ejemplo, ssize_t en algunos sistemas).
#include <sys/types.h>
// <sys/socket.h> y <netinet/in.h> proporcionan tipos relacionados con sockets
// y estructuras de direcciones (sockaddr, sockaddr_in) que pueden aparecer en prototipos.
#include <sys/socket.h>
#include <netinet/in.h>
// <arpa/inet.h> incluye funciones para conversión de direcciones (inet_addr, inet_ntoa).
#include <arpa/inet.h>
// <unistd.h> contiene close() y otras funciones POSIX que pueden usarse en la implementación.
#include <unistd.h>
// <stdlib.h> proporciona funciones de utilidad como exit() y macros como NULL.
#include <stdlib.h>
// <string.h> para operaciones con cadenas (strlen, strcpy) que puedan requerir las funciones.
#include <string.h>

// Definiciones de constantes para el cliente:
// SERVER_PORT: puerto por defecto donde el servidor escucha; coincide con servidor.c (1865).
// Tener la constante aquí evita "números mágicos" dispersos en el código.
#define SERVER_PORT 1865

// SERVER_ADDR: dirección por defecto del servidor (loopback para pruebas locales).
// Usar una macro facilita cambiarla en un único lugar si se necesita conectar a otra IP.
#define SERVER_ADDR "127.0.0.1"

// BUFFER_SIZE: tamaño por defecto del buffer para recibir/enviar datos.
// Se elige 1024 para coincidir con la práctica habitual y con cliente.c.
#define BUFFER_SIZE 1024

// Prototipos de funciones auxiliares (opcional pero útil):
// Estas funciones no están obligadas, pero declararlas en el header permite que
// otras unidades las llamen si se implementan en un .c correspondiente.
// - connect_to_server: abre un socket y conecta al servidor; devuelve el descriptor o -1 en error.
// - run_client_loop: ejecuta el bucle principal de recepción/entrada similar al implementado en cliente.c.
// - cleanup_client: cierra recursos asociados al descriptor (por si se factoriza la lógica).
//
// Se proporciona la firma para documentar inputs/outputs y facilitar separación de responsabilidades.

// connect_to_server:
//   host: cadena con la dirección IP o nombre del servidor.
//   port: número de puerto (usualmente SERVER_PORT).
//   devuelve: descriptor de socket conectado (>0) o -1 en caso de fallo.
// Comentario: separar la conexión en una función permite testearla y manejar errores centralizados.
int connect_to_server(const char *host, int port);

// run_client_loop:
//   sock_descriptor: descriptor del socket ya conectado.
//   buffer_size: tamaño del buffer a utilizar (por ejemplo BUFFER_SIZE).
//   devuelve: 0 en salida normal, distinto de 0 en errores.
// Comentario: encapsula el select/recv/fgets y el manejo del bucle principal.
int run_client_loop(int sock_descriptor, size_t buffer_size);

// cleanup_client:
//   sock_descriptor: descriptor a cerrar.
// Comentario: función sencilla para cerrar el socket y realizar limpiezas si se añaden recursos.
void cleanup_client(int sock_descriptor);

// Fin de include guard: evita redefinición de símbolos si se incluye varias veces.
#endif // CLIENTE_H
