#include "servidor.h"
#include <string.h>

// Función para enviar mensajes (añadir esta función)
void enviarMensaje(int socket, const char *mensaje) {
    send(socket, mensaje, strlen(mensaje), 0);
}

// Función para obtener la representación gráfica de un dado
char* obtenerDadoGrafico(int valor) {
    static char dado[200];
    
    switch (valor) {
        case 1:
            snprintf(dado, sizeof(dado),
                "+++++++++\n"
                "+       +\n"
                "+   *   +\n"
                "+       +\n"
                "+++++++++");
            break;
        case 2:
            snprintf(dado, sizeof(dado),
                "+++++++++\n"
                "+   *   +\n"
                "+       +\n"
                "+   *   +\n"
                "+++++++++");
            break;
        case 3:
            snprintf(dado, sizeof(dado),
                "+++++++++\n"
                "+   *   +\n"
                "+   *   +\n"
                "+   *   +\n"
                "+++++++++");
            break;
        case 4:
            snprintf(dado, sizeof(dado),
                "+++++++++\n"
                "+ *   * +\n"
                "+       +\n"
                "+ *   * +\n"
                "+++++++++");
            break;
        case 5:
            snprintf(dado, sizeof(dado),
                "+++++++++\n"
                "+ *   * +\n"
                "+   *   +\n"
                "+ *   * +\n"
                "+++++++++");
            break;
        case 6:
            snprintf(dado, sizeof(dado),
                "+++++++++\n"
                "+ *   * +\n"
                "+ *   * +\n"
                "+ *   * +\n"
                "+++++++++");
            break;
        default:
            snprintf(dado, sizeof(dado), "Dado inválido");
    }
    return dado;
}

// Función para obtener la representación gráfica de dos dados
char* obtenerDosDadosGraficos(int dado1, int dado2) {
    static char dados[1000];
    
    char* grafico1 = obtenerDadoGrafico(dado1);
    char* grafico2 = obtenerDadoGrafico(dado2);
    
    char line1[100] = "", line2[100] = "", line3[100] = "", line4[100] = "", line5[100] = "";
    char line1_2[100] = "", line2_2[100] = "", line3_2[100] = "", line4_2[100] = "", line5_2[100] = "";
    
    if (grafico1) {
        char* temp = strdup(grafico1);
        char* lines[5];
        lines[0] = strtok(temp, "\n");
        for (int i = 1; i < 5; i++) {
            lines[i] = strtok(NULL, "\n");
        }
        if (lines[0]) strncpy(line1, lines[0], sizeof(line1)-1);
        if (lines[1]) strncpy(line2, lines[1], sizeof(line2)-1);
        if (lines[2]) strncpy(line3, lines[2], sizeof(line3)-1);
        if (lines[3]) strncpy(line4, lines[3], sizeof(line4)-1);
        if (lines[4]) strncpy(line5, lines[4], sizeof(line5)-1);
        free(temp);
    }
    
    if (grafico2) {
        char* temp = strdup(grafico2);
        char* lines[5];
        lines[0] = strtok(temp, "\n");
        for (int i = 1; i < 5; i++) {
            lines[i] = strtok(NULL, "\n");
        }
        if (lines[0]) strncpy(line1_2, lines[0], sizeof(line1_2)-1);
        if (lines[1]) strncpy(line2_2, lines[1], sizeof(line2_2)-1);
        if (lines[2]) strncpy(line3_2, lines[2], sizeof(line3_2)-1);
        if (lines[3]) strncpy(line4_2, lines[3], sizeof(line4_2)-1);
        if (lines[4]) strncpy(line5_2, lines[4], sizeof(line5_2)-1);
        free(temp);
    }
    
    snprintf(dados, sizeof(dados),
        "%.90s   %.90s\n"
        "%.90s   %.90s\n"
        "%.90s   %.90s\n"
        "%.90s   %.90s\n"
        "%.90s   %.90s",
        line1, line1_2,
        line2, line2_2,
        line3, line3_2,
        line4, line4_2,
        line5, line5_2);
    
    return dados;
}

void InitializeDataBase(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf("No se encuentra la base de datos, creando Datos.txt\n");
        file = fopen(filename, "w");
        if (file == NULL) {
            perror("Error al crear la base de datos");
            return;
        }
        fclose(file);
        file = fopen(filename, "r");
    }

    player_count = 0;
    while (fscanf(file, "%s %s", players[player_count].username, players[player_count].contraseña) != EOF) {
        players[player_count].estado = 0;
        players[player_count].socket = -1;
        players[player_count].puntuacion = 0;
        players[player_count].no_tiradas_restantes = 3;
        players[player_count].plantado = 0;
        player_count++;
        if (player_count >= MAX_CLIENTS) break;
    }
    fclose(file);
}

void UpdateDataBase(Player players[], int player_count) {
    FILE *file = fopen("Datos.txt", "w");
    if (file == NULL) {
        perror("Error al guardar la base de datos");
        return;
    }
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++) {
        fprintf(file, "%s %s\n", players[i].username, players[i].contraseña);
    }
    fclose(file);
}

int buscarUsuario(const char *usuario) {
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++) {
        if (strcmp(players[i].username, usuario) == 0) {
            return i;
        }
    }
    return -1;
}

int buscarUsuarioPorSocket(int socket) {
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++) {
        if (players[i].socket == socket) {
            return i;
        }
    }
    return -1;
}

void agregarUsuarioLogueado(Player user) {
    if (active_player_count < MAX_CLIENTS) {
        ActivePlayers[active_player_count++] = user;
    }
}

void salirCliente(int socket, fd_set *input_fds, int *numClientes, int arrayClientes[]) {
    close(socket);
    FD_CLR(socket, input_fds);

    for (int i = 0; i < *numClientes; i++) {
        if (arrayClientes[i] == socket) {
            for (int j = i; j < *numClientes - 1; j++) {
                arrayClientes[j] = arrayClientes[j + 1];
            }
            (*numClientes)--;
            break;
        }
    }

    for (int i = 0; i < active_player_count && i < MAX_CLIENTS; i++) {
        if (ActivePlayers[i].socket == socket) {
            for (int j = i; j < active_player_count - 1; j++) {
                ActivePlayers[j] = ActivePlayers[j + 1];
            }
            active_player_count--;
            break;
        }
    }

    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++) {
        if (players[i].socket == socket) {
            players[i].estado = 0;
            players[i].socket = -1;
            players[i].puntuacion = 0;
            players[i].no_tiradas_restantes = 3;
            players[i].plantado = 0;
            break;
        }
    }

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++) {
        for (int j = 0; j < MAX_JUGADORES; j++) {
            if (active_matches[i].jugadores[j].socket == socket) {
                if (active_matches[i].num_jugadores == 1) {
                    eliminarPartida(i);
                } else if (active_matches[i].num_jugadores == 2) {
                    notificarRivalAbandono(i, j);
                }
                break;
            }
        }
    }
    actualizarEstadoServidor();
}

void manejador(int signum) {
    printf("\nServidor apagado\n");
    exit(0);
}

int generarObjetivo() {
    srand(time(NULL));
    return rand() % 141 + 60;
}

void iniciarPartida(int socket) {
    if (match_count < MAX_PARTIDAS) {
        int userIndex = buscarUsuarioPorSocket(socket);
        if (userIndex == -1) {
            enviarMensaje(socket, "-Err. Usuario no encontrado.\n");
            return;
        }

        if (match_count == 0 || active_matches[match_count - 1].num_jugadores == MAX_JUGADORES) {
            Match nuevaPartida;
            nuevaPartida.num_jugadores = 1;
            nuevaPartida.jugador_actual = 0;
            nuevaPartida.partida_iniciada = 0;
            nuevaPartida.turno = 0;

            nuevaPartida.jugadores[0] = players[userIndex];
            nuevaPartida.jugadores[0].puntuacion = 0;
            nuevaPartida.jugadores[0].no_tiradas_restantes = 3;
            nuevaPartida.jugadores[0].plantado = 0;

            active_matches[match_count] = nuevaPartida;
            match_count++;

            enviarMensaje(socket, "+Ok. Esperando otro jugador.\n");
        } else {
            Match *partida = &active_matches[match_count - 1];
            
            partida->jugadores[1] = players[userIndex];
            partida->jugadores[1].puntuacion = 0;
            partida->jugadores[1].no_tiradas_restantes = 3;
            partida->jugadores[1].plantado = 0;

            partida->num_jugadores = MAX_JUGADORES;
            partida->partida_iniciada = 1;
            partida->objetivo = generarObjetivo();
            partida->turno = 0;

            char data_buffer[MSG_SIZE];

            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Empieza la partida. NÚMERO OBJETIVO: [%d]\n", partida->objetivo);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);

            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Es tu turno. Tu puntuación: %d. Número objetivo: %d\n", 
                    partida->jugadores[0].puntuacion, partida->objetivo);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);

            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Espera tu turno. Tu puntuación: %d. Número objetivo: %d\n", 
                    partida->jugadores[1].puntuacion, partida->objetivo);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
    } else {
        enviarMensaje(socket, "-Err. No se pueden iniciar más partidas.\n");
    }
}

void tirarDados(int socket, int num_dados) {
    int partidaIndex = -1;

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++) {
        for (int j = 0; j < MAX_JUGADORES; j++) {
            if (active_matches[i].jugadores[j].socket == socket) {
                partidaIndex = i;
                break;
            }
        }
    }

    if (partidaIndex != -1) {
        Match *partida = &active_matches[partidaIndex];
        int jugadorIndex = (partida->jugadores[0].socket == socket) ? 0 : 1;

        if (partida->turno != jugadorIndex) {
            enviarMensaje(socket, "-Err. No es tu turno.\n");
            return;
        }

        if (partida->jugadores[jugadorIndex].plantado) {
            enviarMensaje(socket, "-Err. Ya te has plantado.\n");
            return;
        }

        if (partida->jugadores[jugadorIndex].puntuacion >= partida->objetivo) {
            enviarMensaje(socket, "-Err. Excedido el valor del objetivo. Debes plantarte.\n");
            return;
        }

        srand(time(NULL));
        int dado1 = rand() % 6 + 1;
        int dado2 = 0;
        int suma = dado1;

        if (num_dados == 2) {
            dado2 = rand() % 6 + 1;
            suma = dado1 + dado2;
        }

        partida->jugadores[jugadorIndex].puntuacion += suma;

        char data_buffer[MSG_SIZE];
        
        if (num_dados == 1) {
            char* dadoGrafico = obtenerDadoGrafico(dado1);
            snprintf(data_buffer, sizeof(data_buffer), 
                "+Ok. Has tirado 1 dado:\n%s\n"
                "Valor: %d\n"
                "PUNTUACIÓN TOTAL: %d\n", 
                dadoGrafico, dado1, partida->jugadores[jugadorIndex].puntuacion);
        } else {
            char* dadosGraficos = obtenerDosDadosGraficos(dado1, dado2);
            snprintf(data_buffer, sizeof(data_buffer), 
                "+Ok. Has tirado 2 dados:\n%s\n"
                "Valores: %d + %d = %d\n"
                "PUNTUACIÓN TOTAL: %d\n", 
                dadosGraficos, dado1, dado2, suma, partida->jugadores[jugadorIndex].puntuacion);
        }
        enviarMensaje(socket, data_buffer);

        // Notificar al oponente
        int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;
        if (num_dados == 1) {
            snprintf(data_buffer, sizeof(data_buffer), 
                "El oponente ha tirado 1 dado:\n%s\n"
                "Valor: %d\n"
                "PUNTUACIÓN TOTAL DEL OPONENTE: %d\n", 
                obtenerDadoGrafico(dado1), dado1, partida->jugadores[jugadorIndex].puntuacion);
        } else {
            snprintf(data_buffer, sizeof(data_buffer), 
                "El oponente ha tirado 2 dados:\n%s\n"
                "Valores: %d + %d = %d\n"
                "PUNTUACIÓN TOTAL DEL OPONENTE: %d\n", 
                obtenerDosDadosGraficos(dado1, dado2), dado1, dado2, suma, partida->jugadores[jugadorIndex].puntuacion);
        }
        enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);

        // Cambiar turno
        partida->turno = oponenteIndex;

        if (partida->jugadores[jugadorIndex].puntuacion > partida->objetivo) {
            enviarMensaje(socket, "-Err. Te has pasado del objetivo. Te has plantado automáticamente.\n");
            partida->jugadores[jugadorIndex].plantado = 1;
            verificarFinPartida(partida);
        } else {
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Es tu turno. Tu puntuación: %d. Número objetivo: %d\n", 
                    partida->jugadores[oponenteIndex].puntuacion, partida->objetivo);
            enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);
        }
    }
}

void noTirarDados(int socket) {
    int partidaIndex = -1;

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++) {
        for (int j = 0; j < MAX_JUGADORES; j++) {
            if (active_matches[i].jugadores[j].socket == socket) {
                partidaIndex = i;
                break;
            }
        }
    }

    if (partidaIndex != -1) {
        Match *partida = &active_matches[partidaIndex];
        int jugadorIndex = (partida->jugadores[0].socket == socket) ? 0 : 1;

        if (partida->turno != jugadorIndex) {
            enviarMensaje(socket, "-Err. No es tu turno.\n");
            return;
        }

        if (partida->jugadores[jugadorIndex].no_tiradas_restantes <= 0) {
            enviarMensaje(socket, "-Err. No te quedan pases.\n");
            return;
        }

        partida->jugadores[jugadorIndex].no_tiradas_restantes--;
        partida->turno = (jugadorIndex == 0) ? 1 : 0;

        char data_buffer[MSG_SIZE];
        snprintf(data_buffer, sizeof(data_buffer), "+Ok. Has pasado el turno. Te quedan %d pases.\n", 
                partida->jugadores[jugadorIndex].no_tiradas_restantes);
        enviarMensaje(socket, data_buffer);

        snprintf(data_buffer, sizeof(data_buffer), "+Ok. Es tu turno. Tu puntuación: %d. Número objetivo: %d\n", 
                partida->jugadores[partida->turno].puntuacion, partida->objetivo);
        enviarMensaje(partida->jugadores[partida->turno].socket, data_buffer);
    }
}

void plantarse(int socket) {
    int partidaIndex = -1;

    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++) {
        for (int j = 0; j < MAX_JUGADORES; j++) {
            if (active_matches[i].jugadores[j].socket == socket) {
                partidaIndex = i;
                break;
            }
        }
    }

    if (partidaIndex != -1) {
        Match *partida = &active_matches[partidaIndex];
        int jugadorIndex = (partida->jugadores[0].socket == socket) ? 0 : 1;

        partida->jugadores[jugadorIndex].plantado = 1;
        enviarMensaje(socket, "+Ok. Te has plantado.\n");

        // Si es el turno del jugador que se planta, pasar turno
        if (partida->turno == jugadorIndex) {
            partida->turno = (jugadorIndex == 0) ? 1 : 0;
            
            char data_buffer[MSG_SIZE];
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Es tu turno. Tu puntuación: %d. Número objetivo: %d\n", 
                    partida->jugadores[partida->turno].puntuacion, partida->objetivo);
            enviarMensaje(partida->jugadores[partida->turno].socket, data_buffer);
        }

        verificarFinPartida(partida);
    }
}

void verificarFinPartida(Match *partida) {
    if (partida->jugadores[0].plantado && partida->jugadores[1].plantado) {
        int puntos1 = partida->jugadores[0].puntuacion;
        int puntos2 = partida->jugadores[1].puntuacion;
        int objetivo = partida->objetivo;

        char data_buffer[600]; // Buffer más grande para mensajes largos

        if (puntos1 > objetivo && puntos2 > objetivo) {
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Ambos jugadores se excedieron. Es un empate.\n");
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        } else if (puntos1 > objetivo) {
            // Limitar el nombre de usuario para evitar truncamiento
            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[1].username, sizeof(nombre_ganador)-1);
            nombre_ganador[sizeof(nombre_ganador)-1] = '\0';
            
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Te excediste. %s ha ganado.\n", nombre_ganador);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Has ganado la partida.\n");
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        } else if (puntos2 > objetivo) {
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Has ganado la partida.\n");
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            
            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[0].username, sizeof(nombre_ganador)-1);
            nombre_ganador[sizeof(nombre_ganador)-1] = '\0';
            
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Te excediste. %s ha ganado.\n", nombre_ganador);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        } else if (puntos1 == puntos2) {
            // Limitar nombres para evitar truncamiento
            char nombre1[50], nombre2[50];
            strncpy(nombre1, partida->jugadores[0].username, sizeof(nombre1)-1);
            nombre1[sizeof(nombre1)-1] = '\0';
            strncpy(nombre2, partida->jugadores[1].username, sizeof(nombre2)-1);
            nombre2[sizeof(nombre2)-1] = '\0';
            
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Jugador %s y Jugador %s habéis empatado la partida.\n", 
                    nombre1, nombre2);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        } else if (abs(objetivo - puntos1) < abs(objetivo - puntos2)) {
            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[0].username, sizeof(nombre_ganador)-1);
            nombre_ganador[sizeof(nombre_ganador)-1] = '\0';
            
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Jugador %s ha ganado la partida.\n", nombre_ganador);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        } else {
            char nombre_ganador[50];
            strncpy(nombre_ganador, partida->jugadores[1].username, sizeof(nombre_ganador)-1);
            nombre_ganador[sizeof(nombre_ganador)-1] = '\0';
            
            snprintf(data_buffer, sizeof(data_buffer), "+Ok. Jugador %s ha ganado la partida.\n", nombre_ganador);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }

        int index = partida - active_matches;
        eliminarPartida(index);
        actualizarEstadoServidor();
    } else {
        int plantadoIndex = partida->jugadores[0].plantado ? 0 : 1;
        int activoIndex = (plantadoIndex == 0) ? 1 : 0;
        
        char data_buffer[MSG_SIZE];
        snprintf(data_buffer, sizeof(data_buffer), "+Ok. Esperando que finalice el otro jugador.\n");
        enviarMensaje(partida->jugadores[plantadoIndex].socket, data_buffer);
        
        snprintf(data_buffer, sizeof(data_buffer), "Tu oponente se ha plantado. Continúa jugando.\n");
        enviarMensaje(partida->jugadores[activoIndex].socket, data_buffer);
    }
}

void actualizarEstadoServidor() {
    system("clear");

    printf("======= Estado del Servidor =======\n");
    printf("Usuarios conectados y logueados: \n");
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++) {
        if (players[i].estado == 2) {
            printf("- %s (Socket: %d)\n", players[i].username, players[i].socket);
        }
    }

    printf("\nNúmero total de jugadores logueados: %d\n", active_player_count);

    printf("\nPartidas activas: %d\n", match_count);
    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++) {
        Match *partida = &active_matches[i];

        if (partida->num_jugadores == 1) {
            printf("Match %d: Jugador [%s] esperando oponente...\n", i + 1, partida->jugadores[0].username);
        } else if (partida->num_jugadores == 2) {
            printf("Match %d: Jugadores [%s (%d pts), %s (%d pts)] - Objetivo: %d\n", i + 1, 
                   partida->jugadores[0].username, partida->jugadores[0].puntuacion,
                   partida->jugadores[1].username, partida->jugadores[1].puntuacion,
                   partida->objetivo);
        }
    }
    printf("===================================\n");
}

void eliminarPartida(int index) {
    if (index < 0 || index >= match_count) return;
    
    for (int i = index; i < match_count - 1; i++) {
        active_matches[i] = active_matches[i + 1];
    }
    match_count--;
}

void notificarRivalAbandono(int partidaIndex, int jugadorIndex) {
    if (partidaIndex < 0 || partidaIndex >= match_count) return;
    
    Match *partida = &active_matches[partidaIndex];
    int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;

    enviarMensaje(partida->jugadores[oponenteIndex].socket, "-Err. El rival ha abandonado. Fin de la partida.\n");
    eliminarPartida(partidaIndex);
    actualizarEstadoServidor();
}