#include "../include/vista_raylib.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

/* Dibuja el simbolo esquematico de una resistencia entre dos puntos */
static void dibujar_simbolo_resistencia(Vector2 p1, Vector2 p2, Color color) {
    Vector2 dir = { p2.x - p1.x, p2.y - p1.y };
    float dist = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (dist < 1.0f) return;

    Vector2 u = { dir.x / dist, dir.y / dist };      /* Vector unitario paralelo */
    Vector2 n = { -u.y, u.x };                       /* Vector unitario normal */

    float cuerpo_len = 54.0f;
    if (cuerpo_len > dist * 0.55f) cuerpo_len = dist * 0.55f;
    float inicio = (dist - cuerpo_len) * 0.5f;
    float fin = inicio + cuerpo_len;

    Vector2 a = { p1.x + u.x * inicio, p1.y + u.y * inicio };
    Vector2 b = { p1.x + u.x * fin,    p1.y + u.y * fin };

    /* Cables extremos */
    DrawLineEx(p1, a, 2.5f, color);
    DrawLineEx(b, p2, 2.5f, color);

    /* Zigzag de 6 segmentos */
    int picos = 6;
    float paso = cuerpo_len / (float)picos;
    float amp = 8.0f;
    Vector2 prev = a;

    for (int i = 1; i <= picos; i++) {
        float t = inicio + paso * (float)i;
        float offset = (i == picos) ? 0.0f : ((i % 2 == 1) ? amp : -amp);
        Vector2 curr = {
            p1.x + u.x * t + n.x * offset,
            p1.y + u.y * t + n.y * offset
        };
        DrawLineEx(prev, curr, 2.5f, color);
        prev = curr;
    }
}

/* Dibuja el simbolo esquematico de una fuente independiente de voltaje (+ en p1, - en p2) */
static void dibujar_simbolo_fuente(Vector2 p1, Vector2 p2, Color color) {
    Vector2 dir = { p2.x - p1.x, p2.y - p1.y };
    float dist = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (dist < 1.0f) return;

    Vector2 u = { dir.x / dist, dir.y / dist };
    Vector2 mid = { (p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f };
    float radio = 18.0f;

    Vector2 a = { mid.x - u.x * radio, mid.y - u.y * radio };
    Vector2 b = { mid.x + u.x * radio, mid.y + u.y * radio };

    DrawLineEx(p1, a, 2.5f, color);
    DrawLineEx(b, p2, 2.5f, color);

    DrawCircleV(mid, radio, RAYWHITE);
    DrawCircleLines((int)mid.x, (int)mid.y, radio, color);

    /* Signos + (hacia p1) y - (hacia p2) */
    Vector2 pos_mas   = { mid.x - u.x * 8.0f - 4.0f, mid.y - u.y * 8.0f - 7.0f };
    Vector2 pos_menos = { mid.x + u.x * 8.0f - 4.0f, mid.y + u.y * 8.0f - 7.0f };
    DrawText("+", (int)pos_mas.x,   (int)pos_mas.y,   16, RED);
    DrawText("-", (int)pos_menos.x, (int)pos_menos.y, 16, BLUE);
}

/* Dibuja una flecha pequena en el tramo para indicar el sentido de referencia */
static void dibujar_flecha_sentido(Vector2 p1, Vector2 p2, Color color) {
    Vector2 dir = { p2.x - p1.x, p2.y - p1.y };
    float dist = sqrtf(dir.x * dir.x + dir.y * dir.y);
    if (dist < 40.0f) return;

    Vector2 u = { dir.x / dist, dir.y / dist };
    Vector2 n = { -u.y, u.x };
    Vector2 punta = { p1.x + u.x * (dist * 0.25f), p1.y + u.y * (dist * 0.25f) };

    Vector2 izq = { punta.x - u.x * 9.0f + n.x * 5.0f, punta.y - u.y * 9.0f + n.y * 5.0f };
    Vector2 der = { punta.x - u.x * 9.0f - n.x * 5.0f, punta.y - u.y * 9.0f - n.y * 5.0f };
    DrawTriangle(punta, der, izq, color);
}

void vista_raylib_mostrar(const Circuito *c, const ResultadoVerificacion *ver) {
    if (!c->analizado) {
        printf("[AVISO] Debe analizar el circuito antes de abrir la ventana grafica.\n");
        return;
    }

    const int ancho = 1100;
    const int alto  = 680;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(ancho, alto, "Analizador de Circuitos DC - Grupo 7 (UNI - FIIS)");
    SetTargetFPS(60);

    /* Calcular posiciones 2D de los nodos: GND abajo al centro, demas nodos en arco superior */
    Vector2 pos_nodos[MAX_NODOS];
    Vector2 centro = { 390.0f, 310.0f };
    float radio_layout = 210.0f;

    pos_nodos[0] = (Vector2){ centro.x, centro.y + radio_layout + 30.0f }; /* GND abajo */

    int n_activos = c->num_nodos - 1;
    for (int i = 1; i < c->num_nodos; i++) {
        if (n_activos == 1) {
            pos_nodos[i] = (Vector2){ centro.x, centro.y - radio_layout };
        } else {
            float frac = (float)(i - 1) / (float)(n_activos - 1);
            float ang = (165.0f - frac * 150.0f) * (PI / 180.0f);
            pos_nodos[i] = (Vector2){
                centro.x + radio_layout * cosf(ang),
                centro.y - radio_layout * sinf(ang)
            };
        }
    }

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground((Color){ 245, 247, 250, 255 });

        /* Panel izquierdo: Esquema del circuito */
        DrawRectangle(15, 15, 750, 650, WHITE);
        DrawRectangleLines(15, 15, 750, 650, LIGHTGRAY);
        DrawText("ESQUEMA TOPOLOGICO DEL CIRCUITO (DC / PSpice)", 30, 28, 18, DARKBLUE);
        DrawText("Presione ESC o cierre la ventana para volver al menu de consola", 30, 642, 13, GRAY);

        int conteo_par[MAX_NODOS][MAX_NODOS] = {{0}};

        for (int i = 0; i < c->num_componentes; i++) {
            const Componente *comp = &c->lista[i];
            int a = comp->nodo_a;
            int b = comp->nodo_b;

            int min_n = (a < b) ? a : b;
            int max_n = (a < b) ? b : a;
            int idx_paralelo = conteo_par[min_n][max_n]++;

            Vector2 p1 = pos_nodos[a];
            Vector2 p2 = pos_nodos[b];

            if (idx_paralelo > 0) {
                Vector2 dir = { p2.x - p1.x, p2.y - p1.y };
                float dist = sqrtf(dir.x * dir.x + dir.y * dir.y);
                if (dist > 1.0f) {
                    float signo = (idx_paralelo % 2 == 1) ? 1.0f : -1.0f;
                    float mag = ((idx_paralelo + 1) / 2) * 32.0f * signo;
                    Vector2 n = { -dir.y / dist * mag, dir.x / dist * mag };
                    p1.x += n.x; p1.y += n.y;
                    p2.x += n.x; p2.y += n.y;
                }
            }

            if (comp->tipo == TIPO_RESISTENCIA) {
                dibujar_simbolo_resistencia(p1, p2, DARKGRAY);
                dibujar_flecha_sentido(p1, p2, (Color){ 0, 121, 241, 255 });
            } else {
                dibujar_simbolo_fuente(p1, p2, (Color){ 190, 33, 55, 255 });
                dibujar_flecha_sentido(p1, p2, (Color){ 230, 41, 55, 255 });
            }

            Vector2 mid = { (p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f };
            char etiqueta[96];
            if (comp->tipo == TIPO_RESISTENCIA) {
                snprintf(etiqueta, sizeof(etiqueta), "%s (%.4g Ohm)\nI = %.3f A",
                         comp->nombre, comp->valor, comp->corriente);
            } else {
                snprintf(etiqueta, sizeof(etiqueta), "%s (%.4g V)\nI = %.3f A",
                         comp->nombre, comp->valor, comp->corriente);
            }
            DrawRectangle((int)mid.x - 48, (int)mid.y - 36, 118, 30, Fade(WHITE, 0.88f));
            DrawText(etiqueta, (int)mid.x - 44, (int)mid.y - 34, 12, BLACK);
        }

        /* Dibujar nodos y sus voltajes */
        for (int n = 0; n < c->num_nodos; n++) {
            Vector2 pn = pos_nodos[n];
            Color col_nodo = (n == 0) ? DARKGREEN : (Color){ 0, 82, 172, 255 };

            DrawCircleV(pn, 14.0f, col_nodo);
            DrawCircleLines((int)pn.x, (int)pn.y, 14.0f, BLACK);

            if (n == 0) {
                DrawLineEx((Vector2){pn.x, pn.y + 14}, (Vector2){pn.x, pn.y + 28}, 2.5f, DARKGREEN);
                DrawLineEx((Vector2){pn.x - 16, pn.y + 28}, (Vector2){pn.x + 16, pn.y + 28}, 2.5f, DARKGREEN);
                DrawLineEx((Vector2){pn.x - 10, pn.y + 34}, (Vector2){pn.x + 10, pn.y + 34}, 2.5f, DARKGREEN);
                DrawLineEx((Vector2){pn.x - 4,  pn.y + 40}, (Vector2){pn.x + 4,  pn.y + 40}, 2.5f, DARKGREEN);
            }

            char lbl_nodo[64];
            snprintf(lbl_nodo, sizeof(lbl_nodo), "%s: %.3f V", c->nombres_nodos[n], c->voltajes_nodales[n]);
            DrawText(lbl_nodo, (int)pn.x - 40, (int)pn.y - 30, 14, col_nodo);
        }

        /* Panel derecho: Resumen numerico y verificacion Kirchhoff */
        DrawRectangle(780, 15, 305, 650, WHITE);
        DrawRectangleLines(780, 15, 305, 650, LIGHTGRAY);

        int y = 28;
        DrawText("RESULTADOS ELECTRICOS", 795, y, 17, DARKBLUE);
        y += 28;
        DrawLine(795, y, 1070, y, LIGHTGRAY);
        y += 10;

        DrawText("Voltajes Nodales:", 795, y, 14, BLACK);
        y += 20;
        for (int n = 0; n < c->num_nodos && y < 250; n++) {
            char buf[64];
            snprintf(buf, sizeof(buf), "  %-10s : %8.4f V", c->nombres_nodos[n], c->voltajes_nodales[n]);
            DrawText(buf, 795, y, 13, DARKGRAY);
            y += 18;
        }

        y += 10;
        DrawText("Potencias por Elemento:", 795, y, 14, BLACK);
        y += 20;
        for (int i = 0; i < c->num_componentes && y < 480; i++) {
            const Componente *comp = &c->lista[i];
            char buf[80];
            const char *tag = (comp->tipo == TIPO_RESISTENCIA) ? "Disipa" :
                              ((comp->potencia >= 0.0) ? "Entrega" : "Absorbe");
            snprintf(buf, sizeof(buf), "  %-6s : %7.3f W (%s)", comp->nombre, comp->potencia, tag);
            DrawText(buf, 795, y, 12, DARKGRAY);
            y += 17;
        }

        /* Caja inferior derecha: Verificacion Fisica */
        DrawRectangle(792, 495, 280, 155, (Color){ 240, 248, 242, 255 });
        DrawRectangleLines(792, 495, 280, 155, DARKGREEN);

        int yv = 505;
        DrawText("VERIFICACION KIRCHHOFF", 802, yv, 14, DARKGREEN);
        yv += 22;

        char vbuf[80];
        snprintf(vbuf, sizeof(vbuf), "LCK: %s (err: %.1e A)", ver->lck_ok ? "CUMPLE" : "FALLA", ver->max_error_lck);
        DrawText(vbuf, 802, yv, 12, ver->lck_ok ? DARKGREEN : RED);
        yv += 20;

        snprintf(vbuf, sizeof(vbuf), "LVK: %s (err: %.1e V)", ver->lvk_ok ? "CUMPLE" : "FALLA", ver->max_error_lvk);
        DrawText(vbuf, 802, yv, 12, ver->lvk_ok ? DARKGREEN : RED);
        yv += 22;

        snprintf(vbuf, sizeof(vbuf), "P Suministrada: %.4f W", ver->potencia_suministrada);
        DrawText(vbuf, 802, yv, 12, BLACK);
        yv += 18;

        snprintf(vbuf, sizeof(vbuf), "P Disipada    : %.4f W", ver->potencia_disipada);
        DrawText(vbuf, 802, yv, 12, BLACK);
        yv += 20;

        snprintf(vbuf, sizeof(vbuf), "Balance Energia: %s", ver->potencia_ok ? "CUMPLE" : "FALLA");
        DrawText(vbuf, 802, yv, 13, ver->potencia_ok ? DARKGREEN : RED);

        EndDrawing();
    }

    CloseWindow();
}