#include "../include/reporte.h"
#include <stdio.h>

void reporte_mostrar_consola(const Circuito *c, const ResultadoVerificacion *ver) {
    if (!c->analizado) {
        printf("[AVISO] No hay resultados analizados para mostrar.\n");
        return;
    }

    printf("\n====================================================================\n");
    printf("                     ESQUEMA DE TOPOLOGIA (ASCII)                   \n");
    printf("====================================================================\n");
    for (int i = 0; i < c->num_componentes; i++) {
        const Componente *comp = &c->lista[i];
        if (comp->tipo == TIPO_RESISTENCIA) {
            printf("  [%s] ----( %s = %.4g Ohm )----> [%s]\n",
                   comp->nodo_a_str, comp->nombre, comp->valor, comp->nodo_b_str);
        } else {
            printf("  [%s (+)] ----( %s = %.4g V )---- [%s (-)]\n",
                   comp->nodo_a_str, comp->nombre, comp->valor, comp->nodo_b_str);
        }
    }

    printf("\n====================================================================\n");
    printf("                          VOLTAJES NODALES                          \n");
    printf("====================================================================\n");
    printf("%-16s | %-15s\n", "Nodo", "Voltaje (V)");
    printf("----------------------------------\n");
    for (int n = 0; n < c->num_nodos; n++) {
        printf("%-16s | %12.6f V\n", c->nombres_nodos[n], c->voltajes_nodales[n]);
    }

    printf("\n====================================================================\n");
    printf("                 CORRIENTES Y POTENCIAS POR COMPONENTE              \n");
    printf("====================================================================\n");
    printf("%-10s | %-6s | %-12s | %-12s | %-12s | %-14s\n",
           "Nombre", "Tipo", "Va - Vb (V)", "Corriente(A)", "Potencia(W)", "Estado Energia");
    printf("------------------------------------------------------------------------------\n");
    for (int i = 0; i < c->num_componentes; i++) {
        const Componente *comp = &c->lista[i];
        const char *tipo_str = (comp->tipo == TIPO_RESISTENCIA) ? "R" : "V";
        const char *estado = "Disipa";
        if (comp->tipo == TIPO_FUENTE_V) {
            estado = (comp->potencia >= 0.0) ? "Entrega" : "Absorbe";
        }
        printf("%-10s | %-6s | %12.6f | %12.6f | %12.6f | %-14s\n",
               comp->nombre, tipo_str, comp->voltaje, comp->corriente, comp->potencia, estado);
    }

    printf("\n====================================================================\n");
    printf("               VERIFICACION FISICA (TOL = %.1e)                \n", TOL_FISICA);
    printf("====================================================================\n");
    printf("  * LCK (Max residuo nodal) : %.3e A   -> [%s]\n",
           ver->max_error_lck, ver->lck_ok ? "CUMPLE" : "FALLA");
    printf("  * LVK (Max residuo rama)  : %.3e V   -> [%s]\n",
           ver->max_error_lvk, ver->lvk_ok ? "CUMPLE" : "FALLA");
    printf("  * Potencia Suministrada   : %.6f W\n", ver->potencia_suministrada);
    printf("  * Potencia Disipada       : %.6f W\n", ver->potencia_disipada);
    printf("  * Balance de Energia      : %.3e W   -> [%s]\n",
           ver->error_potencia, ver->potencia_ok ? "CUMPLE" : "FALLA");
    printf("====================================================================\n\n");
}

bool reporte_exportar_csv(const char *prefijo, const Circuito *c, const ResultadoVerificacion *ver) {
    if (!c->analizado) {
        printf("[ERROR] Debe analizar el circuito antes de exportar CSV.\n");
        return false;
    }

    char ruta_nodos[128], ruta_comp[128], ruta_verif[128];
    snprintf(ruta_nodos, sizeof(ruta_nodos), "%s_nodos.csv", prefijo);
    snprintf(ruta_comp,  sizeof(ruta_comp),  "%s_componentes.csv", prefijo);
    snprintf(ruta_verif, sizeof(ruta_verif), "%s_verificacion.csv", prefijo);

    /* 1. CSV de Nodos */
    FILE *fn = fopen(ruta_nodos, "w");
    if (!fn) return false;
    fprintf(fn, "Nodo,Voltaje_V\n");
    for (int n = 0; n < c->num_nodos; n++) {
        fprintf(fn, "%s,%.6f\n", c->nombres_nodos[n], c->voltajes_nodales[n]);
    }
    fclose(fn);

    /* 2. CSV de Componentes */
    FILE *fc = fopen(ruta_comp, "w");
    if (!fc) return false;
    fprintf(fc, "Componente,Tipo,Nodo_A,Nodo_B,Valor_Nominal,Voltaje_V,Corriente_A,Potencia_W\n");
    for (int i = 0; i < c->num_componentes; i++) {
        const Componente *comp = &c->lista[i];
        fprintf(fc, "%s,%s,%s,%s,%.6f,%.6f,%.6f,%.6f\n",
                comp->nombre,
                (comp->tipo == TIPO_RESISTENCIA) ? "R" : "V",
                comp->nodo_a_str, comp->nodo_b_str,
                comp->valor, comp->voltaje, comp->corriente, comp->potencia);
    }
    fclose(fc);

    /* 3. CSV de Verificacion */
    FILE *fv = fopen(ruta_verif, "w");
    if (!fv) return false;
    fprintf(fv, "Prueba,Valor_o_Residuo,Estado\n");
    fprintf(fv, "LCK_Max_Error_A,%.6e,%s\n", ver->max_error_lck, ver->lck_ok ? "OK" : "ERROR");
    fprintf(fv, "LVK_Max_Error_V,%.6e,%s\n", ver->max_error_lvk, ver->lvk_ok ? "OK" : "ERROR");
    fprintf(fv, "Potencia_Suministrada_W,%.6f,INFO\n", ver->potencia_suministrada);
    fprintf(fv, "Potencia_Disipada_W,%.6f,INFO\n", ver->potencia_disipada);
    fprintf(fv, "Balance_Potencia_Error_W,%.6e,%s\n", ver->error_potencia, ver->potencia_ok ? "OK" : "ERROR");
    fclose(fv);

    printf("[OK] Reportes exportados:\n  - %s\n  - %s\n  - %s\n", ruta_nodos, ruta_comp, ruta_verif);
    return true;
}