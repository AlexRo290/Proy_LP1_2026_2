#ifndef VISTA_RAYLIB_H
#define VISTA_RAYLIB_H

#include "componentes.h"
#include "verificacion.h"

/* Abre una ventana Raylib 2D mostrando la topologia del circuito y sus resultados */
void vista_raylib_mostrar(const Circuito *c, const ResultadoVerificacion *ver);

#endif