// test_regras.c — regras puras e coleções, incluindo as bordas: lista vazia, vetor cheio, ruído esgotado,
// criatura sem ruídos e placar sem eventos. Roda sem abrir janela.
#include "raylib.h"
#include "checagem.h"
#include "regras.h"
#include "regras_animacao.h"
#include "colecoes.h"
#include "materiais.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static bool perto(float a, float b) {
    return fabsf(a - b) < 0.001f;
}

// [REQ:PURA-regras_nova_posicao] testa a posição nova: frente, parado, diagonal e proporcional ao dt
static void testa_movimento(void) {
    Vector3 origem = {0, 0, 0};
    Vector3 frente = regras_nova_posicao(origem, 0.0f, (Vector2){0, 1}, 2.5f, 0.1f);
    CHECK(perto(frente.z, 0.25f) && perto(frente.x, 0.0f));
    Vector3 parado = regras_nova_posicao(origem, 0.0f, (Vector2){0, 0}, 2.5f, 0.1f);
    CHECK(perto(parado.x, 0) && perto(parado.z, 0));
    Vector3 diagonal = regras_nova_posicao(origem, 0.3f, (Vector2){1, 1}, 2.0f, 0.5f);
    CHECK(perto(Vector3Length(diagonal), 1.0f)); // diagonal não é mais rápida
    Vector3 meio_dt = regras_nova_posicao(origem, 0.0f, (Vector2){0, 1}, 2.5f, 0.05f);
    CHECK(perto(meio_dt.z, 0.125f)); // movimento proporcional ao dt
}

// Analógico: a zona morta zera, a direção se mantém, a ponta chega a 1 e a curva deixa o meio mais suave
static void testa_analogico(void) {
    Vector2 parado = regras_analogico((Vector2){0.1f, 0.05f}, 0.2f, 2.0f);
    CHECK(perto(parado.x, 0) && perto(parado.y, 0));
    Vector2 ponta = regras_analogico((Vector2){0.0f, -1.0f}, 0.2f, 2.0f);
    CHECK(perto(ponta.x, 0) && perto(ponta.y, -1.0f));
    Vector2 alem = regras_analogico((Vector2){1.0f, 1.0f}, 0.2f, 2.0f); // canto do quadrado: não passa de 1
    CHECK(perto(Vector2Length(alem), 1.0f) && perto(alem.x, alem.y));
    Vector2 meio = regras_analogico((Vector2){0.6f, 0.0f}, 0.2f, 2.0f); // (0,4/0,8)² = 0,25
    CHECK(perto(meio.x, 0.25f) && perto(meio.y, 0));
}

// [REQ:PURA-regras_criatura_ve_jogador] testa o cone, a distância, a parede no meio e o esconderijo
static void testa_visao(void) {
    Vector3 olho = {0, 1.6f, 0}, frente = {0, 0, 1};
    CHECK(regras_criatura_ve_jogador(olho, frente, (Vector3){0, 1.6f, 5}, true, false));
    CHECK(!regras_criatura_ve_jogador(olho, frente, (Vector3){0, 1.6f, -5}, true, false)); // atrás
    CHECK(!regras_criatura_ve_jogador(olho, frente, (Vector3){0, 1.6f, 20}, true, false)); // longe demais
    CHECK(!regras_criatura_ve_jogador(olho, frente, (Vector3){5, 1.6f, 1}, true, false));  // fora do cone
    CHECK(!regras_criatura_ve_jogador(olho, frente, (Vector3){0, 1.6f, 5}, false, false)); // parede no meio
    CHECK(!regras_criatura_ve_jogador(olho, frente, (Vector3){0, 1.6f, 5}, true, true));   // escondido
    CHECK(regras_criatura_ve_jogador(olho, frente, (Vector3){2, 1.6f, 5}, true, false));   // dentro dos 35°
}

// [REQ:PURA-regras_ruido_percebido] testa a atenuação pela distância e o ruído esgotado
static void testa_ruido_percebido(void) {
    Ruido r = {{0, 0, 0}, 10.0f, 1.0f, RUIDO_CORRIDA};
    CHECK(perto(regras_ruido_percebido(r, (Vector3){0, 0, 0}), 1.0f));
    CHECK(perto(regras_ruido_percebido(r, (Vector3){5, 0, 0}), 0.5f));
    CHECK(perto(regras_ruido_percebido(r, (Vector3){12, 0, 0}), 0.0f));
    r.intensidade = 0.0f;
    CHECK(perto(regras_ruido_percebido(r, (Vector3){1, 0, 0}), 0.0f)); // esgotado
}

// [REQ:PURA-regras_proximo_estado_criatura] testa as transições PATRULHA, INVESTIGA, PERSEGUE e PROCURA
static void testa_estados_criatura(void) {
    PercepcaoCriatura nada = {0};
    PercepcaoCriatura viu = {.ve_jogador = true};
    PercepcaoCriatura ouviu = {.ouviu_ruido = true};
    PercepcaoCriatura chegou = {.chegou_ao_destino = true};
    PercepcaoCriatura cansou = {.tempo_no_estado = CRIATURA_PROCURA_S};
    CHECK(regras_proximo_estado_criatura(CRIATURA_PATRULHA, nada) == CRIATURA_PATRULHA);
    CHECK(regras_proximo_estado_criatura(CRIATURA_PATRULHA, ouviu) == CRIATURA_INVESTIGA);
    CHECK(regras_proximo_estado_criatura(CRIATURA_INVESTIGA, viu) == CRIATURA_PERSEGUE);
    CHECK(regras_proximo_estado_criatura(CRIATURA_INVESTIGA, chegou) == CRIATURA_PROCURA);
    CHECK(regras_proximo_estado_criatura(CRIATURA_PERSEGUE, nada) == CRIATURA_PROCURA);
    CHECK(regras_proximo_estado_criatura(CRIATURA_PROCURA, nada) == CRIATURA_PROCURA);
    CHECK(regras_proximo_estado_criatura(CRIATURA_PROCURA, cansou) == CRIATURA_PATRULHA);
    CHECK(regras_proximo_estado_criatura(CRIATURA_PROCURA, ouviu) == CRIATURA_INVESTIGA);
    PercepcaoCriatura armario = {.sabe_esconderijo = true, .tempo_no_estado = CRIATURA_PROCURA_S};
    CHECK(regras_proximo_estado_criatura(CRIATURA_PERSEGUE, armario) == CRIATURA_PERSEGUE); // vai até a porta
}

// [REQ:PURA-esqueleto] testa o rig: repouso sem deformar, IK que alcança e joelho que nunca dobra ao
// contrário
static void testa_esqueleto(void) {
    Pose p = esqueleto_pose_repouso();
    PoseGlobal g;
    Matrix m[OSSOS_TOTAL];
    esqueleto_fk(&p, &g);
    esqueleto_matrizes(&g, m);
    for (int i = 0; i < OSSOS_TOTAL; i++) { // padrão MAP: em repouso, cada junta no lugar e matriz identidade
        CHECK(Vector3Distance(g.junta[i], esqueleto_osso(i)->cabeca) < 1e-5f);
        CHECK(fabsf(m[i].m0 - 1.0f) < 1e-5f && fabsf(m[i].m12) < 1e-5f && fabsf(m[i].m13) < 1e-5f);
        CHECK(esqueleto_osso(i)->pai < i); // os pais vêm antes (a cinemática direta é uma passada só)
    }
    Vector3 tornozelo = esqueleto_osso(OSSO_PE_E)->cabeca;
    Vector3 alvo = Vector3Add(tornozelo, (Vector3){0.03f, 0.08f, -0.15f});
    float falta = esqueleto_ik(&p, &g, OSSO_COXA_E, alvo, (Vector3){0, 0, 1});
    esqueleto_fk(&p, &g);
    CHECK(falta < 1e-3f && Vector3Distance(g.junta[OSSO_PE_E], alvo) < 2e-3f); // alcançou
    Vector3 quadril = g.junta[OSSO_COXA_E], joelho = g.junta[OSSO_CANELA_E];
    Vector3 meio = Vector3Lerp(quadril, alvo, 0.5f);
    CHECK(joelho.z > meio.z); // o joelho dobra para a frente
    Vector3 longe = Vector3Add(quadril, (Vector3){0.0f, -3.0f, 0.0f});
    CHECK(esqueleto_ik(&p, &g, OSSO_COXA_E, longe, (Vector3){0, 0, 1}) > 0.5f); // não alcança...
    esqueleto_fk(&p, &g);
    Vector3 coxa = Vector3Normalize(Vector3Subtract(g.junta[OSSO_CANELA_E], g.junta[OSSO_COXA_E]));
    Vector3 canela = Vector3Normalize(Vector3Subtract(g.junta[OSSO_PE_E], g.junta[OSSO_CANELA_E]));
    CHECK(Vector3DotProduct(coxa, canela) < 0.9999f); // ...e nem assim trava a perna esticada
}

// [REQ:PURA-modelos_criatura] testa a tabela do Precursor (o alien do papelão): pais antes dos filhos, ossos
// com comprimento, o lado esquerdo em +x e joelho e cotovelo com plano de dobra (o IK precisa)
static void testa_modelos_criatura(void) {
    CHECK(esqueleto_modelo() == &MODELO_CRIATURA);
    CHECK(esqueleto_modelo()->altura_nominal > 1.0f && esqueleto_modelo()->postura.passo > 0.0f);
    for (int i = 0; i < OSSOS_TOTAL; i++) // padrão MAP: cada osso
        CHECK(esqueleto_osso(i)->pai < i && (i == OSSO_MANDIBULA || esqueleto_comprimento(i) > 0.02f));
    for (int l = 0; l < 2; l++) { // padrão MAP: os dois lados
        CHECK(LADO_SINAL(l) * esqueleto_osso(OSSO_OMBRO(l) + 1)->cabeca.x > 0.0f);
        int membros[2] = {OSSO_COXA(l), OSSO_OMBRO(l) + 1};
        for (int k = 0; k < 2; k++) { // padrão MAP: perna e braço
            const OssoRepouso *a = esqueleto_osso(membros[k]), *b = esqueleto_osso(membros[k] + 1);
            Vector3 d1 = Vector3Normalize(Vector3Subtract(a->cauda, a->cabeca));
            Vector3 d2 = Vector3Normalize(Vector3Subtract(b->cauda, b->cabeca));
            CHECK(Vector3Length(Vector3CrossProduct(d1, d2)) > sinf(3.0f * DEG2RAD)); // dobra > 3°
        }
    }
    // [REQ:PURA-esqueleto_marca_pontos] os olhos do rosto liso: meios-discos com a reta em cima
    CHECK(esqueleto_modelo()->n_marcas == 2);
    for (int i = 0; i < esqueleto_modelo()->n_marcas; i++) { // padrão MAP: cada olho
        const MarcaRosto *m = &esqueleto_modelo()->marcas[i];
        Vector3 p[MARCA_PONTOS];
        esqueleto_marca_pontos(m, p);
        CHECK(Vector3Distance(p[0], m->centro) < 1e-6f);
        for (int k = 1; k < MARCA_PONTOS; k++) {                              // padrão MAP: a borda
            CHECK(fabsf(Vector3Distance(p[k], m->centro) - m->raio) < 1e-5f); // no círculo...
            CHECK(p[k].y <= m->centro.y + 0.3f * m->raio);                    // ...na metade de baixo
        }
        CHECK(p[MARCA_PONTOS / 2 + 1].y < m->centro.y - 0.9f * m->raio); // o fundo do arco, embaixo
    }
}

static EntradaAnim entrada_anim(Vector3 pos) {
    EntradaAnim in = {0};
    in.pos = pos;
    in.escala = CRIATURA_ALTURA_M / esqueleto_modelo()->altura_nominal;
    in.base_y = esqueleto_modelo()->base_nominal;
    in.bueiro_t = -1.0f;
    return in;
}

// O tornozelo desenhado, no mundo (o corpo olha para +z: yaw 0).
static Vector3 tornozelo_no_mundo(const AnimCriatura *a, const EntradaAnim *in, int lado) {
    Vector3 j = a->global.junta[OSSO_COXA(lado) + 2];
    return (Vector3){in->pos.x + j.x * in->escala, (j.y - in->base_y) * in->escala,
                     in->pos.z + j.z * in->escala};
}

static float distancia_xz(Vector3 a, Vector3 b) {
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

// [REQ:PURA-regras_anim_passo] testa a passada: os pés alternam, o pé plantado não desliza, o comprimento
// de cada passo varia, o pé desenhado fica sobre a âncora e, ao parar, ele se acomoda e fica quieto
static void testa_anim_passos(void) {
    static AnimCriatura a;
    memset(&a, 0, sizeof(a));
    float dt = 1.0f / 60.0f, z = 0.0f, menor = 99.0f, maior = 0.0f;
    int levantou[2] = {0, 0}, ambos_no_ar = 0, deslizou = 0, longe = 0;
    Vector3 pousou[2] = {{0}};
    for (int q = 0; q < 12 * 60; q++) { // 12 s andando na velocidade da patrulha
        EntradaAnim in = entrada_anim((Vector3){0, 0, z});
        PeAnim antes[2] = {a.pe[0], a.pe[1]};
        regras_anim_passo(&a, &in, dt);
        z += CRIATURA_VEL_PATRULHA * dt;
        ambos_no_ar += a.pe[0].no_ar && a.pe[1].no_ar;
        for (int l = 0; l < 2; l++) { // padrão MAP: confere cada pé neste quadro
            bool plantado = !antes[l].no_ar && !a.pe[l].no_ar;
            deslizou += q > 0 && plantado && Vector3Distance(antes[l].ancora, a.pe[l].ancora) > 1e-5f;
            levantou[l] += !antes[l].no_ar && a.pe[l].no_ar;
            if (antes[l].no_ar && !a.pe[l].no_ar) {
                float passo = Vector3Distance(pousou[l], a.pe[l].ancora);
                if (q > 120) menor = fminf(menor, passo), maior = fmaxf(maior, passo);
                pousou[l] = a.pe[l].ancora;
            }
            longe += q > 60 && distancia_xz(tornozelo_no_mundo(&a, &in, l), a.pe[l].agora) > 0.04f;
        }
    }
    CHECK(ambos_no_ar == 0 && deslizou == 0);
    CHECK(levantou[0] >= 6 && levantou[1] >= 6 && abs(levantou[0] - levantou[1]) <= 1); // alternam
    CHECK(maior - menor > 0.03f);      // nunca dois passos iguais
    CHECK(longe == 0);                 // o pé desenhado fica sobre o ponto plantado (IK)
    for (int q = 0; q < 5 * 60; q++) { // para: 5 s no mesmo lugar
        EntradaAnim in = entrada_anim((Vector3){0, 0, z});
        regras_anim_passo(&a, &in, dt);
    }
    EntradaAnim in = entrada_anim((Vector3){0, 0, z});
    for (int l = 0; l < 2; l++) { // padrão MAP: os dois pés no chão, perto do lugar de descanso
        Vector3 n = regras_anim_neutro(&a, &in, l);
        CHECK(!a.pe[l].no_ar && Vector3Distance(a.pe[l].ancora, n) < 0.15f);
    }
}

// Maior rotação de um osso entre dois quadros (graus): uma pose que salta aparece aqui.
static float maior_salto(const Pose *antes, const Pose *depois) {
    float maior = 0.0f;
    for (int i = 0; i < OSSOS_TOTAL; i++) { // padrão FOLD: o maior ângulo entre as duas rotações
        Quaternion p = antes->local[i], q = depois->local[i];
        float d = fabsf(p.x * q.x + p.y * q.y + p.z * q.z + p.w * q.w);
        maior = fmaxf(maior, 2.0f * acosf(fminf(1.0f, d)) * RAD2DEG);
    }
    return maior;
}

// Testa parado (os pés não saem do lugar, a pose nunca congela, tiques raros: um por vez) e as
// transições entre estados (nenhum osso salta mais que alguns graus de um quadro para o outro).
static void testa_anim_parado_e_transicoes(void) {
    static AnimCriatura a;
    memset(&a, 0, sizeof(a));
    float dt = 1.0f / 60.0f, salto = 0.0f, mexeu = 0.0f;
    EntradaAnim in = entrada_anim((Vector3){3, 0, 3});
    regras_anim_passo(&a, &in, dt);
    Vector3 pe0 = a.pe[0].ancora;
    for (int q = 0; q < 90 * 60; q++) { // 90 s parado
        Pose antes = a.pose;
        regras_anim_passo(&a, &in, dt);
        mexeu = fmaxf(mexeu, maior_salto(&antes, &a.pose));
        CHECK(!a.pe[0].no_ar && !a.pe[1].no_ar);
    }
    CHECK(Vector3Distance(pe0, a.pe[0].ancora) < 1e-5f);
    CHECK(mexeu > 0.0f);                      // respira, muda o peso, mexe a cabeça
    CHECK(a.tique_n >= 4 && a.tique_n <= 15); // raros: entre 6 e 15 s um do outro
    float z = 3.0f;
    for (int q = 0; q < 14 * 60; q++) { // anda, persegue, para, lanterna, fala, distorção
        float s = q * dt;
        in.persegue = (s > 4.0f && s < 8.0f) ? 1.0f : 0.0f;
        float v =
            s < 2.0f ? 0.0f : (s < 4.0f ? CRIATURA_VEL_PATRULHA : (s < 8.0f ? CRIATURA_VEL_PERSEGUE : 0.0f));
        z += v * dt;
        in.pos = (Vector3){3, 0, z};
        in.lanterna = (s > 9.0f && s < 10.0f) ? 1.0f : 0.0f;
        in.fala = s > 10.0f && s < 11.5f;
        in.distorcao = Clamp((s - 12.0f) / 1.5f, 0.0f, 1.0f);
        Pose antes = a.pose;
        regras_anim_passo(&a, &in, dt);
        salto = fmaxf(salto, maior_salto(&antes, &a.pose));
    }
    // a 60 quadros por segundo, nenhum osso pula de pose: correndo, a perna curta dele chega a ~13° por
    // quadro; um pulo de pose de verdade passa dos 20°
    CHECK(salto < 14.0f);
}

// Testa a saída do bueiro: primeiro só as mãos aparecem (na borda, com a cabeça ainda embaixo do chão),
// depois a cabeça sobe, e no fim ele está de pé no lugar, com os pés plantados.
static void testa_anim_bueiro(void) {
    static AnimCriatura a;
    memset(&a, 0, sizeof(a));
    float total = ANIM_BUEIRO_PRE_S + ANIM_BUEIRO_SAI_S, escala = total / 6.5f, dt = 1.0f / 60.0f;
    EntradaAnim in = entrada_anim((Vector3){0, 0, 0});
    for (float t = 0.0f; t < 1.25f * escala; t += dt) { // as mãos agarram a borda
        in.bueiro_t = t;
        regras_anim_passo(&a, &in, dt);
    }
    float mao = (a.global.junta[OSSO_MAO_E].y - in.base_y) * in.escala;
    float cabeca = (esqueleto_osso(OSSO_CABECA)->cauda.y - in.base_y + a.pose.raiz.y) * in.escala;
    CHECK(fabsf(mao - 0.05f) < 0.05f); // o punho na borda (5 cm acima do chão)
    CHECK(cabeca < 0.0f);              // a cabeça ainda escondida
    for (float t = 1.25f * escala; t < 3.6f * escala; t += dt) {
        in.bueiro_t = t;
        regras_anim_passo(&a, &in, dt);
    }
    float olhos = (a.global.junta[OSSO_CABECA].y - in.base_y) * in.escala;
    CHECK(olhos > -0.3f && olhos < 0.4f); // a cabeça rente ao chão, olhando em volta
    for (float t = 3.6f * escala; t < total; t += dt) {
        in.bueiro_t = t;
        regras_anim_passo(&a, &in, dt);
    }
    CHECK(fabsf(a.pose.raiz.y) < 0.02f && !a.pe[0].no_ar && !a.pe[1].no_ar); // de pé
    in.bueiro_t = -1.0f;
    float salto = 0.0f;
    for (int q = 0; q < 90; q++) { // sai da cena para o jogo sem pular de pose
        Pose antes = a.pose;
        regras_anim_passo(&a, &in, dt);
        salto = fmaxf(salto, maior_salto(&antes, &a.pose));
    }
    CHECK(salto < 12.0f);
}

// A descida pela tubulação da cela (a saída do bueiro ao contrário): começa de pé, sem pular de pose, e
// termina com o corpo inteiro abaixo do chão (só a boca preta fica à vista).
static void testa_anim_descida(void) {
    static AnimCriatura a;
    memset(&a, 0, sizeof(a));
    float total = ANIM_BUEIRO_PRE_S + ANIM_BUEIRO_SAI_S, dt = 1.0f / 60.0f, salto = 0.0f;
    EntradaAnim in = entrada_anim((Vector3){0, 0, 0});
    for (int q = 0; q < 90; q++) // parado, de pé
        regras_anim_passo(&a, &in, dt);
    in.desce = true;
    for (float t = 0.0f; t < ANIM_CANO_DESCE_S; t += dt) {
        in.bueiro_t = total * (1.0f - t / ANIM_CANO_DESCE_S);
        Pose antes = a.pose;
        regras_anim_passo(&a, &in, dt);
        salto = fmaxf(salto, maior_salto(&antes, &a.pose));
    }
    CHECK(salto < 12.0f);
    float cabeca = (esqueleto_osso(OSSO_CABECA)->cauda.y - in.base_y + a.pose.raiz.y) * in.escala;
    float mao = (fmaxf(a.global.junta[OSSO_MAO_E].y, a.global.junta[OSSO_MAO_D].y) - in.base_y) * in.escala;
    CHECK(cabeca < 0.0f); // a cabeça abaixo do chão (como no começo da saída do bueiro)
    CHECK(mao < 0.0f);    // e as mãos já soltaram a borda
}

// [REQ:PURA-regras_falha_lanterna] testa a falha: fica entre 0,05 e 1, cai e volta, e é repetível
static void testa_falha_lanterna(void) {
    int quedas = 0, acesas = 0;
    bool na_faixa = true;
    for (int i = 0; i < 200; i++) { // 10 s a cada 50 ms
        float f = regras_falha_lanterna(i / LANTERNA_FALHA_HZ);
        if (f < 0.05f || f > 1.0f) na_faixa = false;
        if (f < 1.0f)
            quedas++;
        else
            acesas++;
    }
    CHECK(na_faixa);
    CHECK(quedas > 40 && acesas > 80); // pisca bastante, mas acende mais do que apaga
    CHECK(regras_falha_lanterna(3.21f) == regras_falha_lanterna(3.21f)); // repetível
}

// [REQ:PURA-regras_no_cone] testa o facho: no centro, na borda, fora do ângulo, longe demais e atrás
static void testa_no_cone(void) {
    Vector3 o = {0, 1.6f, 0}, frente = {0, 0, -1};
    float cos22 = cosf(22.0f * DEG2RAD);
    CHECK(regras_no_cone(o, frente, cos22, 16.0f, (Vector3){0, 1.6f, -5}));    // bem no centro
    CHECK(regras_no_cone(o, frente, cos22, 16.0f, (Vector3){1.8f, 1.6f, -5})); // dentro dos 22°
    CHECK(!regras_no_cone(o, frente, cos22, 16.0f, (Vector3){3, 1.6f, -5}));   // fora do ângulo
    CHECK(!regras_no_cone(o, frente, cos22, 16.0f, (Vector3){0, 1.6f, -20}));  // longe demais
    CHECK(!regras_no_cone(o, frente, cos22, 16.0f, (Vector3){0, 1.6f, 5}));    // atrás
}

// [REQ:PURA-regras_piscada_cela] testa a lâmpada com defeito: rara, curta, irregular e repetível
static void testa_piscada_cela(void) {
    int acendeu = 0, quadros_acesos = 0, quadros = 0;
    bool na_faixa = true;
    float antes = 0.0f;
    for (int i = 0; i < 6000; i++, quadros++) { // 60 s a cada 0,01 s
        float v = regras_piscada_cela(i * 0.01f);
        if (v < 0.0f || v > 1.0f) na_faixa = false;
        if (v > 0.0f && antes <= 0.0f) acendeu++; // cada piscada dupla acende duas vezes
        if (v > 0.0f) quadros_acesos++;
        antes = v;
    }
    CHECK(na_faixa);
    CHECK(acendeu / 2 >= 12 && acendeu / 2 <= 22);  // ~3 s em média: entre 12 e 22 piscadas em 60 s
    CHECK(quadros_acesos < quadros / 10);           // acesa menos de 10% do tempo
    CHECK(perto(regras_piscada_cela(-1.0f), 0.0f)); // tempo negativo: apagada
    CHECK(regras_piscada_cela(12.34f) == regras_piscada_cela(12.34f)); // repetível
}

// [REQ:PURA-regras_volumes_trilhas] testa silêncio, menu, passos e o coração por distância
static void testa_volumes_trilhas(void) {
    float v[TRILHA_TOTAL];
    SituacaoSom tudo = {true, true, true, true, 3.0f, true, true, true}; // silêncio vence tudo
    regras_volumes_trilhas(tudo, v);
    bool mudo = true;
    for (int i = 0; i < TRILHA_TOTAL; i++) // padrão FOLD: algum volume ficou acima de zero?
        if (v[i] > 0.0f) mudo = false;
    CHECK(mudo);
    SituacaoSom menu = {.tela_inicial = true};
    regras_volumes_trilhas(menu, v);
    CHECK(v[TRILHA_MENU] > 0.0f && perto(v[TRILHA_PASSO_ANDAR], 0.0f));
    SituacaoSom anda = {.andando = true}, corre = {.andando = true, .correndo = true};
    regras_volumes_trilhas(anda, v);
    CHECK(v[TRILHA_PASSO_ANDAR] > 0.0f && perto(v[TRILHA_PASSO_CORRER], 0.0f)); // andar: passo devagar
    regras_volumes_trilhas(corre, v);
    CHECK(v[TRILHA_PASSO_CORRER] > 0.0f && perto(v[TRILHA_PASSO_ANDAR], 0.0f)); // correr: passo rápido
    SituacaoSom longe = {.criatura_solta = true, .distancia_criatura = 20.0f};
    regras_volumes_trilhas(longe, v);
    CHECK(perto(v[TRILHA_CORACAO_NORMAL], 0.0f) && perto(v[TRILHA_CORACAO_RAPIDO], 0.0f)); // longe: nada
    SituacaoSom meio = {.criatura_solta = true, .distancia_criatura = 10.0f};
    regras_volumes_trilhas(meio, v);
    float normal_10m = v[TRILHA_CORACAO_NORMAL];
    CHECK(normal_10m > 0.0f && perto(v[TRILHA_CORACAO_RAPIDO], 0.0f)); // um pouco longe: coração normal
    SituacaoSom quase = {.criatura_solta = true, .distancia_criatura = 7.0f};
    regras_volumes_trilhas(quase, v);
    CHECK(v[TRILHA_CORACAO_NORMAL] > normal_10m); // mais perto, mais alto
    SituacaoSom colado = {.criatura_solta = true, .distancia_criatura = 3.0f};
    regras_volumes_trilhas(colado, v);
    CHECK(v[TRILHA_CORACAO_RAPIDO] > 0.0f && perto(v[TRILHA_CORACAO_NORMAL], 0.0f)); // muito perto: rápido
    SituacaoSom presa = {.criatura_solta = false, .distancia_criatura = 3.0f};
    regras_volumes_trilhas(presa, v);
    CHECK(perto(v[TRILHA_CORACAO_RAPIDO], 0.0f)); // na cela: sem coração
    SituacaoSom verdadeiro = {.radio_falando = true}, falso = {.radio_falando = true, .radio_falso = true};
    regras_volumes_trilhas(verdadeiro, v);
    CHECK(v[TRILHA_VOZ_RADIO] > 0.0f &&
          perto(v[TRILHA_VOZ_PRECURSOR], 0.0f)); // o Varela de verdade: só o rádio
    regras_volumes_trilhas(falso, v);
    CHECK(v[TRILHA_VOZ_RADIO] > 0.0f && v[TRILHA_VOZ_PRECURSOR] > 0.0f); // o falso: o canto dele por baixo
    CHECK(v[TRILHA_VOZ_PRECURSOR] < VOL_VOZ_PRECURSOR);                  // ...e baixo
}

// [REQ:PURA-regras_quadro_susto] testa o pulo até a câmera, o tremor, o clarão e a boca
static void testa_quadro_susto(void) {
    QuadroSusto inicio = regras_quadro_susto(0.0f);
    CHECK(perto(inicio.distancia, JUMPSCARE_LONGE_M) && perto(inicio.clarao, 0.0f)); // começa longe
    QuadroSusto chegou = regras_quadro_susto(JUMPSCARE_PULO_S);
    CHECK(perto(chegou.distancia, JUMPSCARE_PERTO_M) && perto(chegou.clarao, 1.0f)); // colado, com clarão
    CHECK(perto(regras_quadro_susto(-1.0f).distancia, JUMPSCARE_LONGE_M));           // tempo negativo
    bool so_aproxima = true, no_limite = true;
    int mudou = 0;
    QuadroSusto antes = inicio;
    for (int i = 1; i <= 200; i++) { // 2 s a cada 0,01 s
        QuadroSusto q = regras_quadro_susto(i * 0.01f);
        if (q.distancia > antes.distancia + 0.0001f) so_aproxima = false;
        if (fabsf(q.tremor_x) > JUMPSCARE_TREMOR_M || fabsf(q.tremor_y) > JUMPSCARE_TREMOR_M ||
            fabsf(q.giro_graus) > JUMPSCARE_TREMOR_GRAUS)
            no_limite = false;
        if (!perto(q.tremor_x, antes.tremor_x)) mudou++;
        antes = q;
    }
    CHECK(so_aproxima && no_limite);
    CHECK(perto(antes.distancia, JUMPSCARE_PERTO_M) && perto(antes.clarao, 0.0f)); // fica colado, sem clarão
    CHECK(mudou >= (int)(2.0f * JUMPSCARE_TREMOR_HZ) - 4); // treme rápido: ~40 posições novas por segundo
    CHECK(regras_quadro_susto(0.77f).tremor_y == regras_quadro_susto(0.77f).tremor_y); // repetível
    CHECK(perto(regras_quadro_susto(JUMPSCARE_PULO_S * 0.5f).boca, 0.0f)); // no pulo, a boca fechada
    float menor = 1.0f, maior = 0.0f;
    for (int i = 0; i < 150; i++) { // padrão FOLD: 1,5 s depois de escancarar, ela mastiga
        float b = regras_quadro_susto(JUMPSCARE_PULO_S + JUMPSCARE_BOCA_ABRE_S + i * 0.01f).boca;
        menor = fminf(menor, b);
        maior = fmaxf(maior, b);
    }
    CHECK(menor > 0.7f && maior <= 1.0f && maior - menor > 0.05f); // aberta, mexendo um pouco
}

// [REQ:PURA-regras_placar] testa o placar sem eventos, o total e o placar por fase
static void testa_placar(void) {
    CHECK(regras_placar(NULL, 0) == 0); // placar sem eventos
    EventoPlacar ev[] = {
        {PONTO_RODADA_SEM_ERRO, 100, FASE_R1}, {PONTO_ERRO, -25, FASE_R2},
        {PONTO_SAIDA_LIMPA, 50, FASE_S1},      {PONTO_ERRO, -25, FASE_R2},
        {PONTO_FINAL_BOM, 200, FASE_FIM_BOM},
    };
    CHECK(regras_placar(ev, 5) == 300);
    CHECK(regras_placar_da_fase(ev, 5, FASE_R2) == -50);
    CHECK(regras_placar_da_fase(ev, 5, FASE_S2) == 0);
    CHECK(regras_bonus_tempo(TEMPO_ALVO_PARTIDA_S + 10) == 0);
    CHECK(regras_bonus_tempo(TEMPO_ALVO_PARTIDA_S - 100) == 50);
}

// [REQ:PURA-regras_bonus_movimentos] pensar antes de mexer vale pontos; chutar não
static void testa_bonus_movimentos(void) {
    CHECK(regras_bonus_movimentos(2) == PONTOS_PAINEL_POUCOS_MOV);
    CHECK(regras_bonus_movimentos(MOVIMENTOS_BONUS_CHEIO) == PONTOS_PAINEL_POUCOS_MOV);
    CHECK(regras_bonus_movimentos(MOVIMENTOS_BONUS_CHEIO + 1) == PONTOS_PAINEL_POUCOS_MOV / 2);
    CHECK(regras_bonus_movimentos(MOVIMENTOS_BONUS_MEIO + 1) == 0);
    CHECK(regras_bonus_movimentos(-1) == 0);
}

// [REQ:PURA-regras_evento_do_erro] testa que só o 3º erro rompe o vidro
static void testa_evento_do_erro(void) {
    CHECK(regras_evento_do_erro(2) == EV_NENHUM);
    CHECK(regras_evento_do_erro(1) == EV_NENHUM);
    CHECK(regras_evento_do_erro(0) == EV_VIDRO_ROMPEU);
}

// [REQ:PURA-regras_tenta_porta_arquivo] testa a porta do Arquivo: antes da hora, sem a chave e com ela
static void testa_porta_arquivo(void) {
    CHECK(regras_tenta_porta_arquivo(FASE_S1, false) == PORTA_ARQUIVO_ANTES_DA_HORA);
    CHECK(regras_tenta_porta_arquivo(FASE_S1, true) == PORTA_ARQUIVO_ANTES_DA_HORA); // na S1, nem com a chave
    CHECK(regras_tenta_porta_arquivo(FASE_R2, true) == PORTA_ARQUIVO_ANTES_DA_HORA);
    CHECK(regras_tenta_porta_arquivo(FASE_S2, false) == PORTA_ARQUIVO_SEM_CHAVE);
    CHECK(regras_tenta_porta_arquivo(FASE_S2, true) == PORTA_ARQUIVO_ABRE);
}

// [REQ:PURA-regras_chave_visivel] testa que a chave só aparece na 2ª queda de energia, até ser pega
static void testa_chave_visivel(void) {
    CHECK(!regras_chave_visivel(FASE_S1, false)); // 1ª queda: o chaveiro está vazio
    CHECK(!regras_chave_visivel(FASE_R2, false));
    CHECK(regras_chave_visivel(FASE_S2, false));
    CHECK(!regras_chave_visivel(FASE_S2, true)); // já está com o jogador
    CHECK(!regras_chave_visivel(FASE_R3, false));
    CHECK(regras_interativo_ativo(INTER_CHAVEIRO, FASE_S2));
    CHECK(!regras_interativo_ativo(INTER_CHAVEIRO, FASE_S1));
    CHECK(regras_interativo_ativo(INTER_PORTA_ARQUIVO, FASE_S1)); // trancada, mas responde ("não é por aqui")
    CHECK(regras_interativo_ativo(INTER_PORTA_ARQUIVO, FASE_S2));
    CHECK(!regras_interativo_ativo(INTER_PORTA_ARQUIVO, FASE_R1));
}

// [REQ:PURA-regras_porta_passo] testa a folha da porta da sala abrindo e fechando, sem passar dos limites
static void testa_porta_sala(void) {
    CHECK(perto(regras_porta_passo(0.0f, true, 0.9f, 1.8f), 0.5f)); // metade do tempo, metade do caminho
    CHECK(perto(regras_porta_passo(0.9f, true, 1.0f, 1.8f), 1.0f)); // não passa de aberta
    CHECK(perto(regras_porta_passo(1.0f, false, 0.6f, 1.2f), 0.5f));
    CHECK(perto(regras_porta_passo(0.1f, false, 1.0f, 1.2f), 0.0f)); // nem de fechada
    CHECK(perto(regras_porta_passo(0.4f, true, 0.0f, 1.8f), 0.4f));  // sem tempo, não anda
    CHECK(regras_porta_solida(0.0f));                                // fechada segura o jogador
    CHECK(regras_porta_solida(PORTA_SOLIDA_ATE - 0.01f));
    CHECK(!regras_porta_solida(PORTA_SOLIDA_ATE));
    CHECK(!regras_porta_solida(1.0f));
    CHECK(regras_interativo_ativo(INTER_PORTA, FASE_R1)); // trancada, mas responde
    CHECK(regras_interativo_ativo(INTER_PORTA, FASE_S1)); // nas saídas, abre e fecha
    CHECK(regras_interativo_ativo(INTER_PORTA, FASE_S2));
    CHECK(!regras_interativo_ativo(INTER_PORTA, FASE_MENU));
}

// [REQ:PURA-regras_retorno_pose] testa a volta à sala: começa onde o jogador estava, para de frente para a
// porta, fica parado enquanto fecha, termina sala adentro e vira pelo lado mais curto
static void testa_retorno(void) {
    PoseJogador de = {{13.9f, 0.0f, 11.3f}, -PI * 0.5f, 0.2f};
    PoseJogador porta = {{13.65f, 0.0f, 11.0f}, PI * 0.5f, -0.05f};
    PoseJogador sala = {{11.25f, 0.0f, 11.0f}, 3.5f, 0.0f};
    float fecha = RETORNO_VIRA_S, entra = fecha + RETORNO_FECHA_S, fim = entra + RETORNO_ENTRA_S;
    PoseJogador p = regras_retorno_pose(0.0f, de, porta, sala);
    CHECK(perto(p.pos.x, de.pos.x) && perto(p.pos.z, de.pos.z) && perto(p.yaw, de.yaw));
    p = regras_retorno_pose(fecha, de, porta, sala);
    CHECK(perto(p.pos.x, porta.pos.x) && perto(p.pos.z, porta.pos.z) && perto(cosf(p.yaw), cosf(porta.yaw)));
    p = regras_retorno_pose(fecha + PORTA_FECHA_S * 0.5f, de, porta, sala); // puxando a folha
    CHECK(perto(p.pos.x, porta.pos.x) && p.pitch < porta.pitch);
    p = regras_retorno_pose(fim + 1.0f, de, porta, sala);
    CHECK(perto(p.pos.x, sala.pos.x) && perto(sinf(p.yaw), sinf(sala.yaw)) &&
          perto(cosf(p.yaw), cosf(sala.yaw)));
    CHECK(regras_retorno_etapa(0.0f) == RETORNO_VIRA);
    CHECK(regras_retorno_etapa(fecha) == RETORNO_FECHA);
    CHECK(regras_retorno_etapa(entra) == RETORNO_ENTRA);
    CHECK(regras_retorno_etapa(fim) == RETORNO_FIM);
    CHECK(perto(regras_angulo_mistura(0.1f, 2.0f * PI - 0.1f, 1.0f), -0.1f)); // 0,2 rad, não 6,08
    CHECK(perto(regras_angulo_mistura(PI * 0.5f, 3.5f, 0.5f), (PI * 0.5f + 3.5f) * 0.5f));
    CHECK(perto(regras_retorno_faixa(0.0f), 0.0f));  // as faixas entram...
    CHECK(perto(regras_retorno_faixa(entra), 1.0f)); // ...ficam no meio da cena...
    CHECK(perto(regras_retorno_faixa(fim), 0.0f));   // ...e saem no fim
    CHECK(perto(regras_retorno_luz(entra), 0.0f));   // a rodada começa com a luz da saída...
    CHECK(perto(regras_retorno_luz(fim), 1.0f));     // ...e termina com a dela
    CHECK(regras_retorno_luz(entra + RETORNO_ENTRA_S * 0.5f) > 0.3f);
}

// [REQ:PURA-regras_integridade_vidro] testa as vidas depois de 0, 1, 2 e 3 erros
static void testa_vidro(void) {
    CHECK(regras_integridade_vidro(NULL, 0, VIDAS_VIDRO) == 3); // sem rachaduras
    Rachadura r[6] = {0};
    r[0].dano = 0.5f;
    r[1].dano = 0.5f; // 1º erro em duas rachaduras
    CHECK(regras_integridade_vidro(r, 2, VIDAS_VIDRO) == 2);
    r[2].dano = 1.0f / 3.0f;
    r[3].dano = 1.0f / 3.0f;
    r[4].dano = 1.0f / 3.0f; // 2º erro em três rachaduras
    CHECK(regras_integridade_vidro(r, 5, VIDAS_VIDRO) == 1);
    r[5].dano = 1.0f;
    CHECK(regras_integridade_vidro(r, 6, VIDAS_VIDRO) == 0); // 3º erro: o vidro rompe
}

static void testa_colecao_ruidos(void) {
    ColRuidos c = {0};
    CHECK(col_ruidos_mais_forte(&c, (Vector3){0, 0, 0}, NULL) == -1); // criatura sem ruídos (lista vazia)
    col_ruidos_atualiza(&c, 0.1f);                                    // lista vazia não quebra
    CHECK(c.n == 0);
    for (int i = 0; i < MAX_RUIDOS + 3; i++)
        col_ruidos_adiciona(&c, (Ruido){{(float)i, 0, 0}, 3, 1, RUIDO_PASSO});
    CHECK(c.n == MAX_RUIDOS); // vetor cheio: descarta sem travar
    CHECK(!col_ruidos_adiciona(&c, (Ruido){{0, 0, 0}, 3, 1, RUIDO_PASSO}));

    ColRuidos d = {0};
    col_ruidos_adiciona(&d, (Ruido){{0, 0, 0}, 3.0f, 1.0f, RUIDO_PASSO});
    col_ruidos_adiciona(&d, (Ruido){{8, 0, 0}, 10.0f, 1.0f, RUIDO_CORRIDA});
    float intensidade = 0;
    CHECK(col_ruidos_mais_forte(&d, (Vector3){7, 0, 0}, &intensidade) == 1); // o da corrida, mais perto
    CHECK(intensidade > 0.8f);
    col_ruidos_atualiza(&d, 2.0f); // ruído esgotado sai do vetor
    CHECK(d.n == 0);
}

static void testa_colecao_eventos(void) {
    ColEventos c = {0};
    col_eventos_acumula(&c, (EventoPlacar){PONTO_ERRO, -25, FASE_R2});
    col_eventos_acumula(&c, (EventoPlacar){PONTO_ERRO, -25, FASE_R2}); // mesmo tipo e fase: soma no último
    CHECK(c.n == 1 && c.itens[0].pontos == -50);
    col_eventos_acumula(&c, (EventoPlacar){PONTO_ERRO, -25, FASE_R3}); // fase nova: evento novo
    CHECK(c.n == 2);
    for (int i = 0; i < MAX_EVENTOS + 5; i++)
        col_eventos_adiciona(&c, (EventoPlacar){PONTO_RODADA_SEM_ERRO, 1, FASE_R1});
    CHECK(c.n == MAX_EVENTOS); // vetor cheio: descarta sem travar
    CHECK(regras_placar(c.itens, c.n) == -75 + (MAX_EVENTOS - 2));
}

static void testa_colecao_particulas(void) {
    ColParticulas c = {0};
    col_particulas_adiciona(&c, (Particula){{0, 1, 0}, {0, 0, 0}, 1.0f, 1.0f, PARTICULA_POEIRA});
    col_particulas_adiciona(&c,
                            (Particula){{0, 1, 0}, {100, 0, 0}, 5.0f, 5.0f, PARTICULA_FAGULHA}); // vai sair
    col_particulas_adiciona(&c,
                            (Particula){{0, 1, 0}, {0, 0, 0}, 0.05f, 1.0f, PARTICULA_POEIRA}); // vai morrer
    col_particulas_atualiza(&c, 0.1f, (Vector3){-5, -5, -5}, (Vector3){5, 5, 5});
    CHECK(c.n == 1);
    CHECK(c.itens[0].vida < 1.0f);
}

static void testa_colecao_rachaduras(void) {
    ColRachaduras c = {0};
    col_rachaduras_adiciona(&c, (Rachadura){.comprimento = 0, .comprimento_alvo = 0.3f, .dano = 1});
    col_rachaduras_atualiza(&c, 0.05f);
    CHECK(c.itens[0].comprimento > 0.0f && c.itens[0].comprimento < 0.3f);
    for (int i = 0; i < 40; i++)
        col_rachaduras_atualiza(&c, 0.05f);
    CHECK(perto(c.itens[0].comprimento, 0.3f));
}

static void testa_colecao_paredes(void) {
    ColParedes c = {0};
    CHECK(!col_paredes_colide(&c, (Vector3){0, 0, 0}, 0.3f, 1.8f)); // sem paredes
    col_paredes_adiciona(&c, (Parede){{2, 0, -1}, {4, 3, 1}, PAREDE_MURO});
    CHECK(!col_paredes_colide(&c, (Vector3){0, 0, 0}, 0.3f, 1.8f));
    CHECK(col_paredes_colide(&c, (Vector3){1.8f, 0, 0}, 0.3f, 1.8f));
    CHECK(perto(col_paredes_distancia_raio(&c, (Vector3){0, 1, 0}, (Vector3){1, 0, 0}, 14.0f), 2.0f));
    CHECK(perto(col_paredes_distancia_raio(&c, (Vector3){0, 1, 0}, (Vector3){-1, 0, 0}, 14.0f), 14.0f));
}

static void testa_colecao_interativos(void) {
    ColInterativos c = {0};
    col_interativos_adiciona(&c, (Interativo){INTER_CONSOLE, {0, 1, 2}, {0.5f, 0.5f, 0.3f}, {0, 0, -1}});
    col_interativos_adiciona(&c, (Interativo){INTER_ARMARIO, {0, 1, -2}, {0.5f, 1, 0.3f}, {0, 0, 1}});
    col_interativos_adiciona(&c, (Interativo){INTER_PAINEL1, {3, 1, 0}, {0.5f, 0.5f, 0.1f}, {-1, 0, 0}});
    CHECK(col_interativos_na_mira(&c, (Vector3){0, 1, 0}, (Vector3){0, 0, 1}, 3.0f) == 0);
    CHECK(col_interativos_na_mira(&c, (Vector3){0, 1, 0}, (Vector3){0, 0, -1}, 3.0f) == 1);
    CHECK(col_interativos_na_mira(&c, (Vector3){0, 1, 0}, (Vector3){0, 1, 0}, 3.0f) ==
          -1);                                // olhando pro teto
    col_interativos_filtra_fase(&c, FASE_S1); // na saída 1: armário e painel 1
    CHECK(c.n == 2 && c.itens[0].tipo == INTER_ARMARIO && c.itens[1].tipo == INTER_PAINEL1);
    col_interativos_filtra_fase(&c, FASE_MENU);
    CHECK(c.n == 0);
}

// [REQ:PURA-regras_monta_texto] testa {NOME}, {PROF}, {x|y}, marcador desconhecido e o corte sem quebrar
// acento
static void testa_monta_texto(void) {
    Marcador m[] = {{"NOME", "Inês"}, {"PROF", "Professora"}};
    char s[64];
    regras_monta_texto("Olá, {PROF} {NOME}. Bem-vind{o|a}.", m, 2, true, s, sizeof(s));
    CHECK(strcmp(s, "Olá, Professora Inês. Bem-vinda.") == 0);
    regras_monta_texto("Saiu viv{o|a}.", m, 2, false, s, sizeof(s));
    CHECK(strcmp(s, "Saiu vivo.") == 0); // masculino: a primeira opção
    regras_monta_texto("{XYZ} e {sem fim", m, 2, false, s, sizeof(s));
    CHECK(strcmp(s, "{XYZ} e {sem fim") == 0); // desconhecido e chave aberta ficam como estão
    regras_monta_texto("sem marcador", NULL, 0, false, s, sizeof(s));
    CHECK(strcmp(s, "sem marcador") == 0);
    char curto[4]; // cabem 3 bytes: "In" e o "ê" (2 bytes) não cabe inteiro
    regras_monta_texto("{NOME}", m, 2, false, curto, sizeof(curto));
    CHECK(strcmp(curto, "In") == 0);
}

// [REQ:PURA-regras_nome_edita] testa letras com acento, o limite de letras, o Backspace e os espaços
// recusados
static void testa_nome_edita(void) {
    char nome[40] = "";
    CHECK(!regras_nome_edita(nome, sizeof(nome), 16, ' ')); // não começa com espaço
    CHECK(regras_nome_edita(nome, sizeof(nome), 16, 'J'));
    CHECK(regras_nome_edita(nome, sizeof(nome), 16, 0xE3)); // ã
    CHECK(strcmp(nome, "Jã") == 0);
    CHECK(regras_nome_edita(nome, sizeof(nome), 16, ' '));
    CHECK(!regras_nome_edita(nome, sizeof(nome), 16, ' ')); // dois espaços seguidos
    CHECK(!regras_nome_edita(nome, sizeof(nome), 16, '7')); // número
    CHECK(regras_nome_edita(nome, sizeof(nome), 16, NOME_APAGAR));
    CHECK(regras_nome_edita(nome, sizeof(nome), 16, NOME_APAGAR)); // apaga o "ã" inteiro (2 bytes)
    CHECK(strcmp(nome, "J") == 0);
    for (int i = 0; i < 20; i++) // tenta digitar 20 "é"; só cabem 15 (16 letras com o J)
        regras_nome_edita(nome, sizeof(nome), 16, 0xE9);
    CHECK(strlen(nome) == 1 + 15 * 2);
    char pequeno[4] = "";
    CHECK(!regras_nome_edita(pequeno, sizeof(pequeno), 16, NOME_APAGAR)); // apagar o vazio não faz nada
    CHECK(regras_nome_edita(pequeno, sizeof(pequeno), 16, 'a') &&
          regras_nome_edita(pequeno, sizeof(pequeno), 16, 'b'));
    CHECK(!regras_nome_edita(pequeno, sizeof(pequeno), 16, 0xE7)); // o "ç" (2 bytes) não cabe mais
    char minusculo[40] = "";
    const int digitado[] = {'j', 'o', 0xE3, 'o', ' ', 0xE9, 'd', 'e', 'r'}; // "joão éder"
    for (int i = 0; i < 9; i++) // padrão FOLD: cada letra digitada entra no nome
        regras_nome_edita(minusculo, sizeof(minusculo), 16, digitado[i]);
    CHECK(strcmp(minusculo, "Jo\xC3\xA3o \xC3\x89"
                            "der") == 0); // "João Éder": só o começo de cada palavra
}

// ================================================================== texturas procedurais (materiais.c)
// [REQ:PURA-materiais] testa o ruído (faixa, determinismo, repetição sem emenda) e os materiais
static void testa_ruido_materiais(void) {
    CHECK(materiais_hash(3, 7, 1985u) == materiais_hash(3, 7, 1985u)); // mesma entrada, mesmo número
    CHECK(materiais_hash(3, 7, 1985u) != materiais_hash(3, 7, 1986u)); // a semente muda o resultado
    int fora = 0;
    // padrão FOLD: conta amostras fora de [0, 1)
    for (int i = 0; i < 200; i++) {
        float r = materiais_ruido(i * 0.37f, i * 0.11f, 8, 8, 7u),
              f = materiais_fbm(i / 200.0f, 0.5f, 4, 4, 4, 7u);
        fora += r < 0.0f || r >= 1.0f || f < 0.0f || f >= 1.0f;
    }
    CHECK(fora == 0);
    CHECK(perto(materiais_ruido(2.3f, 1.7f, 8, 4, 9u), materiais_ruido(10.3f, 5.7f, 8, 4, 9u))); // período
    float salto = 0.0f;
    // padrão FOLD: o maior salto entre a borda direita e a esquerda (a textura repete sem emenda)
    for (int i = 0; i < 32; i++) {
        float v = (i + 0.5f) / 32.0f;
        salto = fmaxf(
            salto, fabsf(materiais_fbm(0.0005f, v, 12, 6, 4, 3u) - materiais_fbm(0.9995f, v, 12, 6, 4, 3u)));
    }
    CHECK(salto < 0.02f);
}

// Brilho médio perto de 1 (a cor da paleta continua sendo a cor do material: nada fica escuro demais) e
// mistura em [0, 1]; mesma semente, mesmo pixel.
static void testa_materiais(void) {
    for (int m = 0; m < MATERIAL_TOTAL; m++) {
        float soma = 0.0f;
        int invalidos = 0;
        // padrão FOLD: soma do brilho numa grade de 48 × 48 pixels
        for (int i = 0; i < 48 * 48; i++) {
            PixelMaterial p =
                materiais_pixel((TipoMaterial)m, (i % 48 + 0.5f) / 48, (i / 48 + 0.5f) / 48, 0.8f, 1985u);
            soma += p.brilho;
            invalidos += p.brilho < 0.15f || p.brilho > 2.0f || p.mistura < 0.0f || p.mistura > 1.0f;
        }
        float media = soma / (48 * 48);
        CHECK(invalidos == 0);
        CHECK(media > 0.7f && media < 1.15f);
    }
    PixelMaterial a = materiais_pixel(MATERIAL_CONCRETO, 0.3f, 0.6f, 0.8f, 1985u);
    PixelMaterial b = materiais_pixel(MATERIAL_CONCRETO, 0.3f, 0.6f, 0.8f, 1985u);
    CHECK(a.brilho == b.brilho && a.mistura == b.mistura);
    PixelMaterial limpo = materiais_pixel(MATERIAL_AZULEJO, 0.3f, 0.6f, 0.0f, 1985u); // sujeira 0
    CHECK(limpo.mistura >= 0.0f && limpo.mistura <= 1.0f);
}

static void testa_decalques(void) {
    CHECK(materiais_mancha(DECALQUE_UMIDADE, 0.0f, 0.5f, 1u) == 0.0f); // some na borda
    CHECK(materiais_mancha(DECALQUE_ARRASTO, 0.5f, 1.0f, 1u) == 0.0f);
    CHECK(materiais_mancha(DECALQUE_UMIDADE, 0.5f, 0.35f, 1u) > 0.3f); // e existe no meio
    CHECK(materiais_mancha(DECALQUE_POSTO, 0.5f, 0.5f, 1u) == 0.0f);   // placa de texto não é mancha
    for (int d = DECALQUE_MOLHADO; d <= DECALQUE_POEIRA; d++) { // padrão MAP: água e poeira somem na borda
        CHECK(materiais_mancha((Decalque)d, 0.0f, 0.5f, 1u) == 0.0f);
        CHECK(materiais_mancha((Decalque)d, 0.5f, 1.0f, 1u) == 0.0f);
    }
    float minimo = 1.0f, maximo = 0.0f;
    // padrão FOLD: faixa do desgaste da tinta de estêncil
    for (int i = 0; i < 256; i++) {
        float d = materiais_desgaste((i % 16 + 0.5f) / 16, (i / 16 + 0.5f) / 16, 5u);
        minimo = fminf(minimo, d);
        maximo = fmaxf(maximo, d);
    }
    CHECK(minimo >= 0.0f && maximo <= 1.0f && maximo > 0.5f);
}

// [REQ:PURA-materiais_uv] testa a UV de mundo: em metros, emendada entre caixas e presa ao teto
static void testa_uv_mundo(void) {
    Vector2 m = {6.0f, PE_DIREITO}, zero = {0.0f, 0.0f};
    Vector2 topo = materiais_uv((Vector3){4.0f, PE_DIREITO, 10.0f}, 2, m, zero, PE_DIREITO);
    Vector2 chao = materiais_uv((Vector3){4.0f, 0.0f, 10.0f}, 2, m, zero, PE_DIREITO);
    CHECK(perto(topo.y, 0.0f) && perto(chao.y, 1.0f)); // v = 0 no teto, 1 no chão
    Vector2 a = materiais_uv((Vector3){1.0f, 1.0f, 10.0f}, 2, m, zero, PE_DIREITO);
    Vector2 b = materiais_uv((Vector3){4.0f, 1.0f, 10.0f}, 2, m, zero, PE_DIREITO);
    CHECK(perto(b.x - a.x, 0.5f)); // 3 m numa repetição de 6 m: meia textura (nada estica)
    Vector2 x1 = materiais_uv((Vector3){16.0f, 2.0f, 7.0f}, 0, m, zero, PE_DIREITO);
    CHECK(perto(x1.x, 7.0f / 6.0f) && perto(x1.y, (PE_DIREITO - 2.0f) / PE_DIREITO)); // face em x usa z
    Vector2 piso = materiais_uv((Vector3){3.0f, 0.0f, 5.0f}, 1, (Vector2){2.0f, 2.0f}, zero, PE_DIREITO);
    CHECK(perto(piso.x, 1.5f) && perto(piso.y, 2.5f));
    Vector2 d =
        materiais_uv((Vector3){3.0f, 0.0f, 5.0f}, 1, (Vector2){2.0f, 2.0f}, (Vector2){0.25f, 0.5f}, 0);
    CHECK(perto(d.x, 1.75f) && perto(d.y, 3.0f)); // o deslocamento só soma
    Vector2 sem_metros = materiais_uv((Vector3){3.0f, 0.0f, 5.0f}, 1, zero, zero, 0); // metros 0 → 1 (sem /0)
    CHECK(perto(sem_metros.x, 3.0f));
}

// [REQ:PURA-regras_falha_texto] testa a legenda com defeito: rara, curta, repetível, sem quebrar acentos
static void testa_falha_texto(void) {
    const char *rotulo = "GEN. VARELA (r\xC3\xA1"
                         "dio)"; // "GEN. VARELA (rádio)"
    char s[64], de_novo[64];
    int falhas = 0, inicios = 0;
    bool antes = false, acento_intacto = true, calma_igual = true, falha_muda = false;
    for (int i = 0; i < 1000; i++) { // padrão FOLD: 10 s, a cada 0,01 s, contando as falhas
        bool f = regras_falha_texto(rotulo, i * 0.01f, s, sizeof(s));
        falhas += f;
        inicios += f && !antes;
        antes = f;
        if (strlen(s) != strlen(rotulo) || strstr(s, "\xC3\xA1") == NULL) acento_intacto = false;
        if (!f && strcmp(s, rotulo) != 0) calma_igual = false;
        if (f && strcmp(s, rotulo) != 0) falha_muda = true;
    }
    CHECK(falhas > 0 && falhas < 250); // falha às vezes, mas fica legível quase o tempo todo
    CHECK(inicios >= 4);               // várias vezes em 10 s (mais ou menos uma a cada 1,4 s)
    CHECK(acento_intacto && calma_igual && falha_muda);
    regras_falha_texto(rotulo, 3.21f, s, sizeof(s));
    regras_falha_texto(rotulo, 3.21f, de_novo, sizeof(de_novo));
    CHECK(strcmp(s, de_novo) == 0); // repetível: o mesmo instante, a mesma falha
    char curto[5];
    regras_falha_texto(rotulo, 0.0f, curto, sizeof(curto));
    CHECK(strlen(curto) == 4); // nunca passa do tamanho
    CHECK(!regras_falha_texto(rotulo, -1.0f, s, sizeof(s)) &&
          strcmp(s, rotulo) == 0); // tempo negativo: calmo
}

// [REQ:PURA-regras_ranking_insere] maior placar na frente; empate: o mais rápido; cheio: o pior sai
static void testa_ranking_insere(void) {
    static Ranking r; // grande: fora da pilha
    r.n = 0;
    EntradaRanking a = {300, 200, true, true, "Inês"}, b = {150, 100, false, false, "Ari"};
    EntradaRanking c = {300, 150, true, false, "Moura"}, d = {300, 150, false, true, "Lia"};
    CHECK(regras_ranking_insere(&r, &a) == 0);
    CHECK(regras_ranking_insere(&r, &b) == 1);
    CHECK(regras_ranking_insere(&r, &c) == 0); // mesmo placar da Inês, mais rápido
    CHECK(regras_ranking_insere(&r, &d) == 1); // empate total com Moura: quem chegou antes fica na frente
    CHECK(r.n == 4 && strcmp(r.itens[2].nome, "Inês") == 0 && strcmp(r.itens[3].nome, "Ari") == 0);
    r.n = 0;
    for (int i = 0; i < RANKING_MAX; i++) { // padrão MAP: enche com placares 1000, 990, ...
        EntradaRanking x = {1000 - i * 10, 60, true, true, "X"};
        regras_ranking_insere(&r, &x);
    }
    EntradaRanking pior = {-5000, 60, false, false, "Pior"}, meio = {995, 60, true, true, "Meio"};
    CHECK(regras_ranking_insere(&r, &pior) == -1 && r.n == RANKING_MAX);
    CHECK(regras_ranking_insere(&r, &meio) == 1 && r.n == RANKING_MAX); // entra e o último sai
    CHECK(r.itens[RANKING_MAX - 1].placar == 1000 - (RANKING_MAX - 2) * 10);
}

// [REQ:PURA-regras_ranking_le_linha] ida e volta pelo arquivo; linhas estragadas são recusadas
static void testa_ranking_linha(void) {
    EntradaRanking a = {-25, 431, false, true, "Maria Inês"}, b;
    char linha[96];
    CHECK(regras_ranking_escreve_linha(&a, linha, sizeof(linha)) > 0);
    CHECK(regras_ranking_le_linha(linha, &b));
    CHECK(b.placar == -25 && b.segundos == 431 && !b.vitoria && b.feminino &&
          strcmp(b.nome, "Maria Inês") == 0);
    CHECK(regras_ranking_le_linha("300;120;1;0;Ari\r\n", &b) && strcmp(b.nome, "Ari") == 0);
    CHECK(!regras_ranking_le_linha("", &b));
    CHECK(!regras_ranking_le_linha("300;120;1;0;", &b));     // sem nome
    CHECK(!regras_ranking_le_linha("abc;120;1;0;Ari", &b));  // placar não é número
    CHECK(!regras_ranking_le_linha("300;-4;1;0;Ari", &b));   // tempo negativo
    CHECK(!regras_ranking_le_linha("300;120;1;0;A;ri", &b)); // ';' no nome quebraria o arquivo
    CHECK(regras_ranking_escreve_linha(&a, linha, 8) == -1); // não coube
}

// [REQ:SANIDADE] testa a queda pela distância, o armário, a espera da recuperação, os bônus e o grão
static void testa_sanidade_queda(void) {
    float longe = regras_sanidade_passo(50.0f, SANIDADE_RAIO + 0.5f, 1.0f, false, 0.0f, true, 1.0f);
    CHECK(perto(longe, 50.0f)); // fora do raio e ainda esperando: não muda
    float borda = regras_sanidade_passo(50.0f, SANIDADE_RAIO - 0.001f, 1.0f, false, 0.0f, true, 1.0f);
    CHECK(fabsf((50.0f - borda) - SANIDADE_QUEDA_MIN * SANIDADE_ACELERA_LONGE) < 0.01f); // já desce, 1,5×
    float a9 = regras_sanidade_passo(50.0f, 9.0f, 1.0f, false, 0.0f, true, 1.0f);
    float a5 = regras_sanidade_passo(50.0f, 5.0f, 1.0f, false, 0.0f, true, 1.0f);
    float a2 = regras_sanidade_passo(50.0f, 2.0f, 1.0f, false, 0.0f, true, 1.0f);
    CHECK(a9 < borda && a5 < a9 && a2 < a5);                               // mais perto, cai mais
    CHECK(perto(a2, 50.0f - SANIDADE_QUEDA_MAX * SANIDADE_ACELERA_PERTO)); // colado: a queda máxima, 2×
    float escondido = regras_sanidade_passo(50.0f, 5.0f, 1.0f, true, 0.0f, true, 1.0f);
    CHECK(escondido > a5 && escondido < 50.0f); // no armário cai menos, mas cai
    float surgindo = regras_sanidade_passo(50.0f, 2.0f, 0.0f, false, 0.0f, true, 1.0f);
    CHECK(perto(surgindo, 50.0f)); // ainda dentro do duto: nada
    CHECK(perto(regras_sanidade_passo(1.0f, 1.0f, 1.0f, false, 0.0f, true, 1.0f), 0.0f)); // nunca < 0
    float s = SANIDADE_MAX;
    for (int i = 0; i < 270; i++) // padrão FOLD: 4,5 s colado nela a 60 FPS
        s = regras_sanidade_passo(s, SANIDADE_PERTO, 1.0f, false, 0.0f, true, 1.0f / 60.0f);
    CHECK(s < 1.0f);
}

static void testa_sanidade_recupera(void) {
    float meia_espera = SANIDADE_ESPERA_REGEN * 0.5f;
    float esperando = regras_sanidade_passo(50.0f, 20.0f, 1.0f, false, meia_espera, true, 1.0f);
    CHECK(perto(esperando, 50.0f)); // corredor: ainda dentro da espera curta
    float depois = regras_sanidade_passo(50.0f, 20.0f, 1.0f, false, SANIDADE_ESPERA_REGEN, true, 1.0f);
    CHECK(perto(depois, 50.0f + SANIDADE_REGEN));
    float bem_longe = regras_sanidade_passo(50.0f, 60.0f, 1.0f, false, SANIDADE_ESPERA_REGEN, true, 1.0f);
    CHECK(perto(bem_longe, depois)); // volta contínua e sempre igual: não depende da distância
    // Entre SANIDADE_RAIO_VOLTA e SANIDADE_RAIO: chegando (tempo_longe 0), cai; afastando, já volta.
    float entre = (SANIDADE_RAIO_VOLTA + SANIDADE_RAIO) * 0.5f;
    CHECK(regras_sanidade_passo(50.0f, entre, 1.0f, false, 0.0f, true, 1.0f) < 50.0f);
    CHECK(perto(regras_sanidade_passo(50.0f, entre, 1.0f, false, SANIDADE_ESPERA_REGEN, true, 1.0f), depois));
    float dentro = SANIDADE_RAIO_VOLTA - 0.5f; // mais perto que o raio da volta: cai sempre
    CHECK(regras_sanidade_passo(50.0f, dentro, 1.0f, false, SANIDADE_ESPERA_REGEN, true, 1.0f) < 50.0f);
    float sala = regras_sanidade_passo(50.0f, 2.0f, 1.0f, false, 0.0f, false, 1.0f);
    CHECK(perto(sala, 50.0f + SANIDADE_REGEN)); // na rodada sobe na hora (a criatura está contida)
    CHECK(perto(regras_sanidade_passo(99.9f, 20.0f, 1.0f, false, 10.0f, false, 1.0f), SANIDADE_MAX));
}

static void testa_sanidade_bonus(void) {
    CHECK(perto(regras_sanidade_bonus(10.0f, EV_RODADA_CONCLUIDA), 10.0f + SANIDADE_BONUS_RODADA));
    CHECK(perto(regras_sanidade_bonus(10.0f, EV_SAIDA_CONCLUIDA), 10.0f + SANIDADE_BONUS_SAIDA));
    CHECK(perto(regras_sanidade_bonus(90.0f, EV_SAIDA_CONCLUIDA), SANIDADE_MAX)); // limita em 100
    CHECK(perto(regras_sanidade_bonus(10.0f, EV_PEGO), SANIDADE_PISO_RECOMECO));
    CHECK(perto(regras_sanidade_bonus(10.0f, EV_VIDRO_ROMPEU), SANIDADE_PISO_RECOMECO));
    CHECK(perto(regras_sanidade_bonus(80.0f, EV_PEGO), 80.0f)); // o piso não baixa ninguém
    CHECK(perto(regras_sanidade_bonus(3.0f, EV_INICIAR), SANIDADE_MAX));
    CHECK(perto(regras_sanidade_bonus(3.0f, EV_NENHUM), 3.0f));
    CHECK(perto(regras_sanidade_conectivos(20.0f, 1, 2), 20.0f + SANIDADE_BONUS_CONECTIVO));
    CHECK(perto(regras_sanidade_conectivos(20.0f, 2, 0), 20.0f)); // partida nova zerou: sem bônus
    CHECK(perto(regras_sanidade_conectivos(20.0f, 2, 2), 20.0f));
}

static void testa_sanidade_intensidade(void) {
    CHECK(perto(regras_sanidade_intensidade(100.0f), 0.0f)); // cheia: nada na tela
    CHECK(perto(regras_sanidade_intensidade(99.0f), 0.01f));
    CHECK(perto(regras_sanidade_intensidade(50.0f), 0.5f));
    CHECK(perto(regras_sanidade_intensidade(20.0f), 0.8f));
    CHECK(perto(regras_sanidade_intensidade(0.0f), 1.0f));
    CHECK(perto(regras_sanidade_intensidade(-5.0f), 1.0f)); // sempre entre 0 e 1
    CHECK(perto(regras_sanidade_intensidade(140.0f), 0.0f));
    float antes = 0.0f;
    bool linear = true;
    for (int s = 100; s >= 0; s--) { // padrão FOLD: cada ponto perdido soma 0,01, sem curva
        float g = regras_sanidade_intensidade((float)s);
        linear = linear && perto(g - antes, s == 100 ? 0.0f : 0.01f);
        antes = g;
    }
    CHECK(linear);
}

// [REQ:PURA-regras_surto] sanidade zerada: o surto entra e sai suave; a visão falha alternando
static void testa_surto(void) {
    CHECK(perto(regras_surto_passo(0.0f, 0.0f, SURTO_ENTRA_S), 1.0f)); // zerada: chega ao máximo
    CHECK(perto(regras_surto_passo(1.0f, 30.0f, SURTO_SAI_S), 0.0f));  // voltou: some
    CHECK(perto(regras_surto_passo(0.0f, 30.0f, 1.0f), 0.0f));         // com sanidade, nada
    float meio = regras_surto_passo(0.0f, 0.0f, SURTO_ENTRA_S * 0.5f);
    CHECK(meio > 0.4f && meio < 0.6f); // entra aos poucos
    int falhas = 0, seguidas = 0;
    bool na_faixa = true;
    float antes = 1.0f;
    for (int i = 0; i < 1100; i++) { // padrão FOLD: 100 s, um valor por sorteio
        float v = regras_surto_piscada((i + 0.5f) / SURTO_FALHA_HZ);
        if (v < SURTO_ESCURO_MIN - 0.001f || v > 1.0f) na_faixa = false;
        if (v < 1.0f) falhas++;
        if (v < 1.0f && antes < 1.0f) seguidas++;
        antes = v;
    }
    CHECK(na_faixa);
    CHECK(seguidas == 0);                // falha e volta: nunca duas seguidas
    CHECK(falhas > 150 && falhas < 450); // pisca bastante, mas fica acesa a maior parte do tempo
    CHECK(regras_surto_piscada(7.3f) == regras_surto_piscada(7.3f)); // repetível
}

// [REQ:PURA-regras_respiracao] a linha vai e volta, acelera a cada erro e acerta só dentro da faixa
static void testa_respiracao(void) {
    float p = RESP_PERIODO_S;
    CHECK(perto(regras_respiracao_linha(0.0f, p), 0.0f));
    CHECK(perto(regras_respiracao_linha(p * 0.5f, p), 0.5f));
    CHECK(perto(regras_respiracao_linha(p, p), 1.0f));          // chegou na ponta direita...
    CHECK(perto(regras_respiracao_linha(p * 1.25f, p), 0.75f)); // ...e volta
    CHECK(perto(regras_respiracao_linha(p * 2.0f, p), 0.0f));   // de novo na esquerda
    CHECK(perto(regras_respiracao_linha(1.0f, 0.0f), 0.0f));    // período inválido: parada na ponta
    bool dentro = true;
    for (int i = 0; i < 500; i++) { // padrão FOLD: em qualquer instante, sempre dentro da barra
        float l = regras_respiracao_linha(i * 0.037f, p);
        dentro = dentro && l >= 0.0f && l <= 1.0f;
    }
    CHECK(dentro);
    CHECK(perto(regras_respiracao_periodo(0), RESP_PERIODO_S));
    CHECK(regras_respiracao_periodo(1) < regras_respiracao_periodo(0)); // cada erro: mais rápida
    CHECK(regras_respiracao_periodo(2) < regras_respiracao_periodo(1));
    CHECK(regras_respiracao_acertou(0.5f, 0.5f, 0.16f));
    CHECK(regras_respiracao_acertou(0.58f, 0.5f, 0.16f)); // na borda da faixa ainda vale
    CHECK(!regras_respiracao_acertou(0.6f, 0.5f, 0.16f)); // fora dela, não
    CHECK(!regras_respiracao_acertou(0.41f, 0.5f, 0.16f));
}

// [REQ:PURA-regras_armario] o armário só chama o Precursor até a porta se ele vinha atrás de quem entrou
static void testa_armario(void) {
    CHECK(!regras_armario_perseguido(false, CRIATURA_PERSEGUE, true)); // no duto: ninguém vem
    CHECK(!regras_armario_perseguido(true, CRIATURA_PATRULHA, false)); // patrulhando longe: só esconde
    CHECK(!regras_armario_perseguido(true, CRIATURA_INVESTIGA, false)); // atrás de um barulho, não da pessoa
    CHECK(regras_armario_perseguido(true, CRIATURA_PERSEGUE, false));
    CHECK(regras_armario_perseguido(true, CRIATURA_PROCURA, false)); // acabou de perder de vista
    CHECK(regras_armario_perseguido(true, CRIATURA_PATRULHA, true)); // está vendo agora
    CHECK(regras_armario_chegou(true, CRIATURA_PROCURA, RESP_CHEGA_M));
    CHECK(regras_armario_chegou(true, CRIATURA_INVESTIGA, 1.0f)); // ouviu algo e veio: continua a caçada
    CHECK(!regras_armario_chegou(true, CRIATURA_PROCURA, RESP_CHEGA_M + 0.5f)); // ainda longe
    CHECK(!regras_armario_chegou(true, CRIATURA_PATRULHA, 1.0f));  // desistiu: passa sem parar
    CHECK(!regras_armario_chegou(false, CRIATURA_PERSEGUE, 1.0f)); // ninguém vinha atrás
}

// [REQ:PURA-regras_fita_tomada] a fita do avistamento segue a intro: foto certa, cortes com falha e a queda
static void testa_fita_tomada(void) {
    TomadaFita t = regras_fita_tomada(0, 0.0f, 0.0f);
    CHECK(t.foto == 0 && perto(t.falha, 1.0f)); // a fita começa pegando o sinal...
    t = regras_fita_tomada(0, 10.0f, FITA_ENTRADA_S);
    CHECK(t.foto == 0 && perto(t.falha, 0.0f)); // ...e logo firma
    t = regras_fita_tomada(1, FITA_TROCA_LETRA - 1.0f, 1.0f);
    CHECK(t.foto == 1 && perto(t.falha, 0.0f));
    t = regras_fita_tomada(1, FITA_TROCA_LETRA, 1.0f);
    CHECK(t.foto == 2 && perto(t.falha, 1.0f)); // o feixe entra com um corte
    t = regras_fita_tomada(1, 999.0f, 1.0f);
    CHECK(t.foto == 2 && perto(t.falha, 0.0f)); // ENTER pulou a digitação: feixe, sem falha presa
    t = regras_fita_tomada(FITA_LINHA_QUEDA, 0.0f, FITA_QUEDA_S * 0.5f);
    CHECK(t.foto == 2 && perto(t.falha, 0.5f)); // o sinal caindo
    t = regras_fita_tomada(FITA_LINHA_QUEDA, 0.0f, FITA_QUEDA_S + 0.01f);
    CHECK(t.foto == -1 && perto(t.estatica, 1.0f)); // chuvisco
    t = regras_fita_tomada(FITA_LINHA_QUEDA, 0.0f, FITA_QUEDA_S + FITA_ESTATICA_S + 0.01f);
    CHECK(t.foto == -1 && perto(t.estatica, 0.0f)); // tela preta
    CHECK(regras_fita_tomada(3, 0.0f, 0.0f).foto == -1);
    CHECK(regras_fita_tomada(-1, 0.0f, 0.0f).foto == -1);
}

// [REQ:PURA-regras_intro_escuro] a sala sai do preto aos poucos, sempre entre 0 e 1, e nunca volta a
// escurecer
static void testa_intro_escuro(void) {
    CHECK(perto(regras_intro_escuro(0.0f), 1.0f));
    CHECK(perto(regras_intro_escuro(-1.0f), 1.0f));
    CHECK(perto(regras_intro_escuro(INTRO_ABRE_S * 0.5f), 0.5f));
    CHECK(perto(regras_intro_escuro(INTRO_ABRE_S), 0.0f));
    CHECK(perto(regras_intro_escuro(INTRO_ABRE_S * 3.0f), 0.0f));
    bool desce = true;
    for (int i = 1; i <= 100; i++) // padrão FOLD: cada passo é mais claro (ou igual) que o anterior
        desce = desce && regras_intro_escuro(i * 0.03f) <= regras_intro_escuro((i - 1) * 0.03f);
    CHECK(desce);
}

// [REQ:PURA-regras_som_espacial] cai em dB com a distância, vem do lado certo e abafa atrás da parede
static void testa_som_espacial(void) {
    Vector3 eu = {0, 0, 0}; // olhando para +z (yaw 0); a direita é −x
    float a = 22.0f;
    SomEspacial colado = regras_som_espacial(eu, 0.0f, (Vector3){0, 0, 1.0f}, a, false);
    SomEspacial meio = regras_som_espacial(eu, 0.0f, (Vector3){0, 0, (SOM_PERTO_M + a) * 0.5f}, a, false);
    CHECK(perto(colado.volume, 1.0f) && perto(colado.pan, 0.0f)); // perto e na frente: cheio, no centro
    CHECK(perto(regras_som_espacial(eu, 0.0f, (Vector3){0, 0, SOM_PERTO_M}, a, false).volume, 1.0f));
    CHECK(perto(meio.volume, powf(10.0f, -SOM_QUEDA_DB * powf(0.5f, SOM_CURVA) / 20.0f))); // no meio: a curva
    CHECK(regras_som_espacial(eu, 0.0f, (Vector3){0, 0, a}, a, false).volume == 0.0f); // além do alcance
    bool desce = true;
    float antes = 2.0f;
    for (int d = 1; d < 22; d++) { // padrão FOLD: quanto mais longe, mais baixo
        float v = regras_som_espacial(eu, 0.0f, (Vector3){0, 0, (float)d}, a, false).volume;
        desce = desce && v <= antes;
        antes = v;
    }
    CHECK(desce);
    SomEspacial dir = regras_som_espacial(eu, 0.0f, (Vector3){-8.0f, 0, 0}, a, false);
    SomEspacial esq = regras_som_espacial(eu, 0.0f, (Vector3){8.0f, 0, 0}, a, false);
    CHECK(perto(dir.pan, SOM_PAN_MAX) && perto(esq.pan, -SOM_PAN_MAX)); // de lado: quase todo num ouvido
    SomEspacial virou = regras_som_espacial(eu, PI, (Vector3){-8.0f, 0, 0}, a, false);
    CHECK(perto(virou.pan, -SOM_PAN_MAX)); // virou de costas: o mesmo som troca de ouvido
    SomEspacial atras = regras_som_espacial(eu, 0.0f, (Vector3){0, 0, -8.0f}, a, false);
    SomEspacial frente = regras_som_espacial(eu, 0.0f, (Vector3){0, 0, 8.0f}, a, false);
    SomEspacial parede = regras_som_espacial(eu, 0.0f, (Vector3){0, 0, 8.0f}, a, true);
    CHECK(perto(atras.volume, frente.volume * powf(10.0f, -SOM_ATRAS_DB / 20.0f)));
    CHECK(perto(parede.volume, frente.volume * powf(10.0f, -SOM_PAREDE_DB / 20.0f)));
    CHECK(perto(regras_som_espacial(eu, 0.0f, eu, a, false).volume, 1.0f)); // em cima: cheio, sem divisão
}

// [REQ:PURA-regras_cena_pose] testa a cena do final bom: as etapas em ordem, a subida (recua do console,
// chega ao pé da escada, sobe degrau a degrau sem nunca descer, com o olho sempre abaixo do teto), a
// escotilha que emperra e abre, a órbita olhando para a base, o branco e a nave
static void testa_cena_final(void) {
    float vira = CENA_COMECA_S, anda = vira + CENA_VIRA_S, sobe = CENA_SOBE_INICIO_S,
          abre = CENA_ABRE_INICIO_S;
    float branco = abre + CENA_ABRE_S, fora = CENA_FORA_INICIO_S, preto = fora + CENA_FORA_S;
    CHECK(regras_cena_etapa(0.0f) == CENA_ANTES && regras_cena_etapa(vira) == CENA_VIRA);
    CHECK(regras_cena_etapa(anda) == CENA_ANDA && regras_cena_etapa(sobe) == CENA_SOBE);
    CHECK(regras_cena_etapa(abre) == CENA_ABRE && regras_cena_etapa(branco) == CENA_BRANCO);
    CHECK(regras_cena_etapa(fora) == CENA_FORA && regras_cena_etapa(preto) == CENA_PRETO);
    CHECK(regras_cena_etapa(FIM_BOM_TEXTO_S) == CENA_FIM);
    PoseJogador de = {{9.0f, 0.0f, 9.4f}, PI, -0.06f}, pe = {{ESCOTILHA_X, 0.0f, CENA_PE_Z}, 0.0f, 0.0f};
    PoseJogador p = regras_cena_pose(1.0f, de, pe); // antes da cena: no console
    CHECK(perto(p.pos.x, de.pos.x) && perto(p.yaw, de.yaw));
    p = regras_cena_pose(anda, de, pe); // recuou do console, já virado para o caminho
    CHECK(fabsf(Vector3Distance(p.pos, de.pos) - CENA_RECUA_M) < 0.01f && perto(p.pos.y, 0.0f));
    p = regras_cena_pose(sobe, de, pe); // no pé da escada, de frente para os degraus
    CHECK(Vector3Distance(p.pos, pe.pos) < 0.01f && fabsf(cosf(p.yaw) - 1.0f) < 0.01f);
    p = regras_cena_pose(abre, de, pe); // no alto dos degraus
    CHECK(fabsf(p.pos.y - CENA_SOBE_M) < 0.01f && p.pitch > 0.4f);
    bool so_sobe = true, abaixo_do_teto = true;
    float antes = 0.0f;
    for (float s = vira; s < fora; s += 0.01f) { // padrão FOLD: nunca desce, o olho nunca passa do teto
        PoseJogador q = regras_cena_pose(s, de, pe);
        if (s >= sobe && q.pos.y < antes - 1e-5f) so_sobe = false;
        if (q.pos.y + ALTURA_OLHOS + 0.035f >= PE_DIREITO || q.pitch >= 1.35f) abaixo_do_teto = false;
        antes = q.pos.y;
    }
    CHECK(so_sobe && abaixo_do_teto);
    // [REQ:PURA-regras_cena_escotilha] a tampa: fechada na subida, o tranco quase não abre, aberta no clarão
    CHECK(perto(regras_cena_escotilha(sobe), 0.0f) && regras_cena_escotilha(abre + 0.3f) < 0.1f);
    CHECK(perto(regras_cena_escotilha(branco), 1.0f) && perto(regras_cena_escotilha(fora), 1.0f));
    CHECK(regras_cena_degrau(anda) == -1 && regras_cena_degrau(sobe) == 0 && regras_cena_degrau(abre) == -1);
    CHECK(regras_cena_degrau(abre - 0.01f) == CENA_SOBE_DEGRAUS - 1);
    PoseJogador porta_base = {{500.0f, 0.0f, 505.0f}, PI, 0.0f};
    Vector3 meio = {500.0f, 0.0f, 501.0f};
    PoseJogador o = regras_cena_fora(0.0f, porta_base, meio); // na porta, olhando para o pátio
    CHECK(perto(o.pos.z, porta_base.pos.z) && fabsf(o.yaw - PI) < 0.05f);
    o = regras_cena_fora(CENA_SAI_S, porta_base, meio); // chegou ao pátio, ainda sem girar
    CHECK(perto(o.pos.z, meio.z) && fabsf(o.yaw - PI) < 0.05f && o.pitch < 0.15f);
    o = regras_cena_fora((CENA_SAI_S + CENA_FORA_S - CENA_OLHA_CEU_S) * 0.5f, porta_base, meio);
    CHECK(o.yaw > PI + 1.0f); // girando
    o = regras_cena_fora(CENA_FORA_S, porta_base, meio); // a volta inteira, olhando para o céu
    CHECK(fabsf(o.yaw - (PI + 2.0f * PI)) < 0.05f && o.pitch > 0.3f);
    CHECK(perto(regras_cena_branco(sobe), 0.0f) && regras_cena_branco(branco - 0.001f) <= 0.5f);
    CHECK(perto(regras_cena_branco(fora - 0.001f), 1.0f) || regras_cena_branco(fora - 0.001f) > 0.99f);
    CHECK(perto(regras_cena_branco(fora + 1.0f), 0.0f));
    CHECK(perto(regras_cena_preto(fora + 1.0f), 0.0f) && perto(regras_cena_preto(FIM_BOM_TEXTO_S), 1.0f));
    CHECK(perto(regras_cena_faixa(1.0f), 0.0f) && perto(regras_cena_faixa(sobe), 1.0f));
    CHECK(perto(regras_cena_faixa(fora + 0.1f), 0.0f)); // a fita não tem faixas
    CHECK(regras_cena_nave_altura(NAVE_SOBE_S + 4.0f) > regras_cena_nave_altura(NAVE_SOBE_S) + 30.0f);
    CHECK(perto(regras_cena_nave_brilho(0.0f), 1.0f) && perto(regras_cena_nave_brilho(CENA_FORA_S), 0.0f));
}

// A qualidade automática: a espera não conta, a média sai de uma janela inteira e só desce um nível por vez.
static void testa_graficos_auto(void) {
    MedidorQuadros m;
    regras_medidor_reinicia(&m);
    float media = -1.0f;
    bool fechou = false;
    float lento = 1.0f / 30.0f, rapido = 1.0f / 60.0f;
    for (float t = 0.0f; t < GRAFICOS_AUTO_ESPERA_S - 0.1f; t += lento) // padrão FOLD: só a espera
        fechou = fechou || regras_medidor_quadro(&m, lento, &media);
    CHECK(!fechou); // os quadros da espera não fecham janela nenhuma
    regras_medidor_reinicia(&m);
    int n = 0;
    while (!regras_medidor_quadro(&m, rapido, &media) && n < 10000) n++;
    CHECK(fabsf(media - rapido) < 1e-5f); // a média é a dos quadros depois da espera
    CHECK(regras_medidor_quadro(&m, 0.0f, &media) == false); // dt zero não conta
    CHECK(regras_graficos_nivel(2, 0, rapido) == 2);          // 60 FPS: fica
    CHECK(regras_graficos_nivel(2, 0, lento) == 1);           // 30 FPS: desce um
    CHECK(regras_graficos_nivel(0, 0, lento) == 0);           // já no mais baixo: fica
    CHECK(regras_graficos_nivel(1, 0, GRAFICOS_AUTO_LIMITE_S) == 1); // no limite exato: fica
}

int main(void) {
    SetTraceLogLevel(LOG_ERROR); // o aviso de vetor cheio é esperado aqui
    testa_movimento();
    testa_analogico();
    testa_visao();
    testa_ruido_percebido();
    testa_estados_criatura();
    testa_esqueleto();
    testa_modelos_criatura();
    testa_anim_passos();
    testa_anim_parado_e_transicoes();
    testa_anim_bueiro();
    testa_anim_descida();
    testa_piscada_cela();
    testa_no_cone();
    testa_falha_lanterna();
    testa_volumes_trilhas();
    testa_quadro_susto();
    testa_placar();
    testa_bonus_movimentos();
    testa_ranking_insere();
    testa_respiracao();
    testa_armario();
    testa_fita_tomada();
    testa_intro_escuro();
    testa_ranking_linha();
    testa_vidro();
    testa_evento_do_erro();
    testa_porta_arquivo();
    testa_chave_visivel();
    testa_porta_sala();
    testa_retorno();
    testa_cena_final();
    testa_monta_texto();
    testa_nome_edita();
    testa_falha_texto();
    testa_colecao_ruidos();
    testa_colecao_eventos();
    testa_colecao_particulas();
    testa_colecao_rachaduras();
    testa_colecao_paredes();
    testa_colecao_interativos();
    testa_ruido_materiais();
    testa_materiais();
    testa_decalques();
    testa_uv_mundo();
    testa_sanidade_queda();
    testa_sanidade_recupera();
    testa_sanidade_bonus();
    testa_sanidade_intensidade();
    testa_surto();
    testa_som_espacial();
    testa_graficos_auto();
    return resultado_final("test_regras");
}
