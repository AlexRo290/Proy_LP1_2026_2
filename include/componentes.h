#ifndef COMPONENTES_H
#define COMPONENTES_H

#include <stdbool.h>

#define MAX_NODOS 24
#define MAX_COMPONENTES 48
#define MAX_NOMBRE 32
#define MAX_INC_SISTEMA (MAX_NODOS + MAX_COMPONENTES)

typedef enum {
    TIPO_RESISTENCIA = 1,
    TIPO_FUENTE_V = 2
} TipoComponente;

typedef struct {
    TipoComponente tipo;
    char nombre[MAX_NOMBRE];
    char nodo_a_str[MAX_NOMBRE]; /* Nodo a / terminal positivo */
    char nodo_b_str[MAX_NOMBRE]; /* Nodo b / terminal negativo */
    int nodo_a;                  /* Indice en arreglo de nodos (0 = GND) */
    int nodo_b;                  /* Indice en arreglo de nodos (0 = GND) */
    double valor;                /* Ohmios (R) o Voltios (V) */

    /* Resultados calculados */
    double voltaje;              /* Va - Vb (V) */
    double corriente;            /* En R: de a->b. En V: saliendo de + (A) */
    double potencia;             /* En R: disipada (+). En V: entregada (+) / absorbida (-) (W) */
} Componente;

typedef struct {
    char nombres_nodos[MAX_NODOS][MAX_NOMBRE];
    int num_nodos;               /* Incluye GND en el indice 0 */
    double voltajes_nodales[MAX_NODOS];

    Componente lista[MAX_COMPONENTES];
    int num_componentes; 
    int num_fuentes_v;

    bool cargado;
    bool analizado;
} Circuito;

void circuito_inicializar(Circuito *c);
int circuito_obtener_o_agregar_nodo(Circuito *c, const char *nombre_nodo);
int circuito_buscar_nodo(const Circuito *c, const char *nombre_nodo);
bool circuito_existe_componente(const Circuito *c, const char *nombre_comp);
bool circuito_agregar_componente(Circuito *c, Componente comp);

#endif