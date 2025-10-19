#include "servidor.h"
#include <string.h>

// Función para enviar mensajes
void enviarMensaje(int socket, const char *mensaje)
{
    send(socket, mensaje, strlen(mensaje), 0);
}

// Función para enviar el menú de turno a un jugador
void enviarMenuTurno(Match *partida, int jugadorIndex)
{
    char menu[MSG_SIZE];
    int pases_restantes = partida->jugadores[jugadorIndex].no_tiradas_restantes;
    int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;

    snprintf(menu, sizeof(menu),
             "\n"
             "=================================\n"
             "🎮 OPCIONES DE TURNO:\n"
             "=================================\n"
             "🎯 TIRAR-DADOS 1   - Lanzar 1 dado\n"
             "🎯 TIRAR-DADOS 2   - Lanzar 2 dados\n"
             "⏭️  NO-TIRAR-DADOS - Pasar turno (%d pases restantes)\n"
             "🛑 PLANTARME       - Finalizar tu participación\n"
             "🚪 SALIR           - Abandonar la partida\n"
             "=================================\n"
             "> ",
             pases_restantes);

    enviarMensaje(partida->jugadores[jugadorIndex].socket, menu);
}

// Función para obtener la representación gráfica de un dado
char *obtenerDadoGrafico(int valor)
{
    static char dado[200];

    switch (valor)
    {
    case 1:
        snprintf(dado, sizeof(dado),
                 "+---------+\n"
                 "|         |\n"
                 "|    ●    |\n"
                 "|         |\n"
                 "+---------+");
        break;
    case 2:
        snprintf(dado, sizeof(dado),
                 "+---------+\n"
                 "| ●       |\n"
                 "|         |\n"
                 "|       ● |\n"
                 "+---------+");
        break;
    case 3:
        snprintf(dado, sizeof(dado),
                 "+---------+\n"
                 "| ●       |\n"
                 "|    ●    |\n"
                 "|       ● |\n"
                 "+---------+");
        break;
    case 4:
        snprintf(dado, sizeof(dado),
                 "+---------+\n"
                 "| ●     ● |\n"
                 "|         |\n"
                 "| ●     ● |\n"
                 "+---------+");
        break;
    case 5:
        snprintf(dado, sizeof(dado),
                 "+---------+\n"
                 "| ●     ● |\n"
                 "|    ●    |\n"
                 "| ●     ● |\n"
                 "+---------+");
        break;
    case 6:
        snprintf(dado, sizeof(dado),
                 "+---------+\n"
                 "| ●     ● |\n"
                 "| ●     ● |\n"
                 "| ●     ● |\n"
                 "+---------+");
        break;
    default:
        snprintf(dado, sizeof(dado), "Dado inválido");
    }
    return dado;
}

// Función CORREGIDA para obtener la representación gráfica de dos dados
char *obtenerDosDadosGraficos(int dado1, int dado2)
{
    static char dados[1000];

    // Obtener los gráficos de cada dado
    char *grafico1 = obtenerDadoGrafico(dado1);
    char *grafico2 = obtenerDadoGrafico(dado2);

    // Crear copias de los gráficos para no modificar los originales
    char copia1[200], copia2[200];
    strcpy(copia1, grafico1);
    strcpy(copia2, grafico2);

    // Dividir cada gráfico en líneas manualmente
    char lineas1[5][20];
    char lineas2[5][20];

    // Procesar primer dado
    char *linea = copia1;
    for (int i = 0; i < 5; i++)
    {
        char *fin_linea = strchr(linea, '\n');
        if (fin_linea)
        {
            *fin_linea = '\0'; // Reemplazar \n con terminador
            strncpy(lineas1[i], linea, sizeof(lineas1[i]) - 1);
            lineas1[i][sizeof(lineas1[i]) - 1] = '\0';
            linea = fin_linea + 1;
        }
        else
        {
            strncpy(lineas1[i], linea, sizeof(lineas1[i]) - 1);
            lineas1[i][sizeof(lineas1[i]) - 1] = '\0';
        }
    }

    // Procesar segundo dado
    linea = copia2;
    for (int i = 0; i < 5; i++)
    {
        char *fin_linea = strchr(linea, '\n');
        if (fin_linea)
        {
            *fin_linea = '\0'; // Reemplazar \n con terminador
            strncpy(lineas2[i], linea, sizeof(lineas2[i]) - 1);
            lineas2[i][sizeof(lineas2[i]) - 1] = '\0';
            linea = fin_linea + 1;
        }
        else
        {
            strncpy(lineas2[i], linea, sizeof(lineas2[i]) - 1);
            lineas2[i][sizeof(lineas2[i]) - 1] = '\0';
        }
    }

    // Combinar los dos dados de forma segura
    snprintf(dados, sizeof(dados),
             "%s   %s\n"
             "%s   %s\n"
             "%s   %s\n"
             "%s   %s\n"
             "%s   %s",
             lineas1[0], lineas2[0],
             lineas1[1], lineas2[1],
             lineas1[2], lineas2[2],
             lineas1[3], lineas2[3],
             lineas1[4], lineas2[4]);

    return dados;
}

void InitializeDataBase(const char *filename)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        printf("No se encuentra la base de datos, creando Datos.txt\n");
        file = fopen(filename, "w");
        if (file == NULL)
        {
            perror("Error al crear la base de datos");
            return;
        }
        fclose(file);
        file = fopen(filename, "r");
    }

    player_count = 0;
    while (fscanf(file, "%s %s", players[player_count].username, players[player_count].contraseña) != EOF)
    {
        players[player_count].estado = 0;
        players[player_count].socket = -1;
        players[player_count].puntuacion = 0;
        players[player_count].no_tiradas_restantes = 3;
        players[player_count].plantado = 0;
        players[player_count].ultima_tirada = 0;
        player_count++;
        if (player_count >= MAX_CLIENTS)
            break;
    }
    fclose(file);
}

void UpdateDataBase(Player players[], int player_count)
{
    FILE *file = fopen("Datos.txt", "w");
    if (file == NULL)
    {
        perror("Error al guardar la base de datos");
        return;
    }
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        fprintf(file, "%s %s\n", players[i].username, players[i].contraseña);
    }
    fclose(file);
}

int buscarUsuario(const char *usuario)
{
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        if (strcmp(players[i].username, usuario) == 0)
        {
            return i;
        }
    }
    return -1;
}

int buscarUsuarioPorSocket(int socket)
{
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        if (players[i].socket == socket)
        {
            return i;
        }
    }
    return -1;
}

void agregarUsuarioLogueado(Player user)
{
    if (active_player_count < MAX_CLIENTS)
    {
        ActivePlayers[active_player_count++] = user;
    }
}

void salirCliente(int socket, fd_set *input_fds, int *numClientes, int arrayClientes[])
{
    close(socket);
    FD_CLR(socket, input_fds);

    for (int i = 0; i < *numClientes; i++)
    {
        if (arrayClientes[i] == socket)
        {
            for (int j = i; j < *numClientes - 1; j++)
            {
                arrayClientes[j] = arrayClientes[j + 1];
            }
            (*numClientes)--;
            break;
        }
    }

    for (int i = 0; i < active_player_count && i < MAX_CLIENTS; i++)
    {
        if (ActivePlayers[i].socket == socket)
        {
            for (int j = i; j < active_player_count - 1; j++)
            {
                ActivePlayers[j] = ActivePlayers[j + 1];
            }
            active_player_count--;
            break;
        }
    }

    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        if (players[i].socket == socket)
        {
            players[i].estado = 0;
            players[i].socket = -1;
            players[i].puntuacion = 0;
            players[i].no_tiradas_restantes = 3;
            players[i].plantado = 0;
            players[i].ultima_tirada = 0;
            break;
        }
    }

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++)
    {
        for (int j = 0; j < MAX_JUGADORES; j++)
        {
            if (active_matches[i].jugadores[j].socket == socket)
            {
                if (active_matches[i].num_jugadores == 1)
                {
                    eliminarPartida(i);
                }
                else if (active_matches[i].num_jugadores == 2)
                {
                    notificarRivalAbandono(i, j);
                }
                break;
            }
        }
    }
    actualizarEstadoServidor();
}

void manejador(int signum)
{
    printf("\nServidor apagado\n");
    exit(0);
}

int generarObjetivo()
{
    srand(time(NULL));
    return rand() % 141 + 60;
}

void iniciarPartida(int socket)
{
    if (match_count < MAX_PARTIDAS)
    {
        int userIndex = buscarUsuarioPorSocket(socket);
        if (userIndex == -1)
        {
            enviarMensaje(socket, "-Err. Usuario no encontrado.\n");
            return;
        }

        if (match_count == 0 || active_matches[match_count - 1].num_jugadores == MAX_JUGADORES)
        {
            Match nuevaPartida;
            nuevaPartida.num_jugadores = 1;
            nuevaPartida.jugador_actual = 0;
            nuevaPartida.partida_iniciada = 0;
            nuevaPartida.turno = 0;
            nuevaPartida.numero_turno = 0;

            nuevaPartida.jugadores[0] = players[userIndex];
            nuevaPartida.jugadores[0].puntuacion = 0;
            nuevaPartida.jugadores[0].no_tiradas_restantes = 3;
            nuevaPartida.jugadores[0].plantado = 0;
            nuevaPartida.jugadores[0].ultima_tirada = 0;

            active_matches[match_count] = nuevaPartida;
            match_count++;

            enviarMensaje(socket, "⏳ Esperando otro jugador... Usa 'SALIR' para cancelar.\n");
        }
        else
        {
            Match *partida = &active_matches[match_count - 1];

            partida->jugadores[1] = players[userIndex];
            partida->jugadores[1].puntuacion = 0;
            partida->jugadores[1].no_tiradas_restantes = 3;
            partida->jugadores[1].plantado = 0;
            partida->jugadores[1].ultima_tirada = 0;

            partida->num_jugadores = MAX_JUGADORES;
            partida->partida_iniciada = 1;
            partida->objetivo = generarObjetivo();
            partida->turno = 0;
            partida->numero_turno = 1;

            char data_buffer[MSG_SIZE];

            snprintf(data_buffer, sizeof(data_buffer), "🎯 ¡COMIENZA LA PARTIDA! Número objetivo: %d 🎯\n", partida->objetivo);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);

            // Enviar estado del turno al jugador que empieza con menú
            snprintf(data_buffer, sizeof(data_buffer),
                     "\033[2J\033[H=== TURNO %d ===\n"
                     "🎲 ¡ES TU TURNO! 🎲\n"
                     "📊 Tu puntuación: %d\n"
                     "🎯 Puntuación objetivo: %d\n"
                     "👤 Última tirada del rival: %d\n"
                     "🍀 ¡Buena suerte!\n",
                     partida->numero_turno,
                     partida->jugadores[0].puntuacion,
                     partida->objetivo,
                     partida->jugadores[1].ultima_tirada);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMenuTurno(partida, 0);

            // Enviar estado de espera al otro jugador
            snprintf(data_buffer, sizeof(data_buffer),
                     "\033[2J\033[H=== TURNO %d ===\n"
                     "⏳ Esperando tu turno...\n"
                     "📊 Tu puntuación: %d\n"
                     "🎯 Puntuación objetivo: %d\n"
                     "👤 Última tirada del rival: %d\n"
                     "😊 ¡Paciencia!\n",
                     partida->numero_turno,
                     partida->jugadores[1].puntuacion,
                     partida->objetivo,
                     partida->jugadores[0].ultima_tirada);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
    }
    else
    {
        enviarMensaje(socket, "-Err. No se pueden iniciar más partidas.\n");
    }
}

void tirarDados(int socket, int num_dados)
{
    int partidaIndex = -1;

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++)
    {
        for (int j = 0; j < MAX_JUGADORES; j++)
        {
            if (active_matches[i].jugadores[j].socket == socket)
            {
                partidaIndex = i;
                break;
            }
        }
    }

    if (partidaIndex != -1)
    {
        Match *partida = &active_matches[partidaIndex];
        int jugadorIndex = (partida->jugadores[0].socket == socket) ? 0 : 1;

        if (partida->turno != jugadorIndex)
        {
            enviarMensaje(socket, "-Err. No es tu turno.\n");
            return;
        }

        if (partida->jugadores[jugadorIndex].plantado)
        {
            enviarMensaje(socket, "-Err. Ya te has plantado.\n");
            return;
        }

        if (partida->jugadores[jugadorIndex].puntuacion >= partida->objetivo)
        {
            enviarMensaje(socket, "-Err. Excedido el valor del objetivo. Debes plantarte.\n");
            return;
        }

        srand(time(NULL));
        int dado1 = rand() % 6 + 1;
        int dado2 = 0;
        int suma = dado1;

        if (num_dados == 2)
        {
            dado2 = rand() % 6 + 1;
            suma = dado1 + dado2;
        }

        // Guardar la última tirada
        partida->jugadores[jugadorIndex].ultima_tirada = suma;
        partida->jugadores[jugadorIndex].puntuacion += suma;

        char data_buffer[MSG_SIZE];

        // ENVIAR AL JUGADOR QUE TIRÓ - SIN LIMPIAR PANTALLA
        if (num_dados == 1)
        {
            char *dadoGrafico = obtenerDadoGrafico(dado1);
            snprintf(data_buffer, sizeof(data_buffer),
                     "\n"
                     "=================================\n"
                     "🎲 HAS TIRADO 1 DADO:\n"
                     "%s\n"
                     "📊 VALOR OBTENIDO: %d\n"
                     "🏆 PUNTUACIÓN ACTUAL: %d\n"
                     "🎯 OBJETIVO: %d\n"
                     "=================================\n"
                     "⏳ Espera tu próximo turno...\n",
                     dadoGrafico, dado1, partida->jugadores[jugadorIndex].puntuacion, partida->objetivo);
        }
        else
        {
            char *dadosGraficos = obtenerDosDadosGraficos(dado1, dado2);
            snprintf(data_buffer, sizeof(data_buffer),
                     "\n"
                     "=================================\n"
                     "🎲 HAS TIRADO 2 DADOS:\n"
                     "%s\n"
                     "📊 VALORES: %d + %d = %d\n"
                     "🏆 PUNTUACIÓN ACTUAL: %d\n"
                     "🎯 OBJETIVO: %d\n"
                     "=================================\n"
                     "⏳ Espera tu próximo turno...\n",
                     dadosGraficos, dado1, dado2, suma, partida->jugadores[jugadorIndex].puntuacion, partida->objetivo);
        }
        enviarMensaje(socket, data_buffer);

        // Notificar al oponente - SOLO LA ÚLTIMA TIRADA, NO LA PUNTUACIÓN TOTAL
        int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;
        snprintf(data_buffer, sizeof(data_buffer),
                 "\n"
                 "=================================\n"
                 "🎲 TU RIVAL HA TIRADO LOS DADOS:\n"
                 "📊 PUNTUACIÓN OBTENIDA EN ESTE TURNO: %d\n"
                 "=================================\n",
                 partida->jugadores[jugadorIndex].ultima_tirada);
        enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);

        // Cambiar turno e incrementar el número de turno
        partida->turno = oponenteIndex;
        partida->numero_turno++;

        if (partida->jugadores[jugadorIndex].puntuacion > partida->objetivo)
        {
            enviarMensaje(socket, "💥 ¡Te has pasado del objetivo! Te has plantado automáticamente.\n");
            partida->jugadores[jugadorIndex].plantado = 1;
            verificarFinPartida(partida);
        }
        else
        {
            // Preparar el mensaje para el siguiente turno CON LIMPIEZA DE PANTALLA
            snprintf(data_buffer, sizeof(data_buffer),
                     "\033[2J\033[H=== TURNO %d ===\n"
                     "🎲 ¡ES TU TURNO! 🎲\n"
                     "📊 Tu puntuación: %d\n"
                     "🎯 Puntuación objetivo: %d\n"
                     "👤 Última tirada del rival: %d\n"
                     "🍀 ¡Buena suerte!\n",
                     partida->numero_turno,
                     partida->jugadores[oponenteIndex].puntuacion,
                     partida->objetivo,
                     partida->jugadores[jugadorIndex].ultima_tirada);
            enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);
            enviarMenuTurno(partida, oponenteIndex);
        }
    }
}

void noTirarDados(int socket)
{
    int partidaIndex = -1;

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++)
    {
        for (int j = 0; j < MAX_JUGADORES; j++)
        {
            if (active_matches[i].jugadores[j].socket == socket)
            {
                partidaIndex = i;
                break;
            }
        }
    }

    if (partidaIndex != -1)
    {
        Match *partida = &active_matches[partidaIndex];
        int jugadorIndex = (partida->jugadores[0].socket == socket) ? 0 : 1;

        if (partida->turno != jugadorIndex)
        {
            enviarMensaje(socket, "-Err. No es tu turno.\n");
            return;
        }

        if (partida->jugadores[jugadorIndex].no_tiradas_restantes <= 0)
        {
            enviarMensaje(socket, "-Err. No te quedan pases.\n");
            return;
        }

        partida->jugadores[jugadorIndex].no_tiradas_restantes--;
        partida->turno = (jugadorIndex == 0) ? 1 : 0;
        partida->numero_turno++;

        char data_buffer[MSG_SIZE];
        snprintf(data_buffer, sizeof(data_buffer),
                 "⏭️  Has pasado el turno. Pases restantes: %d\n",
                 partida->jugadores[jugadorIndex].no_tiradas_restantes);
        enviarMensaje(socket, data_buffer);

        // Preparar el mensaje para el siguiente turno con menú
        snprintf(data_buffer, sizeof(data_buffer),
                 "\033[2J\033[H=== TURNO %d ===\n"
                 "🎲 ¡ES TU TURNO! 🎲\n"
                 "📊 Tu puntuación: %d\n"
                 "🎯 Puntuación objetivo: %d\n"
                 "👤 Última tirada del rival: %d\n"
                 "🍀 ¡Buena suerte!\n",
                 partida->numero_turno,
                 partida->jugadores[partida->turno].puntuacion,
                 partida->objetivo,
                 partida->jugadores[jugadorIndex].ultima_tirada);
        enviarMensaje(partida->jugadores[partida->turno].socket, data_buffer);
        enviarMenuTurno(partida, partida->turno);

        // Mensaje de espera para el otro jugador
        snprintf(data_buffer, sizeof(data_buffer),
                 "\033[2J\033[H=== TURNO %d ===\n"
                 "⏳ Esperando tu turno...\n"
                 "📊 Tu puntuación: %d\n"
                 "🎯 Puntuación objetivo: %d\n"
                 "👤 Última tirada del rival: %d\n"
                 "😊 ¡Paciencia!\n",
                 partida->numero_turno,
                 partida->jugadores[jugadorIndex].puntuacion,
                 partida->objetivo,
                 partida->jugadores[partida->turno].ultima_tirada);
        enviarMensaje(partida->jugadores[jugadorIndex].socket, data_buffer);
    }
}

void plantarse(int socket)
{
    int partidaIndex = -1;

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++)
    {
        for (int j = 0; j < MAX_JUGADORES; j++)
        {
            if (active_matches[i].jugadores[j].socket == socket)
            {
                partidaIndex = i;
                break;
            }
        }
    }

    if (partidaIndex != -1)
    {
        Match *partida = &active_matches[partidaIndex];
        int jugadorIndex = (partida->jugadores[0].socket == socket) ? 0 : 1;

        partida->jugadores[jugadorIndex].plantado = 1;
        enviarMensaje(socket, "🛑 Te has plantado. Espera a que el otro jugador se plante.\n");

        // Si es el turno del jugador que se planta, pasar turno
        if (partida->turno == jugadorIndex)
        {
            partida->turno = (jugadorIndex == 0) ? 1 : 0;
            partida->numero_turno++;

            char data_buffer[MSG_SIZE];
            snprintf(data_buffer, sizeof(data_buffer),
                     "\033[2J\033[H=== TURNO %d ===\n"
                     "🎲 ¡ES TU TURNO! 🎲\n"
                     "📊 Tu puntuación: %d\n"
                     "🎯 Puntuación objetivo: %d\n"
                     "👤 Última tirada del rival: %d\n"
                     "🍀 ¡Buena suerte!\n",
                     partida->numero_turno,
                     partida->jugadores[partida->turno].puntuacion,
                     partida->objetivo,
                     partida->jugadores[jugadorIndex].ultima_tirada);
            enviarMensaje(partida->jugadores[partida->turno].socket, data_buffer);
            enviarMenuTurno(partida, partida->turno);
        }

        verificarFinPartida(partida);
    }
}

void verificarFinPartida(Match *partida)
{
    if (partida->jugadores[0].plantado && partida->jugadores[1].plantado)
    {
        int puntos1 = partida->jugadores[0].puntuacion;
        int puntos2 = partida->jugadores[1].puntuacion;
        int objetivo = partida->objetivo;

        char data_buffer[600];

        if (puntos1 > objetivo && puntos2 > objetivo)
        {
            snprintf(data_buffer, sizeof(data_buffer), "😅 ¡AMBOS OS HABÉIS PASADO! Es un empate.\n");
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
        else if (puntos1 > objetivo)
        {
            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[1].username, sizeof(nombre_ganador) - 1);
            nombre_ganador[sizeof(nombre_ganador) - 1] = '\0';

            snprintf(data_buffer, sizeof(data_buffer), "😅 ¡Te has pasado! ¡%s ha ganado! 🎉\n", nombre_ganador);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            snprintf(data_buffer, sizeof(data_buffer), "🎉 ¡HAS GANADO LA PARTIDA! 🎉\n");
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
        else if (puntos2 > objetivo)
        {
            snprintf(data_buffer, sizeof(data_buffer), "🎉 ¡HAS GANADO LA PARTIDA! 🎉\n");
            enviarMensaje(partida->jugadores[0].socket, data_buffer);

            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[0].username, sizeof(nombre_ganador) - 1);
            nombre_ganador[sizeof(nombre_ganador) - 1] = '\0';

            snprintf(data_buffer, sizeof(data_buffer), "😅 ¡Te has pasado! ¡%s ha ganado! 🎉\n", nombre_ganador);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
        else if (puntos1 == puntos2)
        {
            char nombre1[50], nombre2[50];
            strncpy(nombre1, partida->jugadores[0].username, sizeof(nombre1) - 1);
            nombre1[sizeof(nombre1) - 1] = '\0';
            strncpy(nombre2, partida->jugadores[1].username, sizeof(nombre2) - 1);
            nombre2[sizeof(nombre2) - 1] = '\0';

            snprintf(data_buffer, sizeof(data_buffer), "🤝 ¡EMPATE! Ambos habéis llegado a %d puntos.\n", puntos1);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
        else if (abs(objetivo - puntos1) < abs(objetivo - puntos2))
        {
            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[0].username, sizeof(nombre_ganador) - 1);
            nombre_ganador[sizeof(nombre_ganador) - 1] = '\0';

            snprintf(data_buffer, sizeof(data_buffer), "🎉 ¡JUGADOR %s HA GANADO LA PARTIDA! 🎉\n", nombre_ganador);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
        else
        {
            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[1].username, sizeof(nombre_ganador) - 1);
            nombre_ganador[sizeof(nombre_ganador) - 1] = '\0';

            snprintf(data_buffer, sizeof(data_buffer), "🎉 ¡JUGADOR %s HA GANADO LA PARTIDA! 🎉\n", nombre_ganador);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }

        // Enviar mensaje de victoria con opciones
        enviarMensaje(partida->jugadores[0].socket, MSG_VICTORIA);
        enviarMensaje(partida->jugadores[1].socket, MSG_VICTORIA);

        int index = partida - active_matches;
        eliminarPartida(index);
        actualizarEstadoServidor();
    }
    else
    {
        int plantadoIndex = partida->jugadores[0].plantado ? 0 : 1;
        int activoIndex = (plantadoIndex == 0) ? 1 : 0;

        char data_buffer[MSG_SIZE];
        snprintf(data_buffer, sizeof(data_buffer), "🛑 Te has plantado. Esperando a que el otro jugador se plante...\n");
        enviarMensaje(partida->jugadores[plantadoIndex].socket, data_buffer);

        snprintf(data_buffer, sizeof(data_buffer), "🎯 Tu oponente se ha plantado. ¡Sigue jugando!\n");
        enviarMensaje(partida->jugadores[activoIndex].socket, data_buffer);
    }
}

void actualizarEstadoServidor()
{
    system("clear");

    printf("======= ESTADO DEL SERVIDOR =======\n");
    printf("👤 Usuarios conectados y logueados: \n");
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        if (players[i].estado == 2)
        {
            printf("- %s (Socket: %d)\n", players[i].username, players[i].socket);
        }
    }

    printf("\n📊 Número total de jugadores logueados: %d\n", active_player_count);

    printf("\n🎮 Partidas activas: %d\n", match_count);
    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++)
    {
        Match *partida = &active_matches[i];

        if (partida->num_jugadores == 1)
        {
            printf("Match %d: Jugador [%s] esperando oponente...\n", i + 1, partida->jugadores[0].username);
        }
        else if (partida->num_jugadores == 2)
        {
            printf("Match %d: [%s (%d pts) vs %s (%d pts)] - Objetivo: %d - Turno: %d\n", i + 1,
                   partida->jugadores[0].username, partida->jugadores[0].puntuacion,
                   partida->jugadores[1].username, partida->jugadores[1].puntuacion,
                   partida->objetivo, partida->numero_turno);
        }
    }
    printf("===================================\n");
}

void eliminarPartida(int index)
{
    if (index < 0 || index >= match_count)
        return;

    // Restablecer los estados de los jugadores en esta partida
    for (int j = 0; j < active_matches[index].num_jugadores; j++)
    {
        int socket_jugador = active_matches[index].jugadores[j].socket;
        for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
        {
            if (players[i].socket == socket_jugador)
            {
                players[i].puntuacion = 0;
                players[i].no_tiradas_restantes = 3;
                players[i].plantado = 0;
                players[i].ultima_tirada = 0;
                break;
            }
        }
    }

    for (int i = index; i < match_count - 1; i++)
    {
        active_matches[i] = active_matches[i + 1];
    }
    match_count--;
}

void notificarRivalAbandono(int partidaIndex, int jugadorIndex)
{
    if (partidaIndex < 0 || partidaIndex >= match_count)
        return;

    Match *partida = &active_matches[partidaIndex];
    int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;

    enviarMensaje(partida->jugadores[oponenteIndex].socket, "😞 El rival ha abandonado. Fin de la partida.\n");
    enviarMensaje(partida->jugadores[oponenteIndex].socket, MSG_VICTORIA);
    eliminarPartida(partidaIndex);
    actualizarEstadoServidor();
}