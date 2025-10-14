#include "servidor.h"

Card baraja[52];
int indiceCarta = 0;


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
        player_count++;
    }
    fclose(file);
}

void UpdateDataBase(Player players[], int player_count) {
    FILE *file = fopen("Datos.txt", "w");
    if (file == NULL) {
        perror("Error al guardar la base de datos");
        return;
    }
    for (int i = 0; i < player_count; i++) {
        fprintf(file, "%s %s\n", players[i].username, players[i].contraseña);
    }
    fclose(file);
}

int buscarUsuario(const char *usuario) {
    for (int i = 0; i < player_count; i++) {
        if (strcmp(players[i].username, usuario) == 0) {
            return i;
        }
    }
    return -1;
}

int buscarUsuarioPorSocket(int socket) {
    for (int i = 0; i < player_count; i++) {
        if (players[i].socket == socket) {
            return i;
        }
    }
    return -1;
}

void agregarUsuarioLogueado(Player user) {
    ActivePlayers[active_player_count++] = user;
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

    for (int i = 0; i < active_player_count; i++) {
        if (ActivePlayers[i].socket == socket) {
            for (int j = i; j < active_player_count - 1; j++) {
                ActivePlayers[j] = ActivePlayers[j + 1];
            }
            active_player_count--;
            break;
        }
    }

    for (int i = 0; i < player_count; i++) {
        if (players[i].socket == socket) {
            players[i].estado = 0;
            players[i].socket = -1;
            break;
        }
    }

    for (int i = 0; i < match_count; i++) {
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

void barajarCartas() {
    const char *palos[] = {"Picas", "Corazones", "Treboles", "Diamantes"};
    int indice = 0;

    for (int i = 0; i < 4; i++) {
        for (int j = 1; j <= 13; j++) {
            baraja[indice].valor = j;
            strcpy(baraja[indice].palo, palos[i]);
            baraja[indice].usada = 0;
            indice++;
        }
    }

    srand(time(NULL));
    for (int i = 0; i < 52; i++) {
        int j = rand() % 52;
        Card temp = baraja[i];
        baraja[i] = baraja[j];
        baraja[j] = temp;
    }

    indiceCarta = 0;
}



Card robarCarta() {
    while (baraja[indiceCarta].usada) {
        indiceCarta++;
        if (indiceCarta >= 52) {
            barajarCartas();
            indiceCarta = 0;
        }
    }

    baraja[indiceCarta].usada = 1;
    return baraja[indiceCarta++];
}



int calcularPuntuacion(Card cartas[], int num_cartas) {
    int puntos = 0, ases = 0;
    for (int i = 0; i < num_cartas; i++) {
        if (cartas[i].valor > 10) {
            puntos += 10;
        } else if (cartas[i].valor == 1) {
            ases++;
            puntos += 11;
        } else {
            puntos += cartas[i].valor;
        }
    }
    while (puntos > 21 && ases > 0) {
        puntos -= 10;
        ases--;
    }
    return puntos;
}

void iniciarPartida(int socket) {
    if (match_count < MAX_PARTIDAS) {
        barajarCartas();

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
            nuevaPartida.terminado[0] = 0;
            nuevaPartida.terminado[1] = 0;

            nuevaPartida.jugadores[0] = players[userIndex];
            nuevaPartida.jugadores[0].num_cartas = 2;
            nuevaPartida.cartas_jugadores[0][0] = robarCarta();
            nuevaPartida.cartas_jugadores[0][1] = robarCarta();
            nuevaPartida.jugadores[0].puntuacion = calcularPuntuacion(nuevaPartida.cartas_jugadores[0], 2);

            strcpy(nuevaPartida.jugadores[0].username, players[userIndex].username);

            active_matches[match_count] = nuevaPartida;
            match_count++;

            enviarMensaje(socket, "+Ok. Esperando otro jugador.\n");
        } else {

            Match *partida = &active_matches[match_count - 1];
            
            partida->jugadores[1] = players[userIndex];
            partida->jugadores[1].num_cartas = 2;
            partida->cartas_jugadores[1][0] = robarCarta();
            partida->cartas_jugadores[1][1] = robarCarta();
            partida->jugadores[1].puntuacion = calcularPuntuacion(partida->cartas_jugadores[1], 2);

            strcpy(partida->jugadores[1].username, players[userIndex].username);

            partida->num_jugadores = MAX_JUGADORES;
            partida->partida_iniciada = 1;

            char data_buffer[MSG_SIZE];

            sprintf(data_buffer,
                    "+Ok. Empieza la partida. TUS-CARTAS: [%s, %d] [%s, %d]. PUNTOS: %d. "
                    "OPONENTE: [%s, %d]\n",
                    partida->cartas_jugadores[0][0].palo, partida->cartas_jugadores[0][0].valor,
                    partida->cartas_jugadores[0][1].palo, partida->cartas_jugadores[0][1].valor,
                    partida->jugadores[0].puntuacion,
                    partida->cartas_jugadores[1][0].palo, partida->cartas_jugadores[1][0].valor);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);

            sprintf(data_buffer,
                    "+Ok. Empieza la partida. TUS-CARTAS: [%s, %d] [%s, %d]. PUNTOS: %d. "
                    "OPONENTE: [%s, %d]\n",
                    partida->cartas_jugadores[1][0].palo, partida->cartas_jugadores[1][0].valor,
                    partida->cartas_jugadores[1][1].palo, partida->cartas_jugadores[1][1].valor,
                    partida->jugadores[1].puntuacion,
                    partida->cartas_jugadores[0][0].palo, partida->cartas_jugadores[0][0].valor);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);
        }
    } else {
        enviarMensaje(socket, "-Err. No se pueden iniciar más partidas.\n");
    }
}




void pedirCarta(int socket) {
    int partidaIndex = -1;

    for (int i = 0; i < match_count; i++) {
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

        Card nueva = robarCarta();
        partida->cartas_jugadores[jugadorIndex][partida->jugadores[jugadorIndex].num_cartas++] = nueva;
        partida->jugadores[jugadorIndex].puntuacion = calcularPuntuacion(
            partida->cartas_jugadores[jugadorIndex], partida->jugadores[jugadorIndex].num_cartas
        );

        char data_buffer[MSG_SIZE];
        sprintf(data_buffer, "+Ok. Card [%s, %d]. PUNTOS: %d\n",
                nueva.palo, nueva.valor, partida->jugadores[jugadorIndex].puntuacion);
        enviarMensaje(socket, data_buffer);

        if (partida->jugadores[jugadorIndex].puntuacion > 21) {
            sprintf(data_buffer, "-Err. Te pasaste con la carta [%s, %d]. Te has plantado.\n",
                    nueva.palo, nueva.valor);
            enviarMensaje(socket, data_buffer);
            partida->terminado[jugadorIndex] = 1;
            verificarFinPartida(partida);
        }
    }
}

void verificarFinPartida(Match *partida) {

    if (partida->terminado[0] && partida->terminado[1]) {
        int puntos1 = partida->jugadores[0].puntuacion;
        int puntos2 = partida->jugadores[1].puntuacion;

        if (puntos1 > 21 && puntos2 > 21) {
            enviarMensaje(partida->jugadores[0].socket, "+Ok. Ambos jugadores se excedieron. Es un empate.\n");
            enviarMensaje(partida->jugadores[1].socket, "+Ok. Ambos jugadores se excedieron. Es un empate.\n");
        } else if (puntos1 > 21) {
            enviarMensaje(partida->jugadores[0].socket, "+Ok. Te excediste. Tu oponente ha ganado.\n");
            enviarMensaje(partida->jugadores[1].socket, "+Ok. Has ganado la partida.\n");
        } else if (puntos2 > 21) {
            enviarMensaje(partida->jugadores[1].socket, "+Ok. Te excediste. Tu oponente ha ganado.\n");
            enviarMensaje(partida->jugadores[0].socket, "+Ok. Has ganado la partida.\n");
        } else if (puntos1 > puntos2) {
            enviarMensaje(partida->jugadores[0].socket, "+Ok. Has ganado la partida.\n");
            enviarMensaje(partida->jugadores[1].socket, "+Ok. Tu oponente ha ganado.\n");
        } else if (puntos1 < puntos2) {
            enviarMensaje(partida->jugadores[1].socket, "+Ok. Has ganado la partida.\n");
            enviarMensaje(partida->jugadores[0].socket, "+Ok. Tu oponente ha ganado.\n");
        } else {
            enviarMensaje(partida->jugadores[0].socket, "+Ok. Habéis empatado.\n");
            enviarMensaje(partida->jugadores[1].socket, "+Ok. Habéis empatado.\n");
        }

        int index = partida - active_matches;
        eliminarPartida(index);

        actualizarEstadoServidor();
    }
}

void plantarse(int socket) {
    int partidaIndex = -1;

    for (int i = 0; i < match_count; i++) {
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

        partida->terminado[jugadorIndex] = 1;
        enviarMensaje(socket, "+Ok. Te has plantado.\n");

        verificarFinPartida(partida);
    }
}



void enviarMensaje(int socket, const char *mensaje) {
    send(socket, mensaje, strlen(mensaje), 0);
}

void actualizarEstadoServidor() {
    system("clear");


    printf("======= Estado del Servidor =======\n");
    printf("Usuarios conectados y logueados: \n");
    for (int i = 0; i < player_count; i++) {
        if (players[i].estado == 2) {
            printf("- %s (Socket: %d)\n", players[i].username, players[i].socket);
        }
    }

    printf("\nNúmero total de jugadores logueados: %d\n", active_player_count);

    printf("\nPartidas activas: %d\n", match_count);
    for (int i = 0; i < match_count; i++) {
        Match *partida = &active_matches[i];

        if (partida->num_jugadores == 1) {
            printf("Match %d: Jugador [%s] esperando oponente...\n", i + 1, partida->jugadores[0].username);
        } else if (partida->num_jugadores == 2) {
            printf("Match %d: Jugadores [%s, %s]\n", i + 1, partida->jugadores[0].username, partida->jugadores[1].username);
        }
    }

    printf("===================================\n");
}




void eliminarPartida(int index) {
    for (int i = index; i < match_count - 1; i++) {
        active_matches[i] = active_matches[i + 1];
    }
    match_count--;
}

void notificarRivalAbandono(int partidaIndex, int jugadorIndex) {
    Match *partida = &active_matches[partidaIndex];
    int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;

    enviarMensaje(partida->jugadores[oponenteIndex].socket, "-Err. El rival ha abandonado. Fin de la partida.\n");

    eliminarPartida(partidaIndex);
    actualizarEstadoServidor();
}