#include "../include/verificacion.h"
#include <math.h>

ResultadoVerificacion verificacion_comprobar(const Circuito *c) {
    ResultadoVerificacion res = {true, 0.0, true, 0.0, true, 0.0, 0.0, 0.0};

    /* 1. Verificar LCK en cada nodo distinto de GND */
    double suma_nodo[MAX_NODOS] = {0.0};
    for (int i = 0; i < c->num_componentes; i++) {
        const Componente *comp = &c->lista[i];
        if (comp->tipo == TIPO_RESISTENCIA) {
            suma_nodo[comp->nodo_a] += comp->corriente;
            suma_nodo[comp->nodo_b] -= comp->corriente;
        } else if (comp->tipo == TIPO_FUENTE_V) {
            suma_nodo[comp->nodo_a] -= comp->corriente;
            suma_nodo[comp->nodo_b] += comp->corriente;
        }
    }

    for (int n = 1; n < c->num_nodos; n++) {
        double err = fabs(suma_nodo[n]);
        if (err > res.max_error_lck) res.max_error_lck = err;
        if (err >= TOL_FISICA) res.lck_ok = false;
    }

    /* 2. Verificar LVK en cada rama y balance de potencia */
    for (int i = 0; i < c->num_componentes; i++) {
        const Componente *comp = &c->lista[i];
        double va = c->voltajes_nodales[comp->nodo_a];
        double vb = c->voltajes_nodales[comp->nodo_b];
        double err_v = 0.0;

        if (comp->tipo == TIPO_RESISTENCIA) {
            err_v = fabs((va - vb) - (comp->corriente * comp->valor));
            res.potencia_disipada += comp->potencia;
        } else if (comp->tipo == TIPO_FUENTE_V) {
            err_v = fabs((va - vb) - comp->valor);
            res.potencia_suministrada += comp->potencia;
        }

        if (err_v > res.max_error_lvk) res.max_error_lvk = err_v;
        if (err_v >= TOL_FISICA) res.lvk_ok = false;
    }

    res.error_potencia = fabs(res.potencia_suministrada - res.potencia_disipada);
    if (res.error_potencia >= TOL_FISICA) {
        res.potencia_ok = false;
    }

    return res;
}