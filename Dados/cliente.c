// Función del fichero:
// Este archivo implementa un cliente TCP simple para el juego.
// Contiene la función main() que crea un socket, se conecta al servidor,
// y entra en un bucle de E/S multiplexada (select) para manejar simultáneamente
// la entrada estándar (stdin) y la recepción de datos desde el socket.
// Por qué se realiza así:
// - Usar select() permite que el cliente no bloquee la recepción de mensajes
//   mientras espera la entrada del usuario, y viceversa, en un único hilo.
// - Se emplean buffers fijos y comprobaciones sencillas para mantener el código
//   simple y robusto para un entorno de prácticas/ejemplo.

// Incluir cabeceras estándar necesarias para sockets y E/S.
// stdio.h: entrada/salida (printf, fgets).
#include <stdio.h>
// sys/types.h: tipos básicos del sistema (p. ej. ssize_t en algunos sistemas).
#include <sys/types.h>
// time.h: no se usa directamente aquí, pero puede permanecer si se necesita tiempo.
#include <time.h>
// arpa/inet.h: funciones para conversiones de direcciones IP (inet_addr).
#include <arpa/inet.h>
// sys/socket.h: definiciones de sockets (socket, connect, send, recv).
#include <sys/socket.h>
// netinet/in.h: estructuras de direcciones IPv4 (sockaddr_in).
#include <netinet/in.h>
// netdb.h: resolución de nombres (gethostbyname), no usado de forma explícita aquí.
#include <netdb.h>
// stdlib.h: utilidades generales (exit, malloc, free).
#include <stdlib.h>
// string.h: manejo de cadenas (strcmp, strlen, bzero, strstr).
#include <string.h>
// unistd.h: funciones POSIX como close().
#include <unistd.h>

int main()
{
    // sock_descriptor: descriptor del socket TCP del cliente.
    int sock_descriptor;
    // socket_address: estructura que contiene IP y puerto del servidor.
    struct sockaddr_in socket_address;
    // data_buffer: buffer para recibir datos y para leer la entrada del usuario.
    char data_buffer[1024];
    // length_socket_address: tamaño de la estructura socket_address (usado por connect).
    socklen_t length_socket_address;
    // Conjuntos de descriptores para select(): el conjunto principal y el temporal.
    fd_set input_fds, temp_fds;
    // exit_flag: valor devuelto por select (número de descriptores listos).
    int exit_flag;
    // end_flag: bandera local para terminar el bucle principal (0 = continuar, 1 = terminar).
    int end_flag = 0;

    // Crear un socket TCP IPv4:
    // AF_INET: familia IPv4.
    // SOCK_STREAM: socket orientado a conexión (TCP).
    // 0: usar el protocolo por defecto (TCP para SOCK_STREAM).
    sock_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    // Comprobar si hubo error al crear el socket (socket devuelve -1 en error).
    if (sock_descriptor == -1)
    {
        // perror imprime el mensaje pasado y la descripción del error asociado a errno.
        perror("No se puede abrir el socket cliente\n");
        // Salir con código de error.
        exit(1);
    }

    // Configurar la estructura de dirección del servidor antes de conectar.
    // sin_family indica la familia (IPv4).
    socket_address.sin_family = AF_INET;
    // sin_port almacena el puerto en formato de red; htons convierte desde host order.
    socket_address.sin_port = htons(1865);
    // sin_addr.s_addr contiene la dirección IP en formato binario; inet_addr convierte "127.0.0.1".
    socket_address.sin_addr.s_addr = inet_addr("127.0.0.1");

    // length_socket_address guarda el tamaño de la estructura sockaddr_in.
    length_socket_address = sizeof(socket_address);

    // Conectar el socket cliente al servidor especificado por socket_address.
    // connect devuelve 0 en éxito o -1 en error.
    if (connect(sock_descriptor, (struct sockaddr *)&socket_address, length_socket_address) == -1)
    {
        // Si falla la conexión, informar y salir.
        perror("Error de conexión");
        exit(1);
    }

    // Inicializar los conjuntos de descriptores vacíos para select.
    FD_ZERO(&temp_fds);
    FD_ZERO(&input_fds);

    // Añadir el descriptor 0 (stdin) al conjunto de descriptores que vamos a vigilar.
    // Esto permite monitorizar cuándo el usuario escribe algo en la terminal.
    FD_SET(0, &input_fds);
    // Añadir el descriptor del socket al conjunto para vigilar datos entrantes del servidor.
    FD_SET(sock_descriptor, &input_fds);

    // Bucle principal: se repetirá hasta que end_flag se establezca a 1.
    do
    {
        // Copiar el conjunto principal a un temporal porque select modifica el conjunto pasado.
        temp_fds = input_fds;
        // Llamada a select para esperar actividad en cualquiera de los descriptores:
        // primer argumento: valor máximo de descriptor + 1 (aquí sock_descriptor + 1).
        // segundo argumento: conjuntos de lectura a vigilar (temp_fds).
        // tercer/cuarto: NULL (no se vigilan escritura ni excepciones).
        // último argumento: NULL (espera bloqueante e indefinidamente hasta actividad).
        exit_flag = select(sock_descriptor + 1, &temp_fds, NULL, NULL, NULL);

        // Si select devolvió un número positivo, hay descriptores listos.
        if (FD_ISSET(sock_descriptor, &temp_fds))
        {
            // Si el socket del servidor está listo para lectura:
            // Limpiar el buffer antes de usarlo para evitar restos de llamadas previas.
            bzero(data_buffer, sizeof(data_buffer));
            // Recibir datos del socket. recv devuelve número de bytes recibidos o 0 si conexión cerrada.
            int bytes_recibidos = recv(sock_descriptor, data_buffer, sizeof(data_buffer), 0);
            // Si recibimos datos (>0), procesarlos.
            if (bytes_recibidos > 0)
            {
                // Algunos mensajes usan la secuencia de escape "\033[2J\033[H" para indicar limpieza de pantalla.
                // strstr busca esta subcadena en el mensaje recibido; si no es NULL, la contiene.
                if (strstr(data_buffer, "\033[2J\033[H") != NULL)
                {
                    // Ejecutar comando sistema 'clear' para limpiar la terminal local.
                    // Nota: system("clear") depende del entorno (funciona en Linux/Unix).
                    system("clear");
                    // Buscar de nuevo la posición de la secuencia y avanzar 7 caracteres para saltarla.
                    // Se suma 7 porque "\033" es 1 char en la cadena literal seguido de "[2J" (3) y "\033[H" (3) -> total 7.
                    // Esto sitúa el puntero justo después de la secuencia de control.
                    char *mensaje = strstr(data_buffer, "\033[2J\033[H") + 7;
                    // Imprimir el mensaje restante sin la secuencia de limpieza.
                    printf("%s", mensaje);
                }
                else
                {
                    // Si no contiene la secuencia de limpieza, imprimir todo tal cual.
                    printf("%s", data_buffer);
                }
                // fflush garantiza que el contenido se muestre inmediatamente en la salida estándar.
                fflush(stdout);
            }
            else
            {
                // bytes_recibidos <= 0: el servidor cerró la conexión o hubo error.
                // Marcar para terminar el bucle y proceder al cierre local.
                end_flag = 1;
            }

            // Comprobaciones adicionales de mensajes concretos:
            // Si el servidor envía frases exactas indicando sobrecarga o desconexión, terminar.
            if (strcmp(data_buffer, "Demasiados clientes conectados\n") == 0)
                end_flag = 1;

            if (strcmp(data_buffer, "Desconexión servidor\n") == 0)
                end_flag = 1;
        }
        else
        {
            // Si no había actividad en el socket, comprobar si stdin está listo.
            if (FD_ISSET(0, &temp_fds))
            {
                // Mostrar prompt al usuario para indicar que puede teclear.
                printf("> ");
                fflush(stdout);
                // Limpiar buffer antes de leer la línea del usuario.
                bzero(data_buffer, sizeof(data_buffer));
                // Leer una línea desde stdin (incluye el salto de línea final).
                fgets(data_buffer, sizeof(data_buffer), stdin);
                // Si el usuario teclea "SALIR\n", marcar para terminar la ejecución.
                if (strcmp(data_buffer, "SALIR\n") == 0)
                {
                    end_flag = 1;
                }
                // Enviar lo que el usuario ha escrito al servidor.
                // send usa el descriptor del socket, el buffer y la longitud (strlen: hasta '\0').
                send(sock_descriptor, data_buffer, strlen(data_buffer), 0);
            }
        }
    } while (end_flag == 0);

    // Fuera del bucle: el cliente se prepara a desconectar.
    printf("Desconectando del servidor...\n");
    // Cerrar descriptor del socket para liberar recurso.
    close(sock_descriptor);
    // Salir con código 0 (éxito en desconexión).
    return 0;
}