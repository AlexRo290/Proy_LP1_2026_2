#ifndef SISTEMA_LINEAL_H
#define SISTEMA_LINEAL_H

#include "componentes.h"
#include <stdbool.h>

#define TOL_PIVOTE 1e-12

/* Resuelve A * x = b mediante eliminacion gaussiana con pivoteo parcial */
bool sistema_resolver_gauss(int n, double A[MAX_INC_SISTEMA][MAX_INC_SISTEMA],
                            double b[MAX_INC_SISTEMA], double x[MAX_INC_SISTEMA]);

#endif