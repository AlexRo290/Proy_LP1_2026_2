#ifndef REPORTE_H
#define REPORTE_H

#include "componentes.h"
#include "verificacion.h"
#include <stdbool.h>

void reporte_mostrar_consola(const Circuito *c, const ResultadoVerificacion *ver);
bool reporte_exportar_csv(const char *prefijo_archivo, const Circuito *c, const ResultadoVerificacion *ver);

#endif