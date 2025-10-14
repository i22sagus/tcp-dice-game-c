#include "servidor.h"

Player players[MAX_CLIENTS];
int player_count = 0;
Player ActivePlayers[MAX_CLIENTS];
int active_player_count = 0;
Match active_matches[MAX_PARTIDAS];
int match_count = 0;


void actualizarEstadoServidor();

int main()
{

    InitializeDataBase("Datos.txt");

    int sock_descriptor, new_sd;
    struct sockaddr_in socket_address, from;
    char data_buffer[MSG_SIZE];
    socklen_t from_len;
    fd_set input_fds, temp_fds;
    int exit_flag;
    int arrayClientes[MAX_CLIENTS];
    int numClientes = 0;

    sock_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_descriptor == -1)
    {
        perror("Error al abrir el socket del servidor\n");
        exit(1);
    }

    int on = 1;
    setsockopt(sock_descriptor, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    socket_address.sin_family = AF_INET;
    socket_address.sin_port = htons(2060);
    socket_address.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock_descriptor, (struct sockaddr *)&socket_address, sizeof(socket_address)) == -1)
    {
        perror("Error en la operación bind");
        exit(1);
    }

    from_len = sizeof(from);
    if (listen(sock_descriptor, 1) == -1)
    {
        perror("Error en la operación listen");
        exit(1);
    }

    printf("Servidor esperando las conexiones...\n");

    FD_ZERO(&input_fds);
    FD_ZERO(&temp_fds);
    FD_SET(sock_descriptor, &input_fds);
    FD_SET(0, &input_fds);

    signal(SIGINT, manejador);

    actualizarEstadoServidor();

    while (1)
    {
        temp_fds = input_fds;

        exit_flag = select(FD_SETSIZE, &temp_fds, NULL, NULL, NULL);

        if (exit_flag > 0)
        {
            for (int i = 0; i < FD_SETSIZE; i++)
            {
                if (FD_ISSET(i, &temp_fds))
                {
                    if (i == sock_descriptor)
                    {
                        if ((new_sd = accept(sock_descriptor, (struct sockaddr *)&from, &from_len)) == -1)
                        {
                            perror("Error aceptando peticiones");
                        }
                        else
                        {
                            if (numClientes < MAX_CLIENTS)
                            {
                                arrayClientes[numClientes] = new_sd;
                                numClientes++;

                                FD_SET(new_sd, &input_fds);

                                enviarMensaje(new_sd, "Usuario conectado exitosamente.\n");
                                enviarMensaje(new_sd, "Introduzca una de las siguientes opciones:\n");
                                enviarMensaje(new_sd, "Registrarse en el servidor: REGISTRO –u usuario –p password.\nIniciar sesión: USUARIO <usuario>.\nSalir: SALIR.\n");

                                actualizarEstadoServidor();
                            }
                            else
                            {
                                enviarMensaje(new_sd, "No caben mas clientes\n");
                                close(new_sd);
                            }
                        }
                    }
                    else if (i == 0)
                    {
                        bzero(data_buffer, sizeof(data_buffer));
                        fgets(data_buffer, sizeof(data_buffer), stdin);
                        if (strcmp(data_buffer, "SALIR\n") == 0)
                        {
                            for (int j = 0; j < numClientes; j++)
                            {
                                enviarMensaje(arrayClientes[j], "Desconectado exitosamemte\n");
                                close(arrayClientes[j]);
                                FD_CLR(arrayClientes[j], &input_fds);
                            }
                            close(sock_descriptor);
                            exit(-1);
                        }
                    }
                    else
                    {
                        bzero(data_buffer, sizeof(data_buffer));
                        int recibidos = recv(i, data_buffer, sizeof(data_buffer), 0);

                        if (recibidos > 0)
                        {
                            if (strncmp(data_buffer, "SALIR\n", 6) == 0)
                            {
                                salirCliente(i, &input_fds, &numClientes, arrayClientes);

                                // Actualizar el estado del servidor al desconectar un cliente
                                actualizarEstadoServidor();
                            }
                            else if (strncmp(data_buffer, "USUARIO ", 8) == 0)
                            {
                                char usuario[MSG_SIZE];
                                sscanf(data_buffer + 8, "%s", usuario);

                                int userIndex = buscarUsuario(usuario);
                                if (userIndex != -1)
                                {
                                    if (players[userIndex].estado == 2)
                                    {
                                        enviarMensaje(i, "Este usuario ya estaba logueado.\n");
                                        break;
                                    }

                                    players[userIndex].estado = 1;
                                    players[userIndex].socket = i;

                                    enviarMensaje(i, "Usuario correcto\n");
                                    enviarMensaje(i, "Ahora debe introducir la contraseña con el siguiente formato: PASSWORD <contraseña>\n");
                                }
                                else
                                {
                                    enviarMensaje(i, "Usuario incorrecto\n");
                                }
                            }
                            else if (strncmp(data_buffer, "PASSWORD ", 9) == 0)
                            {
                                char password[MSG_SIZE];
                                sscanf(data_buffer + 9, "%s", password);

                                int userIndex = buscarUsuarioPorSocket(i);
                                if (userIndex != -1 && players[userIndex].estado == 1)
                                {
                                    if (strcmp(players[userIndex].contraseña, password) == 0)
                                    {
                                        players[userIndex].estado = 2; // Usuario validado
                                        enviarMensaje(i, "Usuario conectado al servidor.\n");
                                        agregarUsuarioLogueado(players[userIndex]);

                                        enviarMensaje(i, "Para iniciar el emparejamiento introduzca 'INICIAR-PARTIDA'.\n");

                                        // Actualizar el estado del servidor después de iniciar sesión
                                        actualizarEstadoServidor();
                                    }
                                    else
                                    {
                                        enviarMensaje(i, "Contraseña incorrecta.\n");
                                    }
                                }
                                else
                                {
                                    enviarMensaje(i, "-Debe introducir el nombre de usuario.\n");
                                }
                            }
                            else if (strncmp(data_buffer, "REGISTRO -u ", 12) == 0)
                            {
                                char usuario[MSG_SIZE], password[MSG_SIZE];
                                sscanf(data_buffer + 12, "%s", usuario);

                                if (buscarUsuario(usuario) != -1)
                                {
                                    enviarMensaje(i, "Este nombre de usuario ya esta siendo usado por otro cliente.\n");
                                }
                                else
                                {
                                    char *passwordPtr = strstr(data_buffer, "-p ");
                                    if (passwordPtr != NULL)
                                    {
                                        sscanf(passwordPtr + 3, "%s", password);

                                        strcpy(players[player_count].username, usuario);
                                        strcpy(players[player_count].contraseña, password);
                                        players[player_count].socket = -1; // Usuario desconectado
                                        players[player_count].estado = 0; // Estado inicial
                                        player_count++;

                                        UpdateDataBase(players, player_count);
                                        enviarMensaje(i, "Ha sido registrado correctamente.\n");

                                        // Actualizar el estado del servidor después del registro
                                        actualizarEstadoServidor();
                                    }
                                    else
                                    {
                                        enviarMensaje(i, "Debe introducir una contraseña para registrarse.\n");
                                    }
                                }
                            }
                            else if (strncmp(data_buffer, "INICIAR-PARTIDA", 15) == 0)
                            {
                                iniciarPartida(i);

                                // Actualizar el estado del servidor después de iniciar una partida
                                actualizarEstadoServidor();
                            }
                            else if (strncmp(data_buffer, "PEDIR-CARTA", 11) == 0)
                            {
                                pedirCarta(i);
                            }
                            else if (strncmp(data_buffer, "PLANTARME", 9) == 0)
                            {
                                plantarse(i);
                            }
                            else
                            {
                                enviarMensaje(i, "Opcion no valida\n");
                            }
                        }
                        else
                        {
                            salirCliente(i, &input_fds, &numClientes, arrayClientes);

                            actualizarEstadoServidor();
                        }
                    }
                }
            }
        }
    }
    close(sock_descriptor);
    return 0;
}

