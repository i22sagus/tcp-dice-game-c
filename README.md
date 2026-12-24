# tcp-dice-game-c — El Juego de los Números en Red

> **Trabajo universitario** desarrollado para la asignatura de **Redes** (Práctica 2) en la **Universidad de Córdoba (UCO)**.

Aplicación **cliente-servidor en C** sobre **TCP/IP (IPv4)** que implementa en red *El Juego de los Números*, un juego por turnos para dos jugadores basado en tiradas de dados en consola.

## Características principales

- **Arquitectura cliente-servidor TCP**: el servidor escucha en el puerto `1865` (`INADDR_ANY`) y los clientes se conectan a `127.0.0.1:1865`.
- **Multiplexación de E/S con `select()`**: tanto el servidor (socket de escucha, sockets de clientes y entrada estándar) como el cliente (socket y entrada por teclado) gestionan múltiples descriptores en un único hilo.
- **Múltiples clientes y partidas simultáneas**: soporta hasta **20 clientes conectados** (`MAX_CLIENTS`) y hasta **5 partidas activas en paralelo** (`MAX_PARTIDAS`), de **2 jugadores por partida** (`1 vs 1`).
- **Registro, autenticación y persistencia**: permite registrar nuevos usuarios, iniciar sesión en dos pasos (`USUARIO` y `PASSWORD`), evitar sesiones duplicadas con la misma cuenta y guardar credenciales en el fichero `Dados/Datos.txt`.
- **Interfaz en terminal con dados gráficos**: dibuja los dados lanzados en arte ASCII/Unicode (uno o dos dados), limpia la pantalla con secuencias ANSI y muestra menús contextuales en cada fase.
- **Panel de estado del servidor en tiempo real**: la consola del servidor muestra los usuarios logueados (junto a su descriptor de socket) y el estado de las partidas en curso (participantes, número objetivo y turno actual).

## Reglas del juego

1. Tras iniciar sesión, un jugador ejecuta `INICIAR-PARTIDA`. Si ya hay otro jugador esperando, la partida comienza automáticamente; en caso contrario, queda en espera de rival.
2. Al empezar la partida, el servidor genera un **número objetivo aleatorio entre 60 y 200**.
3. Los dos jugadores alternan turnos con el objetivo de acercarse lo máximo posible al número objetivo **sin superarlo**. En su turno, cada jugador puede:
   - **Lanzar 1 dado** (`TIRAR-DADOS 1`): suma entre 1 y 6 puntos.
   - **Lanzar 2 dados** (`TIRAR-DADOS 2`): suma entre 2 y 12 puntos.
   - **Pasar turno** (`NO-TIRAR-DADOS`): no suma puntos; cada jugador dispone de un máximo de **3 pases** por partida.
   - **Plantarse** (`PLANTARME`): fija su puntuación actual y espera a que el rival termine.
   - **Salir** (`SALIR`): abandona la partida y se desconecta del servidor.
4. Si un jugador supera el objetivo tras una tirada, se planta automáticamente (y tampoco puede volver a tirar si ya alcanzó o superó el objetivo).
5. **Resolución de la partida**:
   - Cuando ambos jugadores están plantados:
     - Si ambos se han pasado del objetivo, no hay ganador.
     - Si solo uno se ha pasado, gana el otro jugador.
     - Si ninguno se ha pasado, gana quien tenga la puntuación más alta (si empatan, se declara empate).
   - Si un jugador abandona la partida o se desconecta, el rival gana automáticamente siempre que no se haya pasado del objetivo; en caso contrario, no hay ganador.

## Estructura del repositorio

```text
tcp-dice-game-c/
├── README.md
└── Dados/
    ├── servidor.c    # Punto de entrada del servidor TCP, bucle select() y despacho de comandos
    ├── servidor.h    # Constantes, mensajes del protocolo, estructuras Player/Match y prototipos
    ├── funciones.c   # Lógica del juego, persistencia en Datos.txt, gráficos de dados y panel de estado
    ├── cliente.c     # Cliente TCP interactivo con multiplexación select() (stdin y socket)
    ├── cliente.h     # Cabecera de referencia del cliente (constantes y prototipos auxiliares)
    ├── Datos.txt     # Base de datos en texto plano de usuarios registrados (<usuario> <contraseña>)
    ├── servidor      # Binario precompilado del servidor (Linux x86-64)
    └── cliente       # Binario precompilado del cliente (Linux x86-64)
```

## Requisitos, compilación y ejecución

### Requisitos

- Sistema operativo **Linux / POSIX** (utiliza sockets POSIX, `select()` y `system("clear")`).
- Compilador **GCC** (en caso de recompilar los ejecutables).

### Compilación

Desde la raíz del repositorio:

```bash
cd Dados
gcc servidor.c funciones.c -o servidor
gcc cliente.c -o cliente
```

### Ejecución

1. **Iniciar el servidor** (es importante ejecutarlo desde el directorio `Dados/` para que lea y actualice correctamente `Datos.txt`):

   ```bash
   cd Dados
   ./servidor
   ```

   Para apagar el servidor limpiamente, escribe `SALIR` en su consola o pulsa `Ctrl+C`.

2. **Conectar clientes** (abre dos o más terminales adicionales):

   ```bash
   cd Dados
   ./cliente
   ```

> **Nota:** `Dados/Datos.txt` incluye cuentas de prueba preconfiguradas (por ejemplo `usuario` / `1234`, `usuario2` / `1234`, `homer` / `1234`, `marge` / `1234`, entre otras). También es posible registrar nuevas cuentas mediante el comando `REGISTRO`.

## Comandos del protocolo

### Antes de iniciar sesión

| Comando | Descripción |
| :--- | :--- |
| `REGISTRO -u <usuario> -p <password>` | Registra un nuevo usuario y lo guarda en `Datos.txt`. |
| `USUARIO <usuario>` | Inicia la autenticación con un usuario registrado. |
| `PASSWORD <contraseña>` | Completa el inicio de sesión del usuario indicado previamente. |
| `AYUDA` | Muestra los comandos disponibles. |
| `SALIR` | Cierra la conexión con el servidor. |

### En sala (usuario autenticado)

| Comando | Descripción |
| :--- | :--- |
| `INICIAR-PARTIDA` | Busca rival o crea una partida en espera. |
| `AYUDA` | Muestra los comandos disponibles tras iniciar sesión. |
| `SALIR` | Cierra sesión y desconecta del servidor. |

### Durante una partida (en tu turno)

| Comando | Descripción |
| :--- | :--- |
| `TIRAR-DADOS 1` | Lanza 1 dado y suma su valor a tu puntuación. |
| `TIRAR-DADOS 2` | Lanza 2 dados y suma el resultado a tu puntuación. |
| `NO-TIRAR-DADOS` | Pasa el turno sin tirar (hasta 3 pases por partida). |
| `PLANTARME` | Finaliza tu participación con tu puntuación actual. |
| `SALIR` | Abandona la partida y desconecta del servidor. |

### Consola del servidor

| Comando / Señal | Descripción |
| :--- | :--- |
| `SALIR` | Notifica y desconecta a todos los clientes y apaga el servidor. |
| `Ctrl+C` (`SIGINT`) | Detiene el servidor mediante el manejador de señales. |

## Contribuyentes

- **Sergio Sampedro Guerrero** — `i22sagus@uco.es` ([@i22sagus](https://github.com/i22sagus))
- **Rafael Sánchez Molina** — `i22samor@uco.es` ([@RafaelSM2243](https://github.com/RafaelSM2243))
