// Función del fichero:
// Este fichero contiene funciones auxiliares para el servidor del juego.
// Incluye rutinas para enviar mensajes a clientes, representar dados en ASCII,
// gestionar la base de datos de usuarios (lectura/actualización), gestión de partidas
// (iniciar, tirar dados, pasar, plantarse, verificar fin, eliminar, notificar abandono),
// y utilidades como el manejador de señales y generación de objetivos.
//
// Por qué se realiza así:
// - Separar estas funciones en un fichero permite mantener la lógica del servidor (I/O, sockets)
//   separada de las operaciones del juego y utilidades, mejorando mantenibilidad.
// - Se usan buffers y snprintf para evitar desbordamientos y para componer mensajes complejos.
// - Se mantienen estructuras globales (players, active_matches, etc.) compartidas con servidor.c.

// Incluir la cabecera con definiciones de estructuras, constantes y prototipos.
#include "servidor.h"
// Incluir funciones de manipulación de cadenas (strcpy, strlen, strcmp, etc.)
#include <string.h>

// Función para enviar mensajes
// Esta función envía el contenido de 'mensaje' al socket indicado usando send().
// send() toma el descriptor del socket, el buffer, la longitud a enviar y flags (0 aquí).
void enviarMensaje(int socket, const char *mensaje)
{
    // Envía exactamente strlen(mensaje) bytes; asume que mensaje está terminado en '\0'
    send(socket, mensaje, strlen(mensaje), 0);
}

// Función para enviar el menú de turno a un jugador
// Toma la partida y el índice del jugador en esa partida y construye un menú con opciones.
void enviarMenuTurno(Match *partida, int jugadorIndex)
{
    // Buffer local para componer el menú
    char menu[MSG_SIZE];
    // Obtener cuántos pases le quedan al jugador (no_tiradas_restantes)
    int pases_restantes = partida->jugadores[jugadorIndex].no_tiradas_restantes;
    // Determinar índice del oponente (si jugadorIndex es 0, oponente es 1, y viceversa)
    int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;

    // Usamos snprintf para evitar desbordamientos y componer el texto con la variable pases_restantes.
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

    // Enviar el menú ya formado al socket del jugador correspondiente.
    enviarMensaje(partida->jugadores[jugadorIndex].socket, menu);
}

// Función MEJORADA para obtener la representación gráfica de un dado (ASCII mejorado)
// Devuelve un puntero a un buffer estático con el dibujo del dado correspondiente al valor.
char *obtenerDadoGrafico(int valor)
{
    // Buffer estático: la función devuelve puntero a memoria estática para no depender del caller.
    // Nota: por ser estático, el contenido se sobreescribe en llamadas sucesivas.
    static char dado[200];

    // Usamos switch para seleccionar la representación ASCII según el valor del dado (1..6).
    switch (valor)
    {
    case 1:
        // snprintf escribe en 'dado' la cadena del dado con un punto central.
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
        // Caso por defecto para valores fuera de 1..6.
        snprintf(dado, sizeof(dado), "Dado inválido");
    }
    // Retornamos el puntero al buffer estático con la representación.
    return dado;
}

// Función MODIFICADA para mostrar dos dados UNO ENCIMA DEL OTRO
// Combina las representaciones ASCII de dos dados en un único buffer.
// Nota importante: como obtenerDadoGrafico devuelve un buffer estático, hay que copiar
// su contenido antes de llamar de nuevo a la función para evitar sobreescrituras.
char *obtenerDosDadosGraficos(int dado1, int dado2)
{
    // Buffer estático grande para contener ambos dibujos concatenados.
    static char dados[1000];

    // Buffer temporal para guardar la primera representación de forma segura.
    char grafico_tmp[300];

    // Copiar la primera representación en grafico_tmp. strncpy protege el tamaño.
    strncpy(grafico_tmp, obtenerDadoGrafico(dado1), sizeof(grafico_tmp) - 1);
    // Asegurar terminación nula.
    grafico_tmp[sizeof(grafico_tmp) - 1] = '\0';

    // Obtener la segunda representación (esto reutiliza el buffer estático interno).
    char *grafico2 = obtenerDadoGrafico(dado2);

    // Combinar ambas representaciones en 'dados' con un salto de línea intermedio.
    snprintf(dados, sizeof(dados), "%s\n%s", grafico_tmp, grafico2);

    // Devolver el buffer estático con la combinación final.
    return dados;
}

// Inicializa la "base de datos" de usuarios leyendo el fichero filename.
// Si el fichero no existe, lo crea vacío y luego lo abre para leer (comportamiento robusto).
void InitializeDataBase(const char *filename)
{
    // Intentar abrir el fichero en modo lectura.
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        // Si no existe, informar y crear un fichero nuevo.
        printf("No se encuentra la base de datos, creando Datos.txt\n");
        file = fopen(filename, "w");
        if (file == NULL)
        {
            // Si falla la creación, mostrar error y salir de la función.
            perror("Error al crear la base de datos");
            return;
        }
        // Cerrar el fichero recién creado y volver a abrir en modo lectura.
        fclose(file);
        file = fopen(filename, "r");
    }

    // Reiniciar el contador de jugadores en memoria antes de cargar.
    player_count = 0;
    // Leer pares "username password" hasta EOF. fscanf devuelve EOF cuando termina.
    while (fscanf(file, "%s %s", players[player_count].username, players[player_count].contraseña) != EOF)
    {
        // Inicializar campos adicionales del jugador por defecto:
        players[player_count].estado = 0;                 // No logueado
        players[player_count].socket = -1;                // Sin socket asociado
        players[player_count].puntuacion = 0;             // Puntuación inicial
        players[player_count].no_tiradas_restantes = 3;   // Pases iniciales
        players[player_count].plantado = 0;               // No plantado
        players[player_count].ultima_tirada = 0;          // Última tirada vacía
        player_count++;                                   // Incrementar contador
        // Evitar desbordar el array players si hay muchos registros.
        if (player_count >= MAX_CLIENTS)
            break;
    }
    // Cerrar el fichero al terminar la carga.
    fclose(file);
}

// Guarda la base de datos de usuarios en "Datos.txt" sobrescribiendo su contenido.
// Esta función escribe los usuarios registrados (username y contraseña) en el fichero.
void UpdateDataBase(Player players[], int player_count)
{
    // Abrir en modo escritura (truncate): sobrescribe el fichero existente.
    FILE *file = fopen("Datos.txt", "w");
    if (file == NULL)
    {
        perror("Error al guardar la base de datos");
        return;
    }
    // Escribir cada usuario en una línea: "username password\n"
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        fprintf(file, "%s %s\n", players[i].username, players[i].contraseña);
    }
    // Cerrar fichero una vez guardado.
    fclose(file);
}

// Buscar un usuario por nombre y devolver su índice en el array players.
// Si no se encuentra, devuelve -1.
int buscarUsuario(const char *usuario)
{
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        // strcmp devuelve 0 si las cadenas son iguales.
        if (strcmp(players[i].username, usuario) == 0)
        {
            return i;
        }
    }
    return -1;
}

// Buscar usuario por el descriptor de socket asociado y devolver su índice.
// Esto permite localizar qué usuario corresponde al socket que recibe datos.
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

// Agregar un usuario a la lista de usuarios activos/logueados
// Se copia la estructura Player en el array ActivePlayers si hay sitio.
void agregarUsuarioLogueado(Player user)
{
    if (active_player_count < MAX_CLIENTS)
    {
        ActivePlayers[active_player_count++] = user;
    }
}

// Gestiona la desconexión de un cliente: cierra socket, actualiza arrays y estado de jugadores y partidas.
void salirCliente(int socket, fd_set *input_fds, int *numClientes, int arrayClientes[])
{
    // Cerrar descriptor del socket para liberar el recurso.
    close(socket);
    // Quitar el descriptor del conjunto que usa select().
    FD_CLR(socket, input_fds);

    // Eliminar el socket del array arrayClientes desplazando elementos.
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

    // Eliminar al usuario de ActivePlayers si estaba ahí (array de logueados).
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

    // Restaurar el estado del jugador en el array players (si tenía ese socket).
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

    // Comprobar si el socket pertenecía a alguna partida activa: notificar o eliminar partida.
    for (int i = 0; i < match_count && i < MAX_PARTIDAS; i++)
    {
        for (int j = 0; j < MAX_JUGADORES; j++)
        {
            if (active_matches[i].jugadores[j].socket == socket)
            {
                if (active_matches[i].num_jugadores == 1)
                {
                    // Si solo había 1 jugador en la partida, eliminarla completamente.
                    eliminarPartida(i);
                }
                else if (active_matches[i].num_jugadores == 2)
                {
                    // Si había 2 jugadores, notificar abandono al rival.
                    notificarRivalAbandono(i, j);
                }
                break;
            }
        }
    }
    // Actualizar la vista/estado del servidor en la consola del administrador.
    actualizarEstadoServidor();
}

// Manejador simple para la señal SIGINT (Ctrl+C).
// Al recibir la señal, imprime mensaje y termina el proceso.
void manejador(int signum)
{
    printf("\nServidor apagado\n");
    exit(0);
}

// Generar objetivo aleatorio para la partida: número entre 60 y 200 (inclusive).
// Explicación: rand() % 141 genera 0..140, +60 da 60..200.
int generarObjetivo()
{
    return rand() % 141 + 60;
}

// Iniciar o unir a una partida: se añade el jugador al último match si hay hueco,
// o se crea una nueva partida esperando rival.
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
            // Crear nueva partida con un solo jugador (esperando rival).
            Match nuevaPartida;
            nuevaPartida.num_jugadores = 1;
            nuevaPartida.jugador_actual = 0;
            nuevaPartida.partida_iniciada = 0;
            nuevaPartida.turno = 0;
            nuevaPartida.numero_turno = 0;

            // Copiar datos del jugador desde players[userIndex] y reiniciar campos de partida.
            nuevaPartida.jugadores[0] = players[userIndex];
            nuevaPartida.jugadores[0].puntuacion = 0;
            nuevaPartida.jugadores[0].no_tiradas_restantes = 3;
            nuevaPartida.jugadores[0].plantado = 0;
            nuevaPartida.jugadores[0].ultima_tirada = 0;

            // Añadir la partida al array de partidas activas y actualizar contador.
            active_matches[match_count] = nuevaPartida;
            match_count++;

            // Informar al cliente que está esperando un oponente.
            enviarMensaje(socket, "⏳ Esperando otro jugador... Usa 'SALIR' para cancelar.\n");
        }
        else
        {
            // Unirse a la última partida que estaba esperando un jugador.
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

            // Notificar a ambos jugadores que la partida ha comenzado e indicar el objetivo.
            snprintf(data_buffer, sizeof(data_buffer), "🎯 ¡COMIENZA LA PARTIDA! Número objetivo: %d 🎯\n", partida->objetivo);
            enviarMensaje(partida->jugadores[0].socket, data_buffer);
            enviarMensaje(partida->jugadores[1].socket, data_buffer);

            // Enviar estado del turno al jugador que empieza con menú
            snprintf(data_buffer, sizeof(data_buffer),
                     "=== TURNO %d ===\n"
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
                     "=== TURNO %d ===\n"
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
        // Si se alcanzó el número máximo de partidas, informar al usuario.
        enviarMensaje(socket, "-Err. No se pueden iniciar más partidas.\n");
    }
}

// Función que procesa la acción de tirar dados por parte de un jugador.
// Busca la partida del socket, valida turno y estado, genera tiradas aleatorias,
// actualiza puntuaciones y notifica a ambos jugadores.
void tirarDados(int socket, int num_dados)
{
    int partidaIndex = -1;

    // Localizar la partida que contiene el socket del jugador que llamó.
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

        // Comprobar que es el turno del jugador que intenta tirar.
        if (partida->turno != jugadorIndex)
        {
            enviarMensaje(socket, "-Err. No es tu turno.\n");
            return;
        }

        // No permitir tirar si el jugador ya se ha plantado.
        if (partida->jugadores[jugadorIndex].plantado)
        {
            enviarMensaje(socket, "-Err. Ya te has plantado.\n");
            return;
        }

        // No permitir tirar si ya alcanzó o superó el objetivo (debe plantarse).
        if (partida->jugadores[jugadorIndex].puntuacion >= partida->objetivo)
        {
            enviarMensaje(socket, "-Err. Excedido el valor del objetivo. Debes plantarte.\n");
            return;
        }

        // Ajuste rápido de la semilla para que la tirada varie según el número de turno.
        srand(time(NULL) + partida->numero_turno);
        int dado1 = rand() % 6 + 1; // Primer dado: 1..6
        int dado2 = 0;
        int suma = dado1;

        // Si solicita lanzar 2 dados, generar el segundo y sumar.
        if (num_dados == 2)
        {
            dado2 = rand() % 6 + 1;
            suma = dado1 + dado2;
        }

        // Guardar la última tirada y actualizar la puntuación del jugador.
        partida->jugadores[jugadorIndex].ultima_tirada = suma;
        partida->jugadores[jugadorIndex].puntuacion += suma;

        // Buffer amplio para mensajes que incluyen gráficos ASCII.
        char data_buffer[1500]; // Aumentado para los gráficos de dados

        // ENVIAR AL JUGADOR QUE TIRÓ - CON GRÁFICOS DE DADOS
        if (num_dados == 1)
        {
            // Obtener dibujo del dado y componer el mensaje con puntuación resultante.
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
            // Obtener representación combinada de dos dados y componer el mensaje.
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
        // Enviar el mensaje al jugador que lanzó los dados.
        enviarMensaje(socket, data_buffer);

        // Notificar al oponente - enviar un mensaje conciso SIN los gráficos de los dados
        int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;
        // Componer un mensaje breve para el rival con la información relevante.
        char opponent_buffer[512];
        snprintf(opponent_buffer, sizeof(opponent_buffer),
                 "\n⏳ Tu rival ha jugado. Espera tu turno...\n"
                 "👤 Última tirada del rival: %d\n"
                 "📊 Tu puntuación: %d\n"
                 "🎯 Objetivo: %d\n",
                 partida->jugadores[jugadorIndex].ultima_tirada,
                 partida->jugadores[oponenteIndex].puntuacion,
                 partida->objetivo);

        // Enviar la notificación al oponente *solo* si existe y está conectado.
        if (partida->jugadores[oponenteIndex].socket > 0)
        {
            enviarMensaje(partida->jugadores[oponenteIndex].socket, opponent_buffer);
        }

        // Cambiar el turno al oponente y aumentar contador de turnos.
        partida->turno = oponenteIndex;
        partida->numero_turno++;

        // Si al sumar la puntuación del jugador se excede el objetivo, se planta automáticamente.
        if (partida->jugadores[jugadorIndex].puntuacion > partida->objetivo)
        {
            enviarMensaje(socket, "💥 ¡Te has pasado del objetivo! Te has plantado automáticamente.\n");
            partida->jugadores[jugadorIndex].plantado = 1;
            verificarFinPartida(partida);
        }
        else
        {
            // Solo enviar turno si el siguiente jugador NO está plantado
            if (!partida->jugadores[partida->turno].plantado)
            {
                // Preparar el mensaje para el siguiente turno CON INFORMACIÓN BÁSICA
                snprintf(data_buffer, sizeof(data_buffer),
                         "=== TURNO %d ===\n"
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
            else
            {
                // Si el siguiente jugador está plantado, se busca el siguiente jugador no plantado.
                enviarMensaje(partida->jugadores[partida->turno].socket,
                              "\nSe ha omitido tu turno, puesto que ya te has plantado\n. Espera a que termine la partida.\n");
                int siguiente_turno = (partida->turno + 1) % partida->num_jugadores;
                int intentos = 0;
                while (partida->jugadores[siguiente_turno].plantado && intentos < partida->num_jugadores)
                {
                    siguiente_turno = (siguiente_turno + 1) % partida->num_jugadores;
                    intentos++;
                }

                if (intentos < partida->num_jugadores)
                {
                    partida->turno = siguiente_turno;
                    partida->numero_turno++;

                    snprintf(data_buffer, sizeof(data_buffer),
                             "=== TURNO %d ===\n"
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
                else
                {
                    // Todos están plantados -> verificar fin de partida
                    verificarFinPartida(partida);
                }
            }
        }
    }
}

// Función para pasar el turno sin tirar dados (usar pase limitado)
void noTirarDados(int socket)
{
    int partidaIndex = -1;

    // Localizar partida por socket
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

        // Validar turno
        if (partida->turno != jugadorIndex)
        {
            enviarMensaje(socket, "-Err. No es tu turno.\n");
            return;
        }

        // Validar que queden pases disponibles
        if (partida->jugadores[jugadorIndex].no_tiradas_restantes <= 0)
        {
            enviarMensaje(socket, "-Err. No te quedan pases.\n");
            return;
        }

        // Consumir un pase y cambiar turno
        partida->jugadores[jugadorIndex].no_tiradas_restantes--;
        partida->turno = (jugadorIndex == 0) ? 1 : 0;
        partida->numero_turno++;

        char data_buffer[MSG_SIZE];
        snprintf(data_buffer, sizeof(data_buffer),
                 "⏭️  Has pasado el turno. Pases restantes: %d\n",
                 partida->jugadores[jugadorIndex].no_tiradas_restantes);
        enviarMensaje(socket, data_buffer);

        // Solo enviar turno si el siguiente jugador NO está plantado
        if (!partida->jugadores[partida->turno].plantado)
        {
            // Preparar el mensaje para el siguiente turno con menú
            snprintf(data_buffer, sizeof(data_buffer),
                     "=== TURNO %d ===\n"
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

            // Mensaje de espera para el jugador que pasó
            snprintf(data_buffer, sizeof(data_buffer),
                     "=== TURNO %d ===\n"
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
        else
        {
            // Si el siguiente jugador está plantado, buscar siguiente no plantado
            int siguiente_turno = (partida->turno + 1) % partida->num_jugadores;
            int intentos = 0;
            while (partida->jugadores[siguiente_turno].plantado && intentos < partida->num_jugadores)
            {
                siguiente_turno = (siguiente_turno + 1) % partida->num_jugadores;
                intentos++;
            }

            if (intentos < partida->num_jugadores)
            {
                partida->turno = siguiente_turno;
                partida->numero_turno++;

                snprintf(data_buffer, sizeof(data_buffer),
                         "=== TURNO %d ===\n"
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
            else
            {
                // Todos están plantados -> verificar fin de partida
                verificarFinPartida(partida);
            }
        }
    }
}

// Acción para plantarse: marcar al jugador como plantado, notificar al rival y gestionar turno siguiente.
void plantarse(int socket)
{
    int partidaIndex = -1;

    // Buscar partida por socket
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

        // Marcar al jugador como plantado
        partida->jugadores[jugadorIndex].plantado = 1;

        char data_buffer[MSG_SIZE];
        // Informar al jugador que se ha plantado y su puntuación final.
        snprintf(data_buffer, sizeof(data_buffer),
                 "\nTe has plantado con %d puntos\n. Espera a que el otro jugador se plante.\n",
                 partida->jugadores[jugadorIndex].puntuacion);
        enviarMensaje(socket, data_buffer);

        // Notificar al oponente del plantarse del rival
        int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;
        snprintf(data_buffer, sizeof(data_buffer),
                 "🎯 Tu oponente %s se ha plantado con %d puntos.\n",
                 partida->jugadores[jugadorIndex].username,
                 partida->jugadores[jugadorIndex].puntuacion);
        enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);

        // Si era su turno, mover al siguiente jugador no plantado
        if (partida->turno == jugadorIndex)
        {
            int siguiente_turno = (jugadorIndex + 1) % partida->num_jugadores;
            int intentos = 0;
            while (partida->jugadores[siguiente_turno].plantado && intentos < partida->num_jugadores)
            {
                siguiente_turno = (siguiente_turno + 1) % partida->num_jugadores;
                intentos++;
            }

            if (intentos < partida->num_jugadores)
            {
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

        // Comprobar si la partida ha terminado tras el plantarse y actuar en consecuencia.
        verificarFinPartida(partida);
    }
}

// Función MEJORADA para determinar el ganador con mensajes específicos por situación
// Comprueba escenarios (ambos pasados, uno pasado, ambos por debajo, empate) y envía mensajes adecuados.
void verificarFinPartida(Match *partida)
{
    // Contar cuántos jugadores están plantados (estado de finalización individual)
    int jugadores_plantados = 0;
    for (int i = 0; i < partida->num_jugadores; i++)
    {
        if (partida->jugadores[i].plantado)
        {
            jugadores_plantados++;
        }
    }

    // Si todos los jugadores están plantados, determinar ganador/resultado final
    if (jugadores_plantados == partida->num_jugadores)
    {
        // AMBOS JUGADORES PLANTADOS - DETERMINAR GANADOR

        int puntos1 = partida->jugadores[0].puntuacion;
        int puntos2 = partida->jugadores[1].puntuacion;
        int objetivo = partida->objetivo;

        char mensaje_ganador[800];
        char mensaje_perdedor[800];

        // Determinar quién es el ganador

        // Caso 1: Ambos se pasaron - nadie gana
        if (puntos1 > objetivo && puntos2 > objetivo)
        {
            // Mensaje para ambos: empate negativo
            snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                     "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d\n"
                     "📊 Puntuación rival: %d\n"
                     "😅 ¡AMBOS OS HABÉIS PASADO DEL OBJETIVO!\n"
                     "❌ No hay ganador en esta partida\n",
                     objetivo, puntos1, puntos2);

            enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
            enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
        }
        // Caso 2: Solo jugador 1 se pasó - jugador 2 gana
        else if (puntos1 > objetivo)
        {
            // Mensaje para PERDEDOR (jugador 1)
            snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                     "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d\n"
                     "📊 Puntuación ganador: %d\n"
                     "😞 ¡HAS PERDIDO! Te has pasado del objetivo\n"
                     "🎉 Ganador: %s\n",
                     objetivo, puntos1, puntos2, partida->jugadores[1].username);

            // Mensaje para GANADOR (jugador 2)
            snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                     "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d\n"
                     "📊 Puntuación perdedor: %d\n"
                     "🎉 ¡HAS GANADO! Tu rival se pasó del objetivo\n"
                     "✨ ¡Felicidades %s!\n",
                     objetivo, puntos2, puntos1, partida->jugadores[1].username);

            enviarMensaje(partida->jugadores[0].socket, mensaje_perdedor);
            enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
        }
        // Caso 3: Solo jugador 2 se pasó - jugador 1 gana
        else if (puntos2 > objetivo)
        {
            // Mensaje para GANADOR (jugador 1)
            snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                     "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d\n"
                     "📊 Puntuación perdedor: %d\n"
                     "🎉 ¡HAS GANADO! Tu rival se pasó del objetivo\n"
                     "✨ ¡Felicidades %s!\n",
                     objetivo, puntos1, puntos2, partida->jugadores[0].username);

            // Mensaje para PERDEDOR (jugador 2)
            snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                     "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                     "🎯 Objetivo: %d\n"
                     "📊 Tu puntuación: %d\n"
                     "📊 Puntuación ganador: %d\n"
                     "😞 ¡HAS PERDIDO! Te has pasado del objetivo\n"
                     "🎉 Ganador: %s\n",
                     objetivo, puntos2, puntos1, partida->jugadores[0].username);

            enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
            enviarMensaje(partida->jugadores[1].socket, mensaje_perdedor);
        }
        // Caso 4: Ambos por debajo del objetivo - gana el que tiene más puntos
        else
        {
            if (puntos1 > puntos2)
            {
                // Jugador 1 gana
                snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                         "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación perdedor: %d\n"
                         "🎉 ¡HAS GANADO! Tienes más puntos que tu rival\n"
                         "✨ ¡Felicidades %s!\n",
                         objetivo, puntos1, puntos2, partida->jugadores[0].username);

                snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                         "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación ganador: %d\n"
                         "😞 ¡HAS PERDIDO! Tu rival tiene más puntos\n"
                         "🎉 Ganador: %s\n",
                         objetivo, puntos2, puntos1, partida->jugadores[0].username);

                enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
                enviarMensaje(partida->jugadores[1].socket, mensaje_perdedor);
            }
            else if (puntos2 > puntos1)
            {
                // Jugador 2 gana
                snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                         "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación perdedor: %d\n"
                         "🎉 ¡HAS GANADO! Tienes más puntos que tu rival\n"
                         "✨ ¡Felicidades %s!\n",
                         objetivo, puntos2, puntos1, partida->jugadores[1].username);

                snprintf(mensaje_perdedor, sizeof(mensaje_perdedor),
                         "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación ganador: %d\n"
                         "😞 ¡HAS PERDIDO! Tu rival tiene más puntos\n"
                         "🎉 Ganador: %s\n",
                         objetivo, puntos1, puntos2, partida->jugadores[1].username);

                enviarMensaje(partida->jugadores[0].socket, mensaje_perdedor);
                enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
            }
            else
            {
                // Empate exacto
                snprintf(mensaje_ganador, sizeof(mensaje_ganador),
                         "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                         "🎯 Objetivo: %d\n"
                         "📊 Tu puntuación: %d\n"
                         "📊 Puntuación rival: %d\n"
                         "🤝 ¡EMPATE! Ambos tenéis la misma puntuación\n"
                         "¡Ambos igual de buenos!\n",
                         objetivo, puntos1, puntos2);

                enviarMensaje(partida->jugadores[0].socket, mensaje_ganador);
                enviarMensaje(partida->jugadores[1].socket, mensaje_ganador);
            }
        }

        // Enviar opciones post-partida a AMBOS (mensaje común MSG_VICTORIA)
        enviarMensaje(partida->jugadores[0].socket, MSG_VICTORIA);
        enviarMensaje(partida->jugadores[1].socket, MSG_VICTORIA);

        // Eliminar la partida y actualizar estado del servidor
        int index = partida - active_matches; // cálculo del índice por punteros
        eliminarPartida(index);
        actualizarEstadoServidor();
    }
}

// Función MODIFICADA para actualizar el estado del servidor sin mostrar puntuaciones
// Muestra en la consola del servidor información útil: usuarios logueados y partidas activas.
void actualizarEstadoServidor()
{
    // Limpiar pantalla de la consola (depende del sistema).
    system("clear");

    printf("======= ESTADO DEL SERVIDOR =======\n");
    printf("👤 Usuarios conectados y logueados: \n");
    for (int i = 0; i < player_count && i < MAX_CLIENTS; i++)
    {
        // Mostrar solo los usuarios en estado 2 (logueados)
        if (players[i].estado == 2)
        {
            printf("- %s (Socket: %d)\n", players[i].username, players[i].socket);
        }
    }

    // Mostrar conteo de usuarios activos
    printf("\n📊 Número total de jugadores logueados: %d\n", active_player_count);

    // Mostrar estado de partidas activas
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
            printf("Match %d: [%s vs %s] - Objetivo: %d - Turno: %d\n", i + 1,
                   partida->jugadores[0].username,
                   partida->jugadores[1].username,
                   partida->objetivo, partida->numero_turno);
        }
    }
    printf("===================================\n");
}

// Eliminar una partida por índice: restaurar estados de jugadores y compactar el array de partidas.
void eliminarPartida(int index)
{
    // Validar índice
    if (index < 0 || index >= match_count)
        return;

    // Restablecer los estados de los jugadores que participaron en esta partida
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

    // Compactar el array moviendo partidas posteriores hacia delante
    for (int i = index; i < match_count - 1; i++)
    {
        active_matches[i] = active_matches[i + 1];
    }
    // Reducir el contador de partidas activas
    match_count--;
}

// Función MEJORADA para notificar abandono con mensajes específicos
// Cuando un jugador abandona la partida, se notifica al oponente y se determina si el oponente gana.
void notificarRivalAbandono(int partidaIndex, int jugadorIndex)
{
    if (partidaIndex < 0 || partidaIndex >= match_count)
        return;

    Match *partida = &active_matches[partidaIndex];
    int oponenteIndex = (jugadorIndex == 0) ? 1 : 0;

    // Determinar ganador basado en puntuaciones y objetivo
    int puntosAbandonador = partida->jugadores[jugadorIndex].puntuacion;
    int puntosGanador = partida->jugadores[oponenteIndex].puntuacion;
    int objetivo = partida->objetivo;

    char data_buffer[MSG_SIZE];

    if (puntosGanador <= objetivo)
    {
        // El jugador restante gana automáticamente si no se pasó del objetivo
        snprintf(data_buffer, sizeof(data_buffer),
                 "\033[2J\033[H\n🏆 ¡HAS GANADO LA PARTIDA! 🏆\n"
                 "🎯 Objetivo: %d\n"
                 "📊 Tu puntuación: %d\n"
                 "📊 Puntuación del rival que abandonó: %d\n"
                 "🎉 ¡HAS GANADO! Tu rival ha abandonado la partida\n"
                 "✨ ¡Felicidades %s!\n",
                 objetivo, puntosGanador, puntosAbandonador, partida->jugadores[oponenteIndex].username);
    }
    else
    {
        // Si el oponente también se había pasado, no hay ganador claro
        snprintf(data_buffer, sizeof(data_buffer),
                 "\033[2J\033[H\n🏆 PARTIDA TERMINADA 🏆\n"
                 "🎯 Objetivo: %d\n"
                 "📊 Tu puntuación: %d\n"
                 "📊 Puntuación del rival que abandonó: %d\n"
                 "😞 Tu rival ha abandonado, pero te habías pasado del objetivo\n"
                 "❌ No hay ganador en esta partida\n",
                 objetivo, puntosGanador, puntosAbandonador);
    }

    // Enviar mensaje de resultado al jugador restante y opciones post-partida
    enviarMensaje(partida->jugadores[oponenteIndex].socket, data_buffer);
    enviarMensaje(partida->jugadores[oponenteIndex].socket, MSG_VICTORIA);

    // Eliminar la partida y actualizar estado del servidor
    eliminarPartida(partidaIndex);
    actualizarEstadoServidor();
}