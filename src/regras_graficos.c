// regras_graficos.c — a qualidade automática como regra pura (ver regras.h): sem raylib, testada em
// tests/test_regras.c. Quem mede e troca o preset é graficos.c.
#include "regras.h"

void regras_medidor_reinicia(MedidorQuadros *m) {
    *m = (MedidorQuadros){GRAFICOS_AUTO_ESPERA_S, 0.0f, 0};
}

bool regras_medidor_quadro(MedidorQuadros *m, float dt, float *media) {
    if (dt <= 0.0f) return false;
    if (m->espera > 0.0f) { // o começo não conta: troca de alvo e primeiro uso de shader dão picos
        m->espera -= dt;
        return false;
    }
    m->tempo += dt;
    m->quadros++;
    if (m->tempo < GRAFICOS_AUTO_JANELA_S) return false;
    *media = m->tempo / (float)m->quadros;
    m->tempo = 0.0f;
    m->quadros = 0;
    return true;
}

int regras_graficos_nivel(int nivel, int mais_baixo, float media) {
    return media > GRAFICOS_AUTO_LIMITE_S && nivel > mais_baixo ? nivel - 1 : nivel;
}
