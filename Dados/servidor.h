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

#define MAX_CLIENTS 20
#define MSG_SIZE 500  // Aumentado para contener los dados gráficos
#define MAX_PARTIDAS 10
#define MAX_JUGADORES 2

typedef struct {
    char username[MSG_SIZE];
    char contraseña[50];
    int socket;
    int estado;
    int puntuacion;
    int no_tiradas_restantes;
    int plantado;
} Player;

typedef struct {
    Player jugadores[MAX_JUGADORES];
    int num_jugadores;
    int jugador_actual;
    int partida_iniciada;
    int objetivo;
    int turno;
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
void tirarDados(int socket, int num_dados);
void noTirarDados(int socket);
void plantarse(int socket);
void enviarMensaje(int socket, const char *mensaje);
void verificarFinPartida(Match *partida);
void eliminarPartida(int index);
void actualizarEstadoServidor();
void notificarRivalAbandono(int partidaIndex, int jugadorIndex);
int generarObjetivo();
char* obtenerDadoGrafico(int valor);
char* obtenerDosDadosGraficos(int dado1, int dado2);

#endif