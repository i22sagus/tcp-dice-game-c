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

int main()
{
    int sock_descriptor;
    struct sockaddr_in socket_address;
    char data_buffer[1024];
    socklen_t length_socket_address;
    fd_set input_fds, temp_fds;
    int exit_flag;
    int end_flag = 0;

    sock_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_descriptor == -1)
    {
        perror("No se puede abrir el socket cliente\n");
        exit(1);
    }

    socket_address.sin_family = AF_INET;
    socket_address.sin_port = htons(1865);
    socket_address.sin_addr.s_addr = inet_addr("127.0.0.1");

    length_socket_address = sizeof(socket_address);

    if (connect(sock_descriptor, (struct sockaddr *)&socket_address, length_socket_address) == -1)
    {
        perror("Error de conexión");
        exit(1);
    }

    FD_ZERO(&temp_fds);
    FD_ZERO(&input_fds);

    FD_SET(0, &input_fds);
    FD_SET(sock_descriptor, &input_fds);

    do
    {
        temp_fds = input_fds;
        exit_flag = select(sock_descriptor + 1, &temp_fds, NULL, NULL, NULL);

        if (FD_ISSET(sock_descriptor, &temp_fds))
        {
            bzero(data_buffer, sizeof(data_buffer));
            int bytes_recibidos = recv(sock_descriptor, data_buffer, sizeof(data_buffer), 0);
            if (bytes_recibidos > 0)
            {
                // Si el mensaje contiene el código de limpieza, limpiar la pantalla
                if (strstr(data_buffer, "\033[2J\033[H") != NULL)
                {
                    system("clear");
                    // Imprimir el mensaje sin el código de limpieza
                    char *mensaje = strstr(data_buffer, "\033[2J\033[H") + 7;
                    printf("%s", mensaje);
                }
                else
                {
                    // Para mensajes normales (como tiradas de dados), mostrarlos sin limpiar
                    printf("%s", data_buffer);
                }
                fflush(stdout);

                // Detectar mensaje de victoria
                if (strstr(data_buffer, "¡HAS GANADO") != NULL ||
                    strstr(data_buffer, "HA GANADO LA PARTIDA") != NULL)
                {
                    printf("\n🏆 ¡FELICIDADES! 🏆\n");
                }

                // Detectar fin de partida
                if (strstr(data_buffer, "ganado") != NULL ||
                    strstr(data_buffer, "empatado") != NULL ||
                    strstr(data_buffer, "terminado") != NULL ||
                    strstr(data_buffer, "abandonado") != NULL ||
                    strstr(data_buffer, "PARTIDA TERMINADA") != NULL)
                {
                    printf("\n🎮 Partida finalizada. Puedes iniciar una nueva con 'INICIAR-PARTIDA' o salir con 'SALIR'\n");
                }
            }
            else
            {
                end_flag = 1;
            }

            if (strcmp(data_buffer, "Demasiados clientes conectados\n") == 0)
                end_flag = 1;

            if (strcmp(data_buffer, "Desconexión servidor\n") == 0)
                end_flag = 1;
        }
        else
        {
            if (FD_ISSET(0, &temp_fds))
            {
                printf("> ");
                fflush(stdout);
                bzero(data_buffer, sizeof(data_buffer));
                fgets(data_buffer, sizeof(data_buffer), stdin);
                if (strcmp(data_buffer, "SALIR\n") == 0)
                {
                    end_flag = 1;
                }
                send(sock_descriptor, data_buffer, strlen(data_buffer), 0);
            }
        }
    } while (end_flag == 0);

    printf("Desconectando del servidor...\n");
    close(sock_descriptor);
    return 0;
}