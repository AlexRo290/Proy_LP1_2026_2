#include "../include/componentes.h"
#include <string.h>
#include <ctype.h>

static bool es_nombre_gnd(const char *nombre) {
    if (strcmp(nombre, "0") == 0) return true;
    if (strlen(nombre) == 3) {
        char tmp[4];
        for (int i = 0; i < 3; i++) {
            tmp[i] = (char)toupper((unsigned char)nombre[i]);
        }
        tmp[3] = '\0';
        if (strcmp(tmp, "GND") == 0) return true;
    }
    return false;
}

void circuito_inicializar(Circuito *c) {
    memset(c, 0, sizeof(Circuito));
    /* El indice 0 siempre corresponde a la referencia GND (0 V) */
    strcpy(c->nombres_nodos[0], "GND");
    c->voltajes_nodales[0] = 0.0;
    c->num_nodos = 1;
    c->num_componentes = 0;
    c->num_fuentes_v = 0;
    c->cargado = false;
    c->analizado = false;
}

int circuito_buscar_nodo(const Circuito *c, const char *nombre_nodo) {
    if (es_nombre_gnd(nombre_nodo)) {
        return 0;
    }
    for (int i = 1; i < c->num_nodos; i++) {
        if (strcmp(c->nombres_nodos[i], nombre_nodo) == 0) {
            return i;
        }
    }
    return -1;
}

int circuito_obtener_o_agregar_nodo(Circuito *c, const char *nombre_nodo) {
    int idx = circuito_buscar_nodo(c, nombre_nodo);
    if (idx != -1) {
        return idx;
    }
    if (c->num_nodos >= MAX_NODOS) {
        return -1; /* Limite maximo de 24 nodos alcanzado */
    }
    strncpy(c->nombres_nodos[c->num_nodos], nombre_nodo, MAX_NOMBRE - 1);
    c->nombres_nodos[c->num_nodos][MAX_NOMBRE - 1] = '\0';
    c->voltajes_nodales[c->num_nodos] = 0.0;
    return c->num_nodos++;
}

bool circuito_existe_componente(const Circuito *c, const char *nombre_comp) {
    for (int i = 0; i < c->num_componentes; i++) {
        if (strcmp(c->lista[i].nombre, nombre_comp) == 0) {
            return true;
        }
    }
    return false;
}

bool circuito_agregar_componente(Circuito *c, Componente comp) {
    if (c->num_componentes >= MAX_COMPONENTES) {
        return false;
    }
    c->lista[c->num_componentes++] = comp;
    if (comp.tipo == TIPO_FUENTE_V) {
        c->num_fuentes_v++;
    }
    return true;
}