#ifndef LECTOR_CIRCUITO_H
#define LECTOR_CIRCUITO_H

#include "componentes.h"
#include <stdbool.h>

bool lector_cargar_archivo(const char *ruta_archivo, Circuito *c);
bool lector_validar_topologia(const Circuito *c);

#endif