// graficos.c — a qualidade automática e a opção GRÁFICOS do menu (ver graficos.h). A decisão é pura
// (regras_graficos.c); aqui só se escolhe quando medir e se aplica o nível (posfx.c recria os alvos).
#include "graficos.h"
#include "qualidade.h"
#include "dialogo.h"
#include "ui.h"
#include <stdio.h>

static MedidorQuadros medidor;
static float vitrine_s, vitrine_t; // --vitrine-qualidade: o intervalo e o tempo desde a última troca
static int nivel_medido = -1; // o nível que está sendo medido (mudou: espera de novo antes de contar)

// Só a partida em 3D conta: o menu, a intro e as telas do fim são leves e enganariam a média. Pausado ou
// com a janela fora de foco também não (o sistema pode estar segurando os quadros).
static bool mede(const Estado *e) {
    if (e->modo_smoke || !qualidade_automatica() || e->pausado || !IsWindowFocused()) return false;
    return regras_fase_eh_rodada(e->fase) || regras_fase_eh_saida(e->fase) || e->fase == FASE_RESPOSTA_FINAL;
}

// `dt` é o tempo do quadro (limitado a DT_MAXIMO = 0,05 s, ainda bem acima do limite de 1/55 s).
void graficos_atualiza(Estado *e, float dt) {
    if (e->in.f4) e->mostra_fps = !e->mostra_fps; // vale em qualquer tela, inclusive no modo feira
    if (vitrine_s > 0.0f && (vitrine_t += dt) >= vitrine_s) { // a próxima, de cima para baixo, em ciclo
        vitrine_t = 0.0f;
        qualidade_escolhe((NivelQualidade)((qualidade()->nivel + QUALIDADE_TOTAL - 1) % QUALIDADE_TOTAL));
    }
    int nivel = (int)qualidade()->nivel;
    if (!mede(e)) {
        nivel_medido = -1; // ao voltar a medir, a espera recomeça
        return;
    }
    if (nivel != nivel_medido) {
        regras_medidor_reinicia(&medidor);
        nivel_medido = nivel;
    }
    float media = 0.0f;
    if (!regras_medidor_quadro(&medidor, dt, &media)) return;
    int novo = regras_graficos_nivel(nivel, QUALIDADE_BAIXA, media);
    if (novo == nivel) return;
    TraceLog(LOG_INFO, "PRECURSOR: qualidade automática: %.1f ms por quadro, desce para %s", media * 1000.0f,
             qualidade_nome((NivelQualidade)novo));
    qualidade_escolhe((NivelQualidade)novo);
}

// A lista do menu: 0 = automático; depois os níveis, do Alto para baixo.
static const NivelQualidade NIVEIS[4] = {QUALIDADE_ALTA, QUALIDADE_ALTA, QUALIDADE_MEDIA, QUALIDADE_BAIXA};
static const TextoId NOMES[QUALIDADE_TOTAL] = {TXT_GRAFICOS_BAIXO, TXT_GRAFICOS_MEDIO, TXT_GRAFICOS_ALTO,
                                               TXT_GRAFICOS_ULTRA};

static int posicao_na_lista(void) {
    if (qualidade_automatica()) return 0;
    NivelQualidade n = qualidade()->nivel;
    return n == QUALIDADE_MEDIA ? 2 : n == QUALIDADE_BAIXA ? 3 : 1; // o Ultra (só no debug) conta como Alto
}

void graficos_texto_menu(char *saida, size_t tamanho) {
    char valor[64];
    const char *nivel = dialogo_texto(NOMES[qualidade()->nivel]);
    if (qualidade_automatica())
        snprintf(valor, sizeof(valor), dialogo_texto(TXT_GRAFICOS_AUTO), nivel);
    else
        snprintf(valor, sizeof(valor), "%s", nivel);
    snprintf(saida, tamanho, dialogo_texto(TXT_MENU_GRAFICOS), valor);
}

void graficos_troca(int passo) {
    int i = ((posicao_na_lista() + passo) % 4 + 4) % 4;
    qualidade_define_automatica(i == 0); // o automático recomeça do Alto
    qualidade_escolhe(NIVEIS[i]);
    nivel_medido = -1;
}

// "74 FPS · 13,5 ms · AUTOMÁTICO (ALTO) · cena 1152×720": o FPS é a média da raylib (meio segundo), e o tempo
// sai dele (o de um quadro só pula demais para ler).
void graficos_desenha(const Estado *e) {
    if (!e->mostra_fps) return;
    char nivel[64], texto[160];
    const char *nome = dialogo_texto(NOMES[qualidade()->nivel]);
    if (qualidade_automatica())
        snprintf(nivel, sizeof(nivel), dialogo_texto(TXT_GRAFICOS_AUTO), nome);
    else
        snprintf(nivel, sizeof(nivel), "%s", nome);
    int fps = GetFPS(), decimos = fps > 0 ? (int)(10000.0f / (float)fps + 0.5f) : 0; // ms × 10
    snprintf(texto, sizeof(texto), dialogo_texto(TXT_FPS), fps, decimos / 10, decimos % 10, nivel,
             e->rec.alvo_largura, e->rec.alvo_altura);
    float s = ui_escala(), tamanho = 16.0f * s;
    Vector2 m = ui_mede(e, texto, tamanho);
    Rectangle caixa = {GetScreenWidth() - m.x - 28 * s, GetScreenHeight() - m.y - 26 * s, m.x + 16 * s,
                       m.y + 10 * s};
    DrawRectangleRec(caixa, Fade(BLACK, 0.65f));
    Color cor = fps >= 55 ? COR_FOSFORO : fps >= 30 ? COR_AMBAR : COR_ALARME; // verde, âmbar, vermelho
    ui_texto(e, texto, (Vector2){caixa.x + 8 * s, caixa.y + 5 * s}, tamanho, cor);
}

void graficos_vitrine(float segundos) {
    vitrine_s = segundos;
    vitrine_t = 0.0f;
    if (segundos > 0.0f) qualidade_define_automatica(false); // a vitrine escolhe; o automático não mexe
}
