#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 100
#define FILENAME "BBDD.txt"

void crear_usuario();
void iniciar_sesion();

int main() {
    int opcion;

    printf("=== GESTOR DE USUARIOS ===\n");
    printf("1. Iniciar sesión\n");
    printf("2. Crear nuevo usuario\n");
    printf("Seleccione una opción: ");
    scanf("%d", &opcion);
    getchar(); // limpiar buffer

    if (opcion == 1) {
        iniciar_sesion();
    } else if (opcion == 2) {
        crear_usuario();
    } else {
        printf("Opción no válida.\n");
    }

    return 0;
}

void iniciar_sesion() {
    char usuario[MAX], contrasena[MAX];
    char u[MAX], c[MAX];
    int encontrado = 0;

    FILE *f = fopen(FILENAME, "r");
    if (!f) {
        printf("No existe el archivo de base de datos. Cree un usuario primero.\n");
        return;
    }

    printf("Usuario: ");
    fgets(usuario, MAX, stdin);
    usuario[strcspn(usuario, "\n")] = 0; // quitar salto de línea

    printf("Contraseña: ");
    fgets(contrasena, MAX, stdin);
    contrasena[strcspn(contrasena, "\n")] = 0;

    while (fscanf(f, "%s %s", u, c) == 2) {
        if (strcmp(usuario, u) == 0 && strcmp(contrasena, c) == 0) {
            encontrado = 1;
            break;
        }
    }

    fclose(f);

    if (encontrado) {
        printf("Inicio de sesión exitoso. ¡Bienvenido, %s!\n", usuario);
    } else {
        printf("Usuario o contraseña incorrectos.\n");
    }
}

void crear_usuario() {
    char usuario[MAX], contrasena[MAX];
    char u[MAX], c[MAX];
    int existe = 0;

    printf("Nuevo usuario: ");
    fgets(usuario, MAX, stdin);
    usuario[strcspn(usuario, "\n")] = 0;

    FILE *f = fopen(FILENAME, "r");
    if (f) {
        while (fscanf(f, "%s %s", u, c) == 2) {
            if (strcmp(usuario, u) == 0) {
                existe = 1;
                break;
            }
        }
        fclose(f);
    }

    if (existe) {
        printf("El usuario '%s' ya existe.\n", usuario);
        return;
    }

    printf("Contraseña: ");
    fgets(contrasena, MAX, stdin);
    contrasena[strcspn(contrasena, "\n")] = 0;

    f = fopen(FILENAME, "a");
    if (!f) {
        printf("Error al abrir el archivo.\n");
        return;
    }

    fprintf(f, "%s %s\n", usuario, contrasena);
    fclose(f);

    printf("Usuario '%s' creado correctamente.\n", usuario);
}
