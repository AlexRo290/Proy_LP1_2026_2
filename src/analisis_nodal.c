#include "../include/analisis_nodal.h"
#include "../include/sistema_lineal.h"
#include <string.h>
#include <stdio.h>

bool analisis_ejecutar(Circuito *c) {
    if (!c->cargado) {
        printf("[ERROR] Debe cargar un circuito valido antes de analizar.\n");
        return false;
    }

    int n_inc_nodos = c->num_nodos - 1; /* Excluye GND (indice 0) */
    int m_fuentes   = c->num_fuentes_v;
    int N = n_inc_nodos + m_fuentes;

    double A[MAX_INC_SISTEMA][MAX_INC_SISTEMA];
    double b[MAX_INC_SISTEMA];
    double x[MAX_INC_SISTEMA];

    memset(A, 0, sizeof(A));
    memset(b, 0, sizeof(b));
    memset(x, 0, sizeof(x));

    int idx_fuente = 0;

    /* Estampado de componentes segun Analisis Nodal Modificado (MNA) */
    for (int i = 0; i < c->num_componentes; i++) {
        Componente *comp = &c->lista[i];
        int a = comp->nodo_a;
        int d = comp->nodo_b;

        if (comp->tipo == TIPO_RESISTENCIA) {
            double g = 1.0 / comp->valor;
            if (a > 0) A[a - 1][a - 1] += g;
            if (d > 0) A[d - 1][d - 1] += g;
            if (a > 0 && d > 0) {
                A[a - 1][d - 1] -= g;
                A[d - 1][a - 1] -= g;
            }
        } else if (comp->tipo == TIPO_FUENTE_V) {
            int fila_col = n_inc_nodos + idx_fuente;

            /* Convencion activa (generador): Is sale por nodo_a (+) y entra por nodo_b (-) */
            if (a > 0) {
                A[a - 1][fila_col] -= 1.0; /* En LCK de nodo_a entra Is */
                A[fila_col][a - 1] += 1.0; /* Ecuacion Va - Vb = Vs */
            }
            if (d > 0) {
                A[d - 1][fila_col] += 1.0; /* En LCK de nodo_b sale Is */
                A[fila_col][d - 1] -= 1.0;
            }
            b[fila_col] = comp->valor;
            idx_fuente++;
        }
    }

    if (!sistema_resolver_gauss(N, A, b, x)) {
        c->analizado = false;
        return false;
    }

    /* Extraer voltajes nodales */
    c->voltajes_nodales[0] = 0.0;
    for (int n = 1; n < c->num_nodos; n++) {
        c->voltajes_nodales[n] = x[n - 1];
    }

    /* Calcular voltaje, corriente y potencia de cada componente */
    idx_fuente = 0;
    for (int i = 0; i < c->num_componentes; i++) {
        Componente *comp = &c->lista[i];
        double va = c->voltajes_nodales[comp->nodo_a];
        double vb = c->voltajes_nodales[comp->nodo_b];
        comp->voltaje = va - vb;

        if (comp->tipo == TIPO_RESISTENCIA) {
            comp->corriente = comp->voltaje / comp->valor;
            comp->potencia  = comp->corriente * comp->corriente * comp->valor;
        } else if (comp->tipo == TIPO_FUENTE_V) {
            comp->corriente = x[n_inc_nodos + idx_fuente];
            comp->potencia  = comp->valor * comp->corriente;
            idx_fuente++;
        }
    }

    c->analizado = true;
    return true;
}