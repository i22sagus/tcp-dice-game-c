#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

int main(void) {
    srand(time(NULL));
    int dado1, dado2;
    int opcion, posponer = 0;
    int salir = 0;
    int puntuacion = 0, total = 0;
    int puntuacion_maxima;

    puntuacion_maxima = rand() % (200 - 60 + 1) + 60;

    while (total <= puntuacion_maxima && salir == 0) {
        dado1 = rand() % 6 + 1;
        dado2 = rand() % 6 + 1;
        

        printf("Puntuacion maxima para esta partida: %d\n", puntuacion_maxima);

        printf("Seleccione una opcion:\n");
        printf("1. Tirar un dado\n");
        printf("2. Tirar dos dados\n");
        if (posponer < 3) {
            printf("3. No tirar dados\n");
        }
        printf("4. Plantarse\n");
        printf("Opcion: ");
        scanf("%d", &opcion);

        if (opcion == 3 && posponer >= 3) {
            printf("No puedes posponer más.\n\n");
            continue;
        }

        switch (opcion) {
            case 1:
                // ...código para mostrar un dado...
                switch (dado1) {
                    case 1:
                        printf("+++++++++");
                        printf("\n+       +");
                        printf("\n+   *   +");
                        printf("\n+       +");
                        printf("\n+++++++++\n");
                    break;
                    
                    case 2:
                        printf("+++++++++");
                        printf("\n+   *   +");
                        printf("\n+       +");
                        printf("\n+   *   +");
                        printf("\n+++++++++\n");
                        break;
                    case 3:
                        printf("+++++++++");
                        printf("\n+   *   +");
                        printf("\n+   *   +");
                        printf("\n+   *   +");
                        printf("\n+++++++++\n");
                        break;
                    case 4:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+       +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                    case 5:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+   *   +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                    case 6:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+ *   * +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                }

                puntuacion = dado1;
            break;
            
            case 2:
                // ...código para mostrar dos dados...
                switch (dado1) {
                    case 1:
                        printf("+++++++++");
                        printf("\n+       +");
                        printf("\n+   *   +");
                        printf("\n+       +");
                        printf("\n+++++++++\n");
                        break;
                    case 2:
                        printf("+++++++++");
                        printf("\n+   *   +");
                        printf("\n+       +");
                        printf("\n+   *   +");
                        printf("\n+++++++++\n");
                        break;
                    case 3:
                        printf("+++++++++");
                        printf("\n+   *   +");
                        printf("\n+   *   +");
                        printf("\n+   *   +");
                        printf("\n+++++++++\n");
                        break;
                    case 4:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+       +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                    case 5:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+   *   +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                    case 6:
                       printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+ *   * +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                }
                printf("\n");
                switch (dado2) {
                    case 1:
                        printf("+++++++++");
                        printf("\n+       +");
                        printf("\n+   *   +");
                        printf("\n+       +");
                        printf("\n+++++++++\n");
                        break;
                    case 2:
                        printf("+++++++++");
                        printf("\n+   *   +");
                        printf("\n+       +");
                        printf("\n+   *   +");
                        printf("\n+++++++++\n");
                        break;
                    case 3:
                        printf("+++++++++");
                        printf("\n+   *   +");
                        printf("\n+   *   +");
                        printf("\n+   *   +");
                        printf("\n+++++++++\n");
                        break;
                    case 4:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+       +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                    case 5:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+   *   +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                    case 6:
                        printf("+++++++++");
                        printf("\n+ *   * +");
                        printf("\n+ *   * +");
                        printf("\n+ *   * +");
                        printf("\n+++++++++\n");
                        break;
                }
                puntuacion = dado1 + dado2;
                
                break;
            case 3:
                    posponer++;
                    printf("Has pospuesto %d vez/veces.\n", posponer);
                break;
            
            case 4:
                salir = 1;
                break;

            default:
            printf("Opción no válida.\n");
        }
        
        
        if(opcion == 1 || opcion == 2) {
            total = total + puntuacion;
            printf("Puntuacion de la tirada: %d\n", puntuacion);
            printf("Puntuacion total: %d\n\n", total);
        }
    
        
    
    }

    if(total > puntuacion_maxima){
        printf("has perdido !!!! :( \n");

    }
    else{
        printf("\n");
        printf("Veces postpuestas: %d\n",posponer);
        printf("Puntuacion final: %d\n\n", total);
    }
   
    return 0;
}