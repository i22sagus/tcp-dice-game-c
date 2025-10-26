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

// Función MEJORADA para obtener la representación gráfica de un dado (ASCII mejorado)
char *obtenerDadoGrafico(int valor)
{
    static char dado[200];

    switch (valor)
    {
    case 1:
        snprintf(dado, sizeof(dado),
                 "┌─────────┐\n"
                 "│         │\n"
                 "│    ●    │\n"
                 "│         │\n"
                 "└─────────┘");
        break;
    case 2:
        snprintf(dado, sizeof(dado),
                 "┌─────────┐\n"
                 "│ ●       │\n"
                 "│         │\n"
                 "│       ● │\n"
                 "└─────────┘");
        break;
    case 3:
        snprintf(dado, sizeof(dado),
                 "┌─────────┐\n"
                 "│ ●       │\n"
                 "│    ●    │\n"
                 "│       ● │\n"
                 "└─────────┘");
        break;
    case 4:
        snprintf(dado, sizeof(dado),
                 "┌─────────┐\n"
                 "│ ●     ● │\n"
                 "│         │\n"
                 "│ ●     ● │\n"
                 "└─────────┘");
        break;
    case 5:
        snprintf(dado, sizeof(dado),
                 "┌─────────┐\n"
                 "│ ●     ● │\n"
                 "│    ●    │\n"
                 "│ ●     ● │\n"
                 "└─────────┘");
        break;
    case 6:
        snprintf(dado, sizeof(dado),
                 "┌─────────┐\n"
                 "│ ●     ● │\n"
                 "│ ●     ● │\n"
                 "│ ●     ● │\n"
                 "└─────────┘");
        break;
    default:
        snprintf(dado, sizeof(dado), "Dado inválido");
    }
    return dado;
}

// Función MEJORADA para mostrar dados UNO AL LADO DEL OTRO (como en los primeros ficheros)
char *obtenerDosDadosGraficos(int dado1, int dado2)
{
    static char dados[1000];
    
    // Obtener los gráficos de cada dado
    char *grafico1 = obtenerDadoGrafico(dado1);
    char *grafico2 = obtenerDadoGrafico(dado2);
    
    // Crear copias para procesar
    char copia1[200], copia2[200];
    strcpy(copia1, grafico1);
    strcpy(copia2, grafico2);
    
    // Arrays para almacenar las líneas
    char lineas1[5][30];
    char lineas2[5][30];
    
    // Procesar primer dado
    char *token = strtok(copia1, "\n");
    int i = 0;
    while (token != NULL && i < 5) {
        strncpy(lineas1[i], token, sizeof(lineas1[i]) - 1);
        lineas1[i][sizeof(lineas1[i]) - 1] = '\0';
        token = strtok(NULL, "\n");
        i++;
    }
    
    // Procesar segundo dado
    token = strtok(copia2, "\n");
    i = 0;
    while (token != NULL && i < 5) {
        strncpy(lineas2[i], token, sizeof(lineas2[i]) - 1);
        lineas2[i][sizeof(lineas2[i]) - 1] = '\0';
        token = strtok(NULL, "\n");
        i++;
    }
    
    // Combinar los dados lado a lado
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

        srand(time(NULL) + partida->numero_turno);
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

        char data_buffer[1500]; // Aumentado para los gráficos de dados

        // ENVIAR AL JUGADOR QUE TIRÓ - CON GRÁFICOS DE DADOS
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

        // Notificar al oponente - TAMBIÉN CON LOS DADOS
        int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;
        if (num_dados == 1)
        {
            char *dadoGrafico = obtenerDadoGrafico(dado1);
            snprintf(data_buffer, sizeof(data_buffer),
                     "\n"
                     "=================================\n"
                     "🎲 TU RIVAL HA TIRADO 1 DADO:\n"
                     "%s\n"
                     "📊 PUNTUACIÓN OBTENIDA EN ESTE TURNO: %d\n"
                     "=================================\n",
                     dadoGrafico, partida->jugadores[jugadorIndex].ultima_tirada);
        }
        else
        {
            char *dadosGraficos = obtenerDosDadosGraficos(dado1, dado2);
            snprintf(data_buffer, sizeof(data_buffer),
                     "\n"
                     "=================================\n"
                     "🎲 TU RIVAL HA TIRADO 2 DADOS:\n"
                     "%s\n"
                     "📊 PUNTUACIÓN OBTENIDA EN ESTE TURNO: %d\n"
                     "=================================\n",
                     dadosGraficos, partida->jugadores[jugadorIndex].ultima_tirada);
        }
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
            // Solo enviar turno si el siguiente jugador NO está plantado
            if (!partida->jugadores[partida->turno].plantado) {
                // Preparar el mensaje para el siguiente turno CON LIMPIEZA DE PANTALLA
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
            } else {
                // Si el siguiente jugador está plantado, seguir con el turno hasta que se plante
                enviarMensaje(partida->jugadores[partida->turno].socket, 
                             "⏳ Tu turno ha sido saltado porque estás plantado. Espera a que termine la partida.\n");
                // Buscar siguiente jugador no plantado
                int siguiente_turno = (partida->turno + 1) % partida->num_jugadores;
                int intentos = 0;
                while (partida->jugadores[siguiente_turno].plantado && intentos < partida->num_jugadores) {
                    siguiente_turno = (siguiente_turno + 1) % partida->num_jugadores;
                    intentos++;
                }
                
                if (intentos < partida->num_jugadores) {
                    partida->turno = siguiente_turno;
                    partida->numero_turno++;
                    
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
                } else {
                    // Todos están plantados
                    verificarFinPartida(partida);
                }
            }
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

        // Solo enviar turno si el siguiente jugador NO está plantado
        if (!partida->jugadores[partida->turno].plantado) {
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
        } else {
            // Si el siguiente jugador está plantado, buscar siguiente no plantado
            int siguiente_turno = (partida->turno + 1) % partida->num_jugadores;
            int intentos = 0;
            while (partida->jugadores[siguiente_turno].plantado && intentos < partida->num_jugadores) {
                siguiente_turno = (siguiente_turno + 1) % partida->num_jugadores;
                intentos++;
            }
            
            if (intentos < partida->num_jugadores) {
                partida->turno = siguiente_turno;
                partida->numero_turno++;
                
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
            } else {
                // Todos están plantados
                verificarFinPartida(partida);
            }
        }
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
        
        char data_buffer[MSG_SIZE];
        snprintf(data_buffer, sizeof(data_buffer), 
                 "🛑 Te has plantado con %d puntos. Espera a que el otro jugador se plante.\n",
                 partida->jugadores[jugadorIndex].puntuacion);
        enviarMensaje(socket, data_buffer);

        // Notificar al oponente
        int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;
        snprintf(data_buffer, sizeof(data_buffer),
                 "🎯 Tu oponente %s se ha plantado con %d puntos.\n",
                 partida->jugadores[jugadorIndex].username,
                 partida->jugadores[jugadorIndex].puntuacion);
        enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);

        // Si es el turno del jugador que se planta, buscar siguiente jugador no plantado
        if (partida->turno == jugadorIndex) {
            int siguiente_turno = (jugadorIndex + 1) % partida->num_jugadores;
            int intentos = 0;
            while (partida->jugadores[siguiente_turno].plantado && intentos < partida->num_jugadores) {
                siguiente_turno = (siguiente_turno + 1) % partida->num_jugadores;
                intentos++;
            }
            
            if (intentos < partida->num_jugadores) {
                partida->turno = siguiente_turno;
                partida->numero_turno++;
                
                snprintf(data_buffer, sizeof(data_buffer),
                         "\033[2J\033[H=== TURNO %d ===\n"
                         "🎲 ¡ES TU TURNO! 🎲\n"
                         "📊 Tu puntuación: %d\n"
                         "🎯 Puntuación objetivo: %d\n"
                         "👤 Tu rival se ha plantado con: %d puntos\n"
                         "🍀 ¡Buena suerte!\n",
                         partida->numero_turno,
                         partida->jugadores[partida->turno].puntuacion,
                         partida->objetivo,
                         partida->jugadores[jugadorIndex].puntuacion);
                enviarMensaje(partida->jugadores[partida->turno].socket, data_buffer);
                enviarMenuTurno(partida, partida->turno);
            }
        }

        verificarFinPartida(partida);
    }
}

// Función COMPLETAMENTE CORREGIDA para determinar el ganador
void verificarFinPartida(Match *partida)
{
    // Verificar si ambos jugadores están plantados
    int jugadores_plantados = 0;
    for (int i = 0; i < partida->num_jugadores; i++) {
        if (partida->jugadores[i].plantado) {
            jugadores_plantados++;
        }
    }
    
    if (jugadores_plantados == partida->num_jugadores) {
        // AMBOS JUGADORES PLANTADOS - DETERMINAR GANADOR
        
        int puntos1 = partida->jugadores[0].puntuacion;
        int puntos2 = partida->jugadores[1].puntuacion;
        int objetivo = partida->objetivo;
        
        char mensaje_ganador[800];
        char mensaje_perdedor[800];
        
        // Determinar quién es el ganador
        int ganador = -1;
        
        // Caso 1: Ambos se pasaron - nadie gana
        if (puntos1 > objetivo && puntos2 > objetivo) {
            // Mensaje para ambos: empate negativo
            snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                     "\n🏆 PARTIDA TERMINADA 🏆\n"
                     "=================================\n"
                     "😅 ¡AMBOS OS HABÉIS PASADO!\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d\n"
                     "📊 Puntuación rival: %d\n"
                     "❌ No hay ganador\n"
                     "=================================\n",
                     objetivo, puntos1, puntos2);
            
            enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
            enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
        }
        // Caso 2: Solo jugador 1 se pasó - jugador 2 gana
        else if (puntos1 > objetivo) {
            // Mensaje para PERDEDOR (jugador 1)
            snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                     "\n🏆 PARTIDA TERMINADA 🏆\n"
                     "=================================\n"
                     "😞 ¡HAS PERDIDO!\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d ❌ (Te pasaste)\n"
                     "📊 Puntuación ganador: %d\n"
                     "🎉 Ganador: %s\n"
                     "=================================\n",
                     objetivo, puntos1, puntos2, partida->jugadores[1].username);
            
            // Mensaje para GANADOR (jugador 2)
            snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                     "\n🏆 PARTIDA TERMINADA 🏆\n"
                     "=================================\n"
                     "🎉 ¡HAS GANADO! 🎉\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d ✅\n"
                     "📊 Puntuación perdedor: %d\n"
                     "✨ ¡Felicidades %s!\n"
                     "=================================\n",
                     objetivo, puntos2, puntos1, partida->jugadores[1].username);
            
            enviarMensaje(partida->jugadores[0].socket, mensaje_perdedor);
            enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
        }
        // Caso 3: Solo jugador 2 se pasó - jugador 1 gana
        else if (puntos2 > objetivo) {
            // Mensaje para GANADOR (jugador 1)
            snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                     "\n🏆 PARTIDA TERMINADA 🏆\n"
                     "=================================\n"
                     "🎉 ¡HAS GANADO! 🎉\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d ✅\n"
                     "📊 Puntuación perdedor: %d\n"
                     "✨ ¡Felicidades %s!\n"
                     "=================================\n",
                     objetivo, puntos1, puntos2, partida->jugadores[0].username);
            
            // Mensaje para PERDEDOR (jugador 2)
            snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                     "\n🏆 PARTIDA TERMINADA 🏆\n"
                     "=================================\n"
                     "😞 ¡HAS PERDIDO!\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d ❌ (Te pasaste)\n"
                     "📊 Puntuación ganador: %d\n"
                     "🎉 Ganador: %s\n"
                     "=================================\n",
                     objetivo, puntos2, puntos1, partida->jugadores[0].username);
            
            enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
            enviarMensaje(partida->jugadores[1].socket, mensaje_perdedor);
        }
        // Caso 4: Ambos por debajo del objetivo - gana el que tiene más puntos
        else {
            if (puntos1 > puntos2) {
                // Jugador 1 gana
                snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                         "\n🏆 PARTIDA TERMINADA 🏆\n"
                         "=================================\n"
                         "🎉 ¡HAS GANADO! 🎉\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d ✅\n"
                         "📊 Puntuación perdedor: %d\n"
                         "✨ ¡Felicidades %s!\n"
                         "=================================\n",
                         objetivo, puntos1, puntos2, partida->jugadores[0].username);
                
                snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                         "\n🏆 PARTIDA TERMINADA 🏆\n"
                         "=================================\n"
                         "😞 ¡HAS PERDIDO!\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación ganador: %d\n"
                         "🎉 Ganador: %s\n"
                         "=================================\n",
                         objetivo, puntos2, puntos1, partida->jugadores[0].username);
                
                enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
                enviarMensaje(partida->jugadores[1].socket, mensaje_perdedor);
            }
            else if (puntos2 > puntos1) {
                // Jugador 2 gana
                snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                         "\n🏆 PARTIDA TERMINADA 🏆\n"
                         "=================================\n"
                         "🎉 ¡HAS GANADO! 🎉\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d ✅\n"
                         "📊 Puntuación perdedor: %d\n"
                         "✨ ¡Felicidades %s!\n"
                         "=================================\n",
                         objetivo, puntos2, puntos1, partida->jugadores[1].username);
                
                snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                         "\n🏆 PARTIDA TERMINADA 🏆\n"
                         "=================================\n"
                         "😞 ¡HAS PERDIDO!\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación ganador: %d\n"
                         "🎉 Ganador: %s\n"
                         "=================================\n",
                         objetivo, puntos1, puntos2, partida->jugadores[1].username);
                
                enviarMensaje(partida->jugadores[0].socket, mensaje_perdedor);
                enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
            }
            else {
                // Empate exacto
                snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                         "\n🏆 PARTIDA TERMINADA 🏆\n"
                         "=================================\n"
                         "🤝 ¡EMPATE!\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación rival: %d\n"
                         "¡Ambos igual de buenos!\n"
                         "=================================\n",
                         objetivo, puntos1, puntos2);
                
                enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
                enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
            }
        }
        
        // Enviar opciones post-partida a AMBOS
        enviarMensaje(partida->jugadores[0].socket, MSG_VICTORIA);
        enviarMensaje(partida->jugadores[1].socket, MSG_VICTORIA);
        
        // Eliminar partida
        int index = partida - active_matches;
        eliminarPartida(index);
        actualizarEstadoServidor();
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

    printf("\n🎮 Partidas activas: %d/%d\n", match_count, MAX_PARTIDAS);
    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++)
    {
        Match *partida = &active_matches[i];

        if (partida->num_jugadores == 1)
        {
            printf("Match %d: Jugador [%s] esperando oponente...\n", i + 1, partida->jugadores[0].username);
        }
        else if (partida->num_jugadores == 2)
        {
            printf("Match %d: [%s (%d pts%s) vs %s (%d pts%s)] - Objetivo: %d - Turno: %d\n", i + 1,
                   partida->jugadores[0].username, partida->jugadores[0].puntuacion,
                   partida->jugadores[0].plantado ? ", PLANTADO" : "",
                   partida->jugadores[1].username, partida->jugadores[1].puntuacion,
                   partida->jugadores[1].plantado ? ", PLANTADO" : "",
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
    
    // Determinar ganador basado en puntuaciones
    int puntosAbandonador = partida->jugadores[jugadorIndex].puntuacion;
    int puntosGanador = partida->jugadores[oponenteIndex].puntuacion;
    int objetivo = partida->objetivo;
    
    char data_buffer[MSG_SIZE];
    
    if (puntosGanador <= objetivo) {
        // El jugador restante gana automáticamente si no se pasó
        snprintf(data_buffer, sizeof(data_buffer),
                 "\n🏆 ¡HAS GANADO LA PARTIDA! 🏆\n"
                 "Tu rival ha abandonado.\n"
                 "🎯 Objetivo: %d\n"
                 "📊 Tu puntuación: %d\n"
                 "✨ ¡Felicidades %s!\n",
                 objetivo, puntosGanador, partida->jugadores[oponenteIndex].username);
    } else {
        // Ambos perdieron (el ganador también se pasó)
        snprintf(data_buffer, sizeof(data_buffer),
                 "\n😞 El rival ha abandonado, pero te habías pasado del objetivo.\n"
                 "🎯 Objetivo: %d\n"
                 "📊 Tu puntuación: %d\n"
                 "❌ No hay ganador en esta partida.\n",
                 objetivo, puntosGanador);
    }
    
    enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);
    enviarMensaje(partida->jugadores[oponenteIndex].socket, MSG_VICTORIA);
    
    eliminarPartida(partidaIndex);
    actualizarEstadoServidor();
}