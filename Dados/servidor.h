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
#define MSG_SIZE 500
#define MAX_PARTIDAS 10
#define MAX_JUGADORES 2

// Mensajes para los menús
#define MSG_BIENVENIDA "\033[2J\033[H🎮 ¡BIENVENIDO AL JUEGO DE LOS NÚMEROS! 🎮\n+Ok. Usuario conectado.\n"
#define MSG_OPCIONES_INICIALES "=================================\n🚀 OPCIONES DISPONIBLES:\n1. 📝 Registrarse: REGISTRO -u <usuario> -p <password>\n2. 🔐 Iniciar sesión: USUARIO <usuario>\n3. 🚪 Salir: SALIR\n=================================\n"
#define MSG_POST_LOGIN "\033[2J\033[H🎉 ¡SESIÓN INICIADA CON ÉXITO! 🎉\n=================================\n🎯 COMANDOS DISPONIBLES:\n- 🎮 INICIAR-PARTIDA: Buscar oponente\n- ❓ AYUDA: Mostrar esta ayuda\n- 🚪 SALIR: Cerrar sesión\n=================================\n"
#define MSG_VICTORIA "\033[2J\033[H🏆 ¡PARTIDA TERMINADA! 🏆\n=================================\n🎯 OPCIONES DISPONIBLES:\n- 🎮 INICIAR-PARTIDA: Jugar otra partida\n- 🚪 SALIR: Abandonar la sala\n=================================\n"

typedef struct
{
    char username[MSG_SIZE];
    char contraseña[50];
    int socket;
    int estado;
    int puntuacion;
    int no_tiradas_restantes;
    int plantado;
    int ultima_tirada; // Nueva variable para almacenar la última tirada
} Player;

typedef struct
{
    Player jugadores[MAX_JUGADORES];
    int num_jugadores;
    int jugador_actual;
    int partida_iniciada;
    int objetivo;
    int turno;
    int numero_turno;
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
char *obtenerDadoGrafico(int valor);
char *obtenerDosDadosGraficos(int dado1, int dado2);
void enviarMenuTurno(Match *partida, int jugadorIndex);

#endif