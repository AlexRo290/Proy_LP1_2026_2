#ifndef VERIFICACION_H
#define VERIFICACION_H

#include "componentes.h"
#include <stdbool.h>

#define TOL_FISICA 1e-6

typedef struct {
    bool lck_ok;
    double max_error_lck;

    bool lvk_ok;
    double max_error_lvk;

    bool potencia_ok;
    double potencia_suministrada;
    double potencia_disipada;
    double error_potencia;
} ResultadoVerificacion;

ResultadoVerificacion verificacion_comprobar(const Circuito *c);

#endif