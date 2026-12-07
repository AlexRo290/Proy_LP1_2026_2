#include "../include/sistema_lineal.h"
#include <math.h>
#include <stdio.h>

bool sistema_resolver_gauss(int n, double A[MAX_INC_SISTEMA][MAX_INC_SISTEMA],
                            double b[MAX_INC_SISTEMA], double x[MAX_INC_SISTEMA]) {
    for (int k = 0; k < n; k++) {
        /* 1. Pivoteo parcial: buscar fila con mayor |A[i][k]| */
        int fila_max = k;
        double max_val = fabs(A[k][k]);
        for (int i = k + 1; i < n; i++) {
            double val = fabs(A[i][k]);
            if (val > max_val) {
                max_val = val;
                fila_max = i;
            }
        }

        /* 2. Detectar matriz singular o circuito sin solucion unica */
        if (max_val < TOL_PIVOTE) {
            printf("[ERROR] Matriz singular (pivote ~ 0). Verifique fuentes en paralelo o lazos invalidos.\n");
            return false;
        }

        /* 3. Intercambiar filas k y fila_max */
        if (fila_max != k) {
            for (int j = k; j < n; j++) {
                double tmp = A[k][j];
                A[k][j] = A[fila_max][j];
                A[fila_max][j] = tmp;
            }
            double tmp_b = b[k];
            b[k] = b[fila_max];
            b[fila_max] = tmp_b;
        }

        /* 4. Eliminacion hacia adelante */
        for (int i = k + 1; i < n; i++) {
            double factor = A[i][k] / A[k][k];
            A[i][k] = 0.0;
            for (int j = k + 1; j < n; j++) {
                A[i][j] -= factor * A[k][j];
            }
            b[i] -= factor * b[k];
        }
    }

    /* 5. Sustitucion regresiva */
    for (int i = n - 1; i >= 0; i--) {
        double suma = b[i];
        for (int j = i + 1; j < n; j++) {
            suma -= A[i][j] * x[j];
        }
        x[i] = suma / A[i][i];
    }

    return true;
}