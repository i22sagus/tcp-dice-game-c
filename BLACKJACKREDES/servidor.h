#ifndef SERVIDOR_H
#define SERVIDOR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>

#define MAX_CLIENTS 30
#define MSG_SIZE 250
#define MAX_PARTIDAS 10
#define MAX_JUGADORES 2

typedef struct {
    char username[MSG_SIZE];
    char contraseña[50];
    int socket;
    int estado;
    int puntuacion;
    int num_cartas;
} Player;

typedef struct {
    char palo[10];
    int valor;
    int usada;
} Card;

typedef struct {
    Player jugadores[MAX_JUGADORES];
    Card cartas_jugadores[MAX_JUGADORES][10];
    int num_jugadores;
    int jugador_actual;
    int partida_iniciada;
    int terminado[MAX_JUGADORES];
} Match;


extern Player players[MAX_CLIENTS];
extern int player_count;
extern Player ActivePlayers[MAX_CLIENTS];
extern int active_player_count;
extern Match active_matches[MAX_PARTIDAS];
extern int match_count;

// Function prototypes
void InitializeDataBase(const char *filename);
void UpdateDataBase(Player players[], int player_count);
int buscarUsuario(const char *usuario);
int buscarUsuarioPorSocket(int socket);
void agregarUsuarioLogueado(Player user);
void salirCliente(int socket, fd_set *input_fds, int *numClientes, int arrayClientes[]);
void manejador(int signum);
void iniciarPartida(int socket);
void pedirCarta(int socket);
void plantarse(int socket);
int calcularPuntuacion(Card cartas[], int num_cartas);
void barajarCartas();
Card robarCarta();
void enviarMensaje(int socket, const char *mensaje);
void verificarFinPartida(Match *partida);
void eliminarPartida(int index);
void actualizarEstadoServidor();
void notificarRivalAbandono(int partidaIndex, int jugadorIndex);


#endif
