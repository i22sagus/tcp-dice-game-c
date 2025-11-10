// Función del fichero:
// Este archivo es la cabecera principal compartida por los módulos del servidor del juego.
// Declara constantes (tamaños de buffers, límites), mensajes estáticos, las estructuras
// de datos centrales (Player y Match), las variables globales extern y los prototipos
// de las funciones que implementan la lógica del servidor y del juego.
//
// Por qué se realiza así:
// - Separar las declaraciones en un .h permite que varios .c (por ejemplo servidor.c,
//   funciones.c, cliente.c si fuera necesario) compartan las mismas definiciones.
// - Mantener mensajes y límites centralizados evita números mágicos repartidos por el código.
// - Declarar prototipos en el header ayuda al compilador a comprobar llamadas entre ficheros.

// Evitar múltiples inclusiones del mismo header: patrón include guard.
#ifndef SERVIDOR_H
#define SERVIDOR_H

// Incluimos cabeceras estándar necesarias para las declaraciones en este header:
// stdio.h: para tipos y prototipos de E/S (por ejemplo FILE) si se usan en prototipos.
#include <stdio.h>
// stdlib.h: para malloc/free/exit y constantes como NULL.
#include <stdlib.h>
// string.h: para funciones y tipos relacionados con cadenas (strlen, strcpy).
#include <string.h>
// unistd.h: para definiciones POSIX (close, read, write).
#include <unistd.h>
// signal.h: para tipos y constantes relacionadas con señales (SIGINT, manejadores).
#include <signal.h>
// time.h: usado por funciones que manejan tiempo/semillas aleatorias (srand, time).
#include <time.h>
// arpa/inet.h: utilidades para conversiones de direcciones IP (inet_addr, inet_ntoa).
#include <arpa/inet.h>
// sys/socket.h: definiciones de sockets (socket, bind, send, recv).
#include <sys/socket.h>
// sys/types.h: tipos básicos del sistema (por ejemplo ssize_t en algunas plataformas).
#include <sys/types.h>
// netinet/in.h: estructuras para direcciones IPv4 (struct sockaddr_in).
#include <netinet/in.h>

// Definición de límites y tamaños usados por el servidor:
// MAX_CLIENTS: número máximo de clientes simultáneos que el servidor administra en memoria.
// MSG_SIZE: tamaño de los buffers de mensajes usados para componer texto a enviar.
// MAX_PARTIDAS: límite de partidas activas en memoria para evitar uso descontrolado.
// MAX_JUGADORES: número de jugadores por partida (aquí 2: juego 1 vs 1).
#define MAX_CLIENTS 20
#define MSG_SIZE 500
#define MAX_PARTIDAS 5 // Solo 5 partidas activas
#define MAX_JUGADORES 2

// Mensajes constantes predefinidos que se envían a clientes.
// Se centralizan aquí para facilitar cambios y evitar duplicación en el código fuente.
// Las secuencias como "\033[2J\033[H" se usan para limpiar pantalla en terminales compatibles.
#define MSG_BIENVENIDA "\033[2J\033[H🎮 ¡BIENVENIDO AL JUEGO DE LOS NÚMEROS! 🎮\n+Ok. Usuario conectado.\n"
#define MSG_OPCIONES_INICIALES "=================================\n🚀 OPCIONES DISPONIBLES:\n1. 📝 Registrarse: REGISTRO -u <usuario> -p <password>\n2. 🔐 Iniciar sesión: USUARIO <usuario>\n3. 🚪 Salir: SALIR\n=================================\n"
#define MSG_POST_LOGIN "\033[2J\033[H🎉 ¡SESIÓN INICIADA CON ÉXITO! 🎉\n=================================\n🎯 COMANDOS DISPONIBLES:\n- 🎮 INICIAR-PARTIDA: Buscar oponente\n- ❓ AYUDA: Mostrar esta ayuda\n- 🚪 SALIR: Cerrar sesión\n=================================\n"
#define MSG_VICTORIA "\n=================================\n🎯 OPCIONES DISPONIBLES:\n- 🎮 INICIAR-PARTIDA: Jugar otra partida\n- 🚪 SALIR: Abandonar la sala\n=================================\n"

// Estructura Player:
// Representa a un usuario/jugador conocido por el servidor.
// - username: nombre identificador del jugador (cadena).
// - contraseña: contraseña asociada (cadena corta).
// - socket: descriptor del socket si está conectado, -1 si no lo está.
// - estado: entero que indica estado de autenticación/actividad (por convención).
// - puntuacion: puntos acumulados en la partida actual.
// - no_tiradas_restantes: número de veces que puede pasar sin tirar (pases).
// - plantado: bandera (0/1) que indica si el jugador se ha plantado en la partida.
// - ultima_tirada: valor de la última tirada realizada por el jugador.
typedef struct
{
    char username[MSG_SIZE];
    char contraseña[50];
    int socket;
    int estado;
    int puntuacion;
    int no_tiradas_restantes;
    int plantado;
    int ultima_tirada;
} Player;

// Estructura Match:
// Representa una partida en curso entre jugadores.
// - jugadores: array de Player con los participantes (tamaño MAX_JUGADORES).
// - num_jugadores: número actual de jugadores en la partida (1 o 2).
// - jugador_actual: índice de jugador usado por la lógica (opcional).
// - partida_iniciada: flag si la partida ha comenzado (1) o está esperando jugadores (0).
// - objetivo: puntuación objetivo que deben alcanzar o evitar pasarse.
// - turno: índice del jugador cuyo turno es actualmente.
// - numero_turno: contador incremental de turnos (útil para semilla aleatoria u orden).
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

// Declaración de variables globales definidas en un .c (extern aquí para visibilidad):
// - players: array con todos los usuarios registrados en memoria.
// - player_count: número de usuarios cargados.
// - ActivePlayers: lista de jugadores actualmente logueados/activos.
// - active_player_count: contador de jugadores activos.
// - active_matches: array de partidas activas en memoria.
// - match_count: número de partidas activas actualmente.
extern Player players[MAX_CLIENTS];
extern int player_count;
extern Player ActivePlayers[MAX_CLIENTS];
extern int active_player_count;
extern Match active_matches[MAX_PARTIDAS];
extern int match_count;

// Prototipos de funciones exportadas desde los ficheros .c del servidor.
// Estas declaraciones permiten que otros .c llamen a estas funciones sin errores
// de compilación por falta de declaración.

// Inicialización y persistencia de la "base de datos" de usuarios.
// InitializeDataBase: carga usuarios desde un fichero (por ejemplo "Datos.txt").
// UpdateDataBase: escribe los usuarios actuales en disco.
void InitializeDataBase(const char *filename);
void UpdateDataBase(Player players[], int player_count);

// Búsquedas de usuarios por nombre o por socket (para mapear conexiones a cuentas).
int buscarUsuario(const char *usuario);
int buscarUsuarioPorSocket(int socket);

// Gestión de usuarios logueados y desconexiones.
void agregarUsuarioLogueado(Player user);
void salirCliente(int socket, fd_set *input_fds, int *numClientes, int arrayClientes[]);

// Manejador de señales (por ejemplo SIGINT) para apagar el servidor limpiamente.
void manejador(int signum);

// Gestión de partidas y acciones del juego.
void iniciarPartida(int socket);
void tirarDados(int socket, int num_dados);
void noTirarDados(int socket);
void plantarse(int socket);

// Funciones de ayuda para comunicación y control de flujo del juego.
void enviarMensaje(int socket, const char *mensaje);
void verificarFinPartida(Match *partida);
void eliminarPartida(int index);
void actualizarEstadoServidor();
void notificarRivalAbandono(int partidaIndex, int jugadorIndex);

// Utilidades adicionales: generación de objetivos y representaciones ASCII de dados.
int generarObjetivo();
char *obtenerDadoGrafico(int valor);
char *obtenerDosDadosGraficos(int dado1, int dado2);
void enviarMenuTurno(Match *partida, int jugadorIndex);

// Fin del include guard.
#endif