#include "../include/lector_circuito.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Parsea valores numericos con sufijos tipo PSpice: k, M/meg, G, m, u, n, p y unidades V */
static bool parsear_valor_pspice(const char *token, double *salida) {
    if (!token || token[0] == '\0') return false;

    char *fin = NULL;
    double base = strtod(token, &fin);
    if (fin == token) return false; /* No empezo con numero */

    double factor = 1.0;
    if (*fin != '\0') {
        if (tolower((unsigned char)fin[0]) == 'v' && fin[1] == '\0') {
            factor = 1.0;
        } else if (strncmp(fin, "meg", 3) == 0 || strncmp(fin, "MEG", 3) == 0 || fin[0] == 'M') {
            factor = 1e6;
        } else if (fin[0] == 'k' || fin[0] == 'K') {
            factor = 1e3;
        } else if (fin[0] == 'g' || fin[0] == 'G') {
            factor = 1e9;
        } else if (fin[0] == 'm') {
            factor = 1e-3;
        } else if (fin[0] == 'u' || fin[0] == 'U') {
            factor = 1e-6;
        } else if (fin[0] == 'n' || fin[0] == 'N') {
            factor = 1e-9;
        } else if (fin[0] == 'p' || fin[0] == 'P') {
            factor = 1e-12;
        } else {
            return false; /* Sufijo desconocido */
        }
    }

    *salida = base * factor;
    return true;
}

static void limpiar_espacios(char *str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r' ||
                       str[len - 1] == ' '  || str[len - 1] == '\t')) {
        str[--len] = '\0';
    }
}

static bool es_igual_nocase(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0');
}

bool lector_cargar_archivo(const char *ruta_archivo, Circuito *c) {
    FILE *fp = fopen(ruta_archivo, "r");
    if (!fp) {
        printf("[ERROR] No se pudo abrir el archivo: %s\n", ruta_archivo);
        return false;
    }

    circuito_inicializar(c);

    char linea[256];
    int num_linea = 0;

    while (fgets(linea, sizeof(linea), fp)) {
        num_linea++;
        limpiar_espacios(linea);

        char *p = linea;
        while (*p == ' ' || *p == '\t') p++;

        /* Ignorar lineas vacias y comentarios (* de PSpice o # de texto) */
        if (*p == '\0' || *p == '*' || *p == '#' || *p == ';') {
            continue;
        }

        /* Ignorar directivas PSpice comunes (.END, .OP, .DC, .TITLE) */
        if (*p == '.') {
            if (es_igual_nocase(p, ".END")) break;
            continue;
        }

        /* Tokenizar la linea */
        char *tokens[8];
        int ntok = 0;
        char *tok = strtok(p, " \t");
        while (tok && ntok < 8) {
            tokens[ntok++] = tok;
            tok = strtok(NULL, " \t");
        }

        if (ntok < 4) {
            printf("[ERROR] Linea %d: formato incompleto (%s).\n", num_linea, linea);
            fclose(fp);
            return false;
        }

        Componente comp;
        memset(&comp, 0, sizeof(Componente));

        char *nombre_tok = NULL;
        char *nodo1_tok = NULL;
        char *nodo2_tok = NULL;
        char *valor_tok = NULL;

        /* Soporta formato con prefijo (R R1 N1 N2 10) y formato netlist PSpice (R1 N1 N2 10) */
        if (strlen(tokens[0]) == 1 &&
            (toupper((unsigned char)tokens[0][0]) == 'R' || toupper((unsigned char)tokens[0][0]) == 'V')) {
            if (ntok < 5) {
                printf("[ERROR] Linea %d: faltan parametros.\n", num_linea);
                fclose(fp);
                return false;
            }
            nombre_tok = tokens[1];
            nodo1_tok  = tokens[2];
            nodo2_tok  = tokens[3];
            valor_tok  = tokens[4];
        } else {
            nombre_tok = tokens[0];
            nodo1_tok  = tokens[1];
            nodo2_tok  = tokens[2];

            if (ntok >= 5 && es_igual_nocase(tokens[3], "DC")) {
                valor_tok = tokens[4];
            } else {
                valor_tok = tokens[3];
            }
        }

        char letra_tipo = (char)toupper((unsigned char)nombre_tok[0]);
        if (letra_tipo == 'R') {
            comp.tipo = TIPO_RESISTENCIA;
        } else if (letra_tipo == 'V') {
            comp.tipo = TIPO_FUENTE_V;
        } else {
            printf("[ERROR] Linea %d: componente no soportado '%s' (solo R y V).\n", num_linea, nombre_tok);
            fclose(fp);
            return false;
        }

        if (circuito_existe_componente(c, nombre_tok)) {
            printf("[ERROR] Linea %d: nombre de componente duplicado '%s'.\n", num_linea, nombre_tok);
            fclose(fp);
            return false;
        }

        if (!parsear_valor_pspice(valor_tok, &comp.valor)) {
            printf("[ERROR] Linea %d: valor numerico invalido '%s'.\n", num_linea, valor_tok);
            fclose(fp);
            return false;
        }

        if (comp.tipo == TIPO_RESISTENCIA && comp.valor <= 0.0) {
            printf("[ERROR] Linea %d: la resistencia '%s' debe ser > 0 (valor=%.4g).\n",
                   num_linea, nombre_tok, comp.valor);
            fclose(fp);
            return false;
        }

        strncpy(comp.nombre, nombre_tok, MAX_NOMBRE - 1);
        strncpy(comp.nodo_a_str, nodo1_tok, MAX_NOMBRE - 1);
        strncpy(comp.nodo_b_str, nodo2_tok, MAX_NOMBRE - 1);

        comp.nodo_a = circuito_obtener_o_agregar_nodo(c, nodo1_tok);
        comp.nodo_b = circuito_obtener_o_agregar_nodo(c, nodo2_tok);

        if (comp.nodo_a == -1 || comp.nodo_b == -1) {
            printf("[ERROR] Linea %d: se excedio el limite maximo de %d nodos.\n", num_linea, MAX_NODOS);
            fclose(fp);
            return false;
        }

        if (comp.nodo_a == comp.nodo_b) {
            printf("[ERROR] Linea %d: componente '%s' conectado al mismo nodo en ambos terminales.\n",
                   num_linea, comp.nombre);
            fclose(fp);
            return false;
        }

        if (!circuito_agregar_componente(c, comp)) {
            printf("[ERROR] Linea %d: se excedio el limite maximo de %d componentes.\n",
                   num_linea, MAX_COMPONENTES);
            fclose(fp);
            return false;
        }
    }

    fclose(fp);

    if (c->num_componentes == 0) {
        printf("[ERROR] El archivo no contiene componentes validos.\n");
        return false;
    }

    if (!lector_validar_topologia(c)) {
        return false;
    }

    c->cargado = true;
    return true;
}

/* Verifica conexion a GND (nodo 0) y ausencia de nodos flotantes/islas mediante BFS */
bool lector_validar_topologia(const Circuito *c) {
    bool tiene_gnd = false;
    int grado[MAX_NODOS] = {0};

    for (int i = 0; i < c->num_componentes; i++) {
        int a = c->lista[i].nodo_a;
        int b = c->lista[i].nodo_b;
        grado[a]++;
        grado[b]++;
        if (a == 0 || b == 0) tiene_gnd = true;
    }

    if (!tiene_gnd) {
        printf("[ERROR] El circuito no tiene ninguna conexion al nodo de referencia GND (0).\n");
        return false;
    }

    for (int n = 1; n < c->num_nodos; n++) {
        if (grado[n] < 2) {
            printf("[ERROR] El nodo '%s' esta abierto/aislado (solo tiene %d conexion).\n",
                   c->nombres_nodos[n], grado[n]);
            return false;
        }
    }

    bool visitado[MAX_NODOS] = {false};
    int cola[MAX_NODOS];
    int frente = 0, fondo = 0;

    visitado[0] = true;
    cola[fondo++] = 0;

    while (frente < fondo) {
        int actual = cola[frente++];
        for (int i = 0; i < c->num_componentes; i++) {
            int u = c->lista[i].nodo_a;
            int v = c->lista[i].nodo_b;
            int vecino = -1;
            if (u == actual) vecino = v;
            else if (v == actual) vecino = u;

            if (vecino != -1 && !visitado[vecino]) {
                visitado[vecino] = true;
                cola[fondo++] = vecino;
            }
        }
    }

    for (int n = 0; n < c->num_nodos; n++) {
        if (!visitado[n]) {
            printf("[ERROR] El nodo '%s' forma una isla desconectada de GND.\n", c->nombres_nodos[n]);
            return false;
        }
    }

    return true;
}