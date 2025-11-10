// Función del fichero:
// Este fichero implementa el servidor TCP para el juego. Contiene la función main()
// que inicializa el socket, acepta clientes, gestiona la entrada estándar y las
// comunicaciones con clientes conectados, y despacha comandos del protocolo de la aplicación.
// Por qué se realiza así:
// - Se usa select() para poder atender múltiples descriptores (socket de escucha,
//   sockets de clientes y entrada estándar) en un único hilo de ejecución.
// - Se mantiene una estructura de datos con jugadores y partidas para gestionar
//   el estado de la aplicación en memoria y así poder responder a comandos.
// - Se conservan mensajes y funciones auxiliares en otros ficheros (servidor.h)
//   para separar la lógica y facilitar la lectura.

// Incluye la cabecera estándar de entrada/salida.
#include <stdio.h>
// Incluye definiciones de tipos del sistema (por ejemplo pid_t).
#include <sys/types.h>
// Incluye funciones relacionadas con el tiempo (por ejemplo time()).
#include <time.h>
// Proporciona funciones y estructuras para manipular direcciones IP (inet_*) .
#include <arpa/inet.h>
// Funciones para sockets (socket, bind, listen, accept, recv, etc).
#include <sys/socket.h>
// Estructuras para direcciones de internet (sockaddr_in).
#include <netinet/in.h>
// Resolución de nombres (no usado visiblemente pero común en s.o. de red).
#include <netdb.h>
// Funciones de utilidad estándar (malloc, free, exit, etc).
#include <stdlib.h>
// Manipulación de cadenas (strcpy, strcmp, strstr, etc).
#include <string.h>
// Funciones POSIX para I/O y close.
#include <unistd.h>

// Incluye las declaraciones específicas del proyecto (estructura Player, constantes).
#include "servidor.h"

// Definir las variables globales aquí
// players: array que almacena todos los jugadores registrados en la "base de datos" en memoria.
Player players[MAX_CLIENTS];
// player_count: número de jugadores actualmente en la base de datos en memoria.
int player_count = 0;
// ActivePlayers: jugadores que están logueados/activos en el servidor actualmente.
Player ActivePlayers[MAX_CLIENTS];
// active_player_count: número de jugadores activos actualmente.
int active_player_count = 0;
// active_matches: lista de partidas en curso.
Match active_matches[MAX_PARTIDAS];
// match_count: cantidad de partidas activas.
int match_count = 0;

// Declaración de función para actualizar estado del servidor (probablemente imprime o registra).
void actualizarEstadoServidor();

// Función principal: punto de entrada del ejecutable del servidor.
int main()
{
    // Inicializa la semilla del generador aleatorio con el tiempo actual.
    // Por qué: asegurar que las tiradas de dados sean diferentes entre ejecuciones.
    srand(time(NULL)); // Inicializar semilla aleatoria una sola vez

    // Cargar la "base de datos" desde el fichero Datos.txt a la estructura players.
    // Por qué: para tener disponibles los usuarios registrados al iniciar el servidor.
    InitializeDataBase("Datos.txt");

    // Declaración de variables locales utilizadas para el manejo de sockets y multiplexación.
    int sock_descriptor, new_sd;
    struct sockaddr_in socket_address, from;
    char data_buffer[MSG_SIZE];
    socklen_t from_len;
    fd_set input_fds, temp_fds;
    int exit_flag;
    int arrayClientes[MAX_CLIENTS];
    int numClientes = 0;

    // Crear un socket TCP (AF_INET: IPv4, SOCK_STREAM: TCP).
    sock_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    // Comprobar si socket devolvió error (-1).
    if (sock_descriptor == -1)
    {
        // Imprime mensaje de error en stderr con información del errno y sale.
        perror("Error al abrir el socket del servidor\n");
        exit(1);
    }

    // Permitir reutilizar la dirección local inmediatamente después de cerrar.
    int on = 1;
    setsockopt(sock_descriptor, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    // Configurar la estructura de dirección para bind: IPv4, puerto 1865, cualquier interfaz.
    socket_address.sin_family = AF_INET;
    socket_address.sin_port = htons(1865);
    socket_address.sin_addr.s_addr = INADDR_ANY;

    // Asociar el socket a la dirección y puerto especificados.
    if (bind(sock_descriptor, (struct sockaddr *)&socket_address, sizeof(socket_address)) == -1)
    {
        // Si bind falla, informa y termina.
        perror("Error en la operación bind");
        exit(1);
    }

    // Preparar la variable from_len que accept necesita (tamaño de la estructura).
    from_len = sizeof(from);
    // Poner el socket en modo escucha con backlog 1 (número máximo de conexiones en cola).
    if (listen(sock_descriptor, 1) == -1)
    {
        perror("Error en la operación listen");
        exit(1);
    }

    // Informar por stdout que el servidor está listo.
    printf("Servidor esperando las conexiones...\n");

    // Inicializar conjuntos de descriptores para select().
    FD_ZERO(&input_fds);
    FD_ZERO(&temp_fds);
    // Añadir el socket de escucha al conjunto de entrada.
    FD_SET(sock_descriptor, &input_fds);
    // Añadir la entrada estándar (descriptor 0) para poder leer comandos administrativos.
    FD_SET(0, &input_fds);

    // Instalar manejador para la señal SIGINT (Ctrl+C) usando la función manejador declarada en otro lado.
    signal(SIGINT, manejador);

    // Actualizar estado del servidor (probablemente imprime tabla de jugadores/partidas).
    actualizarEstadoServidor();

    // Bucle principal que mantiene el servidor en ejecución.
    while (1)
    {
        // Copiar el conjunto principal a uno temporal, porque select modifica el conjunto pasado.
        temp_fds = input_fds;

        // Esperar hasta que haya actividad en alguno de los descriptores.
        // FD_SETSIZE indica el rango de descriptores que select mirará (típico en código clásico).
        exit_flag = select(FD_SETSIZE, &temp_fds, NULL, NULL, NULL);

        // Si select devolvió > 0, hay descriptores listos.
        if (exit_flag > 0)
        {
            // Recorrer todos los posibles descriptores para ver cuáles están listos.
            for (int i = 0; i < FD_SETSIZE; i++)
            {
                // Comprobar si el descriptor i está en el conjunto devuelto por select.
                if (FD_ISSET(i, &temp_fds))
                {
                    // Caso: nueva conexión en el socket de escucha.
                    if (i == sock_descriptor)
                    {
                        // Aceptar la nueva conexión; new_sd será el socket para comunicarse con el cliente.
                        if ((new_sd = accept(sock_descriptor, (struct sockaddr *)&from, &from_len)) == -1)
                        {
                            // Si accept falla, imprimimos el error y seguimos esperando.
                            perror("Error aceptando peticiones");
                        }
                        else
                        {
                            // Si hay capacidad para más clientes (numClientes < MAX_CLIENTS).
                            if (numClientes < MAX_CLIENTS)
                            {
                                // Guardar el descriptor del nuevo cliente en el array de clientes.
                                arrayClientes[numClientes] = new_sd;
                                numClientes++;

                                // Añadir el descriptor del cliente al conjunto que select vigila.
                                FD_SET(new_sd, &input_fds);

                                // Enviar mensajes iniciales al cliente (bienvenida y opciones).
                                enviarMensaje(new_sd, MSG_BIENVENIDA);
                                enviarMensaje(new_sd, MSG_OPCIONES_INICIALES);

                                // Actualizar estado (imprimir/registrar) tras nuevo cliente.
                                actualizarEstadoServidor();
                            }
                            else
                            {
                                // Si no hay hueco, notificar al cliente y cerrar la conexión.
                                enviarMensaje(new_sd, "-Err. No caben mas clientes\n");
                                close(new_sd);
                            }
                        }
                    }
                    // Caso: actividad en la entrada estándar (stdin = descriptor 0).
                    else if (i == 0)
                    {
                        // Limpiar el buffer para leer la línea de stdin.
                        bzero(data_buffer, sizeof(data_buffer));
                        // Leer una línea desde stdin (ej: comando SALIR).
                        fgets(data_buffer, sizeof(data_buffer), stdin);
                        // Comprobar si el comando leído es "SALIR\n".
                        if (strcmp(data_buffer, "SALIR\n") == 0)
                        {
                            // Si se desea salir, notificar a todos los clientes y cerrar sus sockets.
                            for (int j = 0; j < numClientes; j++)
                            {
                                enviarMensaje(arrayClientes[j], "Desconectado exitosamente\n");
                                close(arrayClientes[j]);
                                // Quitar el descriptor cerrado del conjunto de select.
                                FD_CLR(arrayClientes[j], &input_fds);
                            }
                            // Cerrar el socket de escucha y terminar el proceso.
                            close(sock_descriptor);
                            exit(-1);
                        }
                    }
                    // Caso: actividad en alguno de los sockets de cliente (i != 0 y != socket_descriptor).
                    else
                    {
                        // Limpiar el buffer de recepción antes de usar.
                        bzero(data_buffer, sizeof(data_buffer));
                        // Recibir datos desde el cliente en el descriptor i.
                        int recibidos = recv(i, data_buffer, sizeof(data_buffer), 0);

                        // Si se recibieron bytes (>0), procesarlos.
                        if (recibidos > 0)
                        {
                            // Si el cliente envía "SALIR\n", se desconecta ese cliente.
                            if (strncmp(data_buffer, "SALIR\n", 6) == 0)
                            {
                                salirCliente(i, &input_fds, &numClientes, arrayClientes);
                                actualizarEstadoServidor();
                            }
                            // Si el cliente pide ayuda.
                            else if (strncmp(data_buffer, "AYUDA\n", 6) == 0)
                            {
                                // Buscar el índice del usuario asociado al socket i.
                                int userIndex = buscarUsuarioPorSocket(i);
                                // Si existe usuario y está en estado 2 (logueado), enviar ayuda post-login.
                                if (userIndex != -1 && players[userIndex].estado == 2)
                                {
                                    enviarMensaje(i, MSG_POST_LOGIN);
                                }
                                else
                                {
                                    // Si no está logueado, enviar opciones iniciales.
                                    enviarMensaje(i, MSG_OPCIONES_INICIALES);
                                }
                            }
                            // Comando para indicar nombre de usuario: "USUARIO <nombre>"
                            else if (strncmp(data_buffer, "USUARIO ", 8) == 0)
                            {
                                // Buffer temporal para almacenar el nombre de usuario recibido.
                                char usuario[MSG_SIZE];
                                // Extraer el nombre tras la palabra "USUARIO ".
                                sscanf(data_buffer + 8, "%s", usuario);

                                // Buscar si ese usuario ya está en la base de datos (por nombre).
                                int userIndex = buscarUsuario(usuario);
                                if (userIndex != -1)
                                {
                                    // Si el usuario ya estaba en estado 2 (logueado) informar error.
                                    if (players[userIndex].estado == 2)
                                    {
                                        enviarMensaje(i, "-Err. Este usuario ya estaba logueado.\n");
                                        break;
                                    }

                                    // Marcar que se inició el proceso de login: estado=1 y asociar socket.
                                    players[userIndex].estado = 1;
                                    players[userIndex].socket = i;

                                    // Informar al cliente que el usuario es válido y solicitar contraseña.
                                    enviarMensaje(i, "\033[2J\033[H+Ok. Usuario correcto\n");
                                    enviarMensaje(i, "Ahora debe introducir la contraseña con el siguiente formato: PASSWORD <contraseña>\n");
                                }
                                else
                                {
                                    // Usuario no encontrado en la base de datos.
                                    enviarMensaje(i, "-Err. Usuario incorrecto\n");
                                }
                            }
                            // Comando para introducir contraseña: "PASSWORD <pass>"
                            else if (strncmp(data_buffer, "PASSWORD ", 9) == 0)
                            {
                                char password[MSG_SIZE];
                                // Extraer la contraseña del buffer.
                                sscanf(data_buffer + 9, "%s", password);

                                // Buscar al usuario que haya asociado este socket.
                                int userIndex = buscarUsuarioPorSocket(i);
                                // Comprobar que existe y esté en estado 1 (esperando password).
                                if (userIndex != -1 && players[userIndex].estado == 1)
                                {
                                    // Comparar contraseña recibida con la almacenada.
                                    if (strcmp(players[userIndex].contraseña, password) == 0)
                                    {
                                        // Si coinciden, marcar usuario como logueado (estado 2).
                                        players[userIndex].estado = 2;
                                        enviarMensaje(i, MSG_POST_LOGIN);
                                        // Añadir a lista de usuarios logueados.
                                        agregarUsuarioLogueado(players[userIndex]);

                                        actualizarEstadoServidor();
                                    }
                                    else
                                    {
                                        // Contraseña incorrecta.
                                        enviarMensaje(i, "-Err. Contraseña incorrecta.\n");
                                    }
                                }
                                else
                                {
                                    // Si no se había iniciado el paso de usuario previamente, informar error.
                                    enviarMensaje(i, "-Err. Debe introducir el nombre de usuario primero.\n");
                                }
                            }
                            // Comando de registro: "REGISTRO -u <user> -p <pass>"
                            else if (strncmp(data_buffer, "REGISTRO -u ", 12) == 0)
                            {
                                char usuario[MSG_SIZE], password[MSG_SIZE];
                                // Extraer el nombre de usuario tras "REGISTRO -u ".
                                sscanf(data_buffer + 12, "%s", usuario);

                                // Si el nombre ya existe, informar error.
                                if (buscarUsuario(usuario) != -1)
                                {
                                    enviarMensaje(i, "-Err. Este nombre de usuario ya esta siendo usado por otro cliente.\n");
                                }
                                else
                                {
                                    // Buscar la subcadena "-p " para extraer la contraseña.
                                    char *passwordPtr = strstr(data_buffer, "-p ");
                                    if (passwordPtr != NULL)
                                    {
                                        // Extraer la contraseña empezando 3 caracteres después de "-p ".
                                        sscanf(passwordPtr + 3, "%s", password);

                                        // Guardar el nuevo usuario en la estructura players.
                                        strcpy(players[player_count].username, usuario);
                                        strcpy(players[player_count].contraseña, password);
                                        players[player_count].socket = -1;
                                        players[player_count].estado = 0;
                                        players[player_count].puntuacion = 0;
                                        players[player_count].no_tiradas_restantes = 3;
                                        players[player_count].plantado = 0;
                                        player_count++;

                                        // Actualizar la base de datos persistente con el nuevo usuario.
                                        UpdateDataBase(players, player_count);
                                        enviarMensaje(i, "\033[2J\033[H+Ok. Ha sido registrado correctamente.\n");
                                        enviarMensaje(i, MSG_OPCIONES_INICIALES);

                                        actualizarEstadoServidor();
                                    }
                                    else
                                    {
                                        // No se proporcionó "-p <pass>" en la cadena de registro.
                                        enviarMensaje(i, "-Err. Debe introducir una contraseña para registrarse.\n");
                                    }
                                }
                            }
                            // Comando para iniciar una partida.
                            else if (strncmp(data_buffer, "INICIAR-PARTIDA", 15) == 0)
                            {
                                iniciarPartida(i);
                                actualizarEstadoServidor();
                            }
                            // Comando para tirar dados: "TIRAR-DADOS <n>"
                            else if (strncmp(data_buffer, "TIRAR-DADOS", 11) == 0)
                            {
                                int num_dados;
                                // Intentar leer el número de dados tras el comando.
                                if (sscanf(data_buffer + 12, "%d", &num_dados) == 1)
                                {
                                    // Validar que el número de dados sea 1 o 2 (regla del juego).
                                    if (num_dados == 1 || num_dados == 2)
                                    {
                                        tirarDados(i, num_dados);
                                    }
                                    else
                                    {
                                        enviarMensaje(i, "-Err. Número de dados no válido. Use 1 o 2.\n");
                                    }
                                }
                                else
                                {
                                    // Formato incorrecto del comando.
                                    enviarMensaje(i, "-Err. Formato incorrecto. Use: TIRAR-DADOS 1 o TIRAR-DADOS 2\n");
                                }
                            }
                            // Comando para no tirar más dados.
                            else if (strncmp(data_buffer, "NO-TIRAR-DADOS", 14) == 0)
                            {
                                noTirarDados(i);
                            }
                            // Comando para plantarse.
                            else if (strncmp(data_buffer, "PLANTARME", 9) == 0)
                            {
                                plantarse(i);
                            }
                            // Si no se reconoce el comando, enviar error y recordar AYUDA.
                            else
                            {
                                enviarMensaje(i, "-Err. Opcion no valida. Use 'AYUDA' para ver los comandos disponibles.\n");
                            }
                        }
                        else
                        {
                            // Si recv devolvió 0 o error (cliente desconectado), limpiar su estado.
                            salirCliente(i, &input_fds, &numClientes, arrayClientes);
                            actualizarEstadoServidor();
                        }
                    }
                }
            }
        }
    }
    // Cierre final del socket de escucha (normalmente no se llega aquí).
    close(sock_descriptor);
    return 0;
}