#include <stdio.h>
#include <sys/types.h>
#include <time.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "servidor.h"

// Definir las variables globales aquí
Player players[MAX_CLIENTS];
int player_count = 0;
Player ActivePlayers[MAX_CLIENTS];
int active_player_count = 0;
Match active_matches[MAX_PARTIDAS];
int match_count = 0;

void actualizarEstadoServidor();

int main()
{
    srand(time(NULL)); // Inicializar semilla aleatoria una sola vez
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
    socket_address.sin_port = htons(1865);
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

                                enviarMensaje(new_sd, MSG_BIENVENIDA);
                                enviarMensaje(new_sd, MSG_OPCIONES_INICIALES);

                                actualizarEstadoServidor();
                            }
                            else
                            {
                                enviarMensaje(new_sd, "-Err. No caben mas clientes\n");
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
                                enviarMensaje(arrayClientes[j], "Desconectado exitosamente\n");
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
                                actualizarEstadoServidor();
                            }
                            else if (strncmp(data_buffer, "AYUDA\n", 6) == 0)
                            {
                                int userIndex = buscarUsuarioPorSocket(i);
                                if (userIndex != -1 && players[userIndex].estado == 2)
                                {
                                    enviarMensaje(i, MSG_POST_LOGIN);
                                }
                                else
                                {
                                    enviarMensaje(i, MSG_OPCIONES_INICIALES);
                                }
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
                                        enviarMensaje(i, "-Err. Este usuario ya estaba logueado.\n");
                                        break;
                                    }

                                    players[userIndex].estado = 1;
                                    players[userIndex].socket = i;

                                    enviarMensaje(i, "\033[2J\033[H+Ok. Usuario correcto\n");
                                    enviarMensaje(i, "Ahora debe introducir la contraseña con el siguiente formato: PASSWORD <contraseña>\n");
                                }
                                else
                                {
                                    enviarMensaje(i, "-Err. Usuario incorrecto\n");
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
                                        players[userIndex].estado = 2;
                                        enviarMensaje(i, MSG_POST_LOGIN);
                                        agregarUsuarioLogueado(players[userIndex]);

                                        actualizarEstadoServidor();
                                    }
                                    else
                                    {
                                        enviarMensaje(i, "-Err. Contraseña incorrecta.\n");
                                    }
                                }
                                else
                                {
                                    enviarMensaje(i, "-Err. Debe introducir el nombre de usuario primero.\n");
                                }
                            }
                            else if (strncmp(data_buffer, "REGISTRO -u ", 12) == 0)
                            {
                                char usuario[MSG_SIZE], password[MSG_SIZE];
                                sscanf(data_buffer + 12, "%s", usuario);

                                if (buscarUsuario(usuario) != -1)
                                {
                                    enviarMensaje(i, "-Err. Este nombre de usuario ya esta siendo usado por otro cliente.\n");
                                }
                                else
                                {
                                    char *passwordPtr = strstr(data_buffer, "-p ");
                                    if (passwordPtr != NULL)
                                    {
                                        sscanf(passwordPtr + 3, "%s", password);

                                        strcpy(players[player_count].username, usuario);
                                        strcpy(players[player_count].contraseña, password);
                                        players[player_count].socket = -1;
                                        players[player_count].estado = 0;
                                        players[player_count].puntuacion = 0;
                                        players[player_count].no_tiradas_restantes = 3;
                                        players[player_count].plantado = 0;
                                        player_count++;

                                        UpdateDataBase(players, player_count);
                                        enviarMensaje(i, "\033[2J\033[H+Ok. Ha sido registrado correctamente.\n");
                                        enviarMensaje(i, MSG_OPCIONES_INICIALES);

                                        actualizarEstadoServidor();
                                    }
                                    else
                                    {
                                        enviarMensaje(i, "-Err. Debe introducir una contraseña para registrarse.\n");
                                    }
                                }
                            }
                            else if (strncmp(data_buffer, "INICIAR-PARTIDA", 15) == 0)
                            {
                                iniciarPartida(i);
                                actualizarEstadoServidor();
                            }
                            else if (strncmp(data_buffer, "TIRAR-DADOS", 11) == 0)
                            {
                                int num_dados;
                                if (sscanf(data_buffer + 12, "%d", &num_dados) == 1)
                                {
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
                                    enviarMensaje(i, "-Err. Formato incorrecto. Use: TIRAR-DADOS 1 o TIRAR-DADOS 2\n");
                                }
                            }
                            else if (strncmp(data_buffer, "NO-TIRAR-DADOS", 14) == 0)
                            {
                                noTirarDados(i);
                            }
                            else if (strncmp(data_buffer, "PLANTARME", 9) == 0)
                            {
                                plantarse(i);
                            }
                            else
                            {
                                enviarMensaje(i, "-Err. Opcion no valida. Use 'AYUDA' para ver los comandos disponibles.\n");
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