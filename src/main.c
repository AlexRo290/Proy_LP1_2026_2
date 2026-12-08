#include <stdio.h>
#include <string.h>
#include "../include/componentes.h"
#include "../include/lector_circuito.h"
#include "../include/analisis_nodal.h"
#include "../include/verificacion.h"
#include "../include/reporte.h"
#include "../include/vista_raylib.h"

static void limpiar_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

int main(void) {
    Circuito circuito;
    ResultadoVerificacion verif;
    circuito_inicializar(&circuito);

    int opcion = 0;
    char ruta[128];

    do {
        printf("\n=== ANALIZADOR DE CIRCUITOS DC (GRUPO 7 - UNI) ===\n");
        printf("1. Cargar circuito desde archivo (.txt / PSpice)\n");
        printf("2. Analizar circuito (MNA + Eliminacion Gaussiana)\n");
        printf("3. Consultar resultados y esquema en consola\n");
        printf("4. Exportar resultados a archivos CSV\n");
        printf("5. Renderizar circuito\n");
         printf("6.Salir\n");


        printf("Seleccione una opcion: ");

        if (scanf("%d", &opcion) != 1) {
            printf("[ERROR] Ingrese un numero valido.\n");
            limpiar_buffer();
            continue;
        }
        limpiar_buffer();

        switch (opcion) {
            case 1:
                printf("Ingrese la ruta del archivo (ej. circuito_pspice.txt): ");
                if (fgets(ruta, sizeof(ruta), stdin)) {
                    ruta[strcspn(ruta, "\r\n")] = '\0';
                    if (lector_cargar_archivo(ruta, &circuito)) {
                        printf("[OK] Circuito cargado: %d nodos (inc. GND), %d componentes.\n",
                               circuito.num_nodos, circuito.num_componentes);
                    }
                }
                break;

            case 2:
                if (analisis_ejecutar(&circuito)) {
                    verif = verificacion_comprobar(&circuito);
                    printf("[OK] Analisis nodal completado y verificado.\n");
                }
                break;

            case 3:

                reporte_mostrar_consola(&circuito, &verif);
                break;

            case 4:
                printf("Ingrese prefijo para los archivos CSV (ej. salida): ");
                if (fgets(ruta, sizeof(ruta), stdin)) {
                    ruta[strcspn(ruta, "\r\n")] = '\0';
                    reporte_exportar_csv(ruta, &circuito, &verif);
                }
                break;
            case 5:
                vista_raylib_mostrar(&circuito,&verif);
                break;
            case 6:
                printf("Saliendo del analizador...\n");
                break;

            default:
                printf("[AVISO] Opcion no valida.\n");
        }
    } while (opcion != 6);

    return 0;
}
