// main.c — game loop imperativo: entrada → atualiza → desenha; modo feira; --smoke.
// Aqui fica só a orquestração (o "como"). Quem decide (o "o quê") são as regras puras.
#include "estado.h"
#include "jogo.h"
#include "jogador.h"
#include "rodadas.h"
#include "circuito.h"
#include "compositor.h"
#include "criatura.h"
#include "susto.h"
#include "lanterna.h"
#include "nivel.h"
#include "retorno.h"
#include <math.h>
#include "posfx.h"
#include "vhs.h"
#include "audio_sintese.h"
#include "trilhas.h"
#include "tubulacao_som.h"
#include "ui.h"
#include "texturas.h"
#include "fita.h"
#include "botoes.h"
#include "console_modelo.h"
#include "caixas.h"
#include "mesa_bilhete.h"
#include "armario_modelo.h"
#include "porta_bunker.h"
#include "porta_sala.h"
#include "cameras.h"
#include "quadro.h"
#include "lampada_sala.h"
#include "corpo.h"
#include "cena_final.h"
#include "dialogo.h"
#include "ranking.h"
#include "respiracao.h"
#include "clique.h"
#include "bancada.h"
#include "efeitos.h"
#include "qualidade.h"
#include "controle.h"
#include "limites.h"
#include "graficos.h"
#include <stdio.h>
#include <string.h>

static Estado estado;                      // o estado inteiro do jogo (estático: nada de malloc por quadro)
static const char *arquivo_captura = NULL; // --captura <arquivo.png>: salva um quadro e segue
static float captura_em = 0.8f;            // --captura-em <segundos>
static Fase fase_inicial = FASE_MENU;      // --fase <NOME> (debug): começa direto numa fase
static Fase fase_captura = FASE_TOTAL;     // --captura-fase <NOME>: a captura espera essa fase
static bool mudo = false;                  // --mudo: sem som
static int vhs_inicial = -1;               // --vhs <N>: abre com esse preset de VHS (0 = desligado)
static float vitrine_vhs_s = 0.0f;         // --vitrine-vhs [s]: troca de preset sozinho a cada s segundos
static float sanidade_inicial = -1.0f;     // --sanidade <0..100>: começa com essa sanidade (capturas)
static const char *pasta_galeria = NULL;   // --galeria-vhs <pasta>: uma captura por preset, depois sai

// ================================================================== entrada
// [REQ:RF2] controle por teclado e mouse: lido uma vez por quadro (WASD, mouse, Shift, E, 1/2/3, setas,
// Enter, Esc); o controle de Xbox entra por cima, em controle.c
static void le_entrada(Entrada *in) {
    memset(in, 0, sizeof(*in));
    in->mover.x = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
    in->mover.y = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
    in->mouse = GetMouseDelta();
    in->correr = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    in->interagir = IsKeyPressed(KEY_E);
    in->voltar = IsKeyPressed(KEY_ESCAPE);
    in->pausa = in->voltar;
    in->confirmar = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    in->cima = IsKeyPressed(KEY_UP);
    in->baixo = IsKeyPressed(KEY_DOWN);
    in->esquerda = IsKeyPressed(KEY_LEFT);
    in->direita = IsKeyPressed(KEY_RIGHT);
    in->tecla1 = IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1);
    in->tecla2 = IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2);
    in->tecla3 = IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3);
    in->lanterna = IsKeyPressed(KEY_F);
    in->ajuda = IsKeyPressed(KEY_H);
    in->respirar = IsKeyPressed(KEY_SPACE);
    in->comandos = IsKeyPressed(KEY_B);
#if TECLAS_DEBUG
    in->f1 = IsKeyPressed(KEY_F1);
    in->f2 = IsKeyPressed(KEY_F2);
    in->f3 = IsKeyPressed(KEY_F3);
    in->f4 = IsKeyPressed(KEY_F4);
    in->f5 = IsKeyPressed(KEY_F5);
    in->f7 = IsKeyPressed(KEY_F7);
    in->f9 = IsKeyPressed(KEY_F9);
    in->f12 = IsKeyPressed(KEY_F12);
#endif
    in->alguma = GetKeyPressed() != 0 || in->mover.x != 0 || in->mover.y != 0 || in->mouse.x != 0 ||
                 in->mouse.y != 0 || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    // Letras digitadas (o campo do nome): a raylib guarda numa fila; lemos até ela esvaziar.
    // GetCharPressed já entrega o Unicode com acento ("ã", "ç"), que IsKeyPressed não sabe dar.
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed())
        if (in->n_letras < MAX_LETRAS_QUADRO) in->letras[in->n_letras++] = c;
    in->apagar = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);
    in->alguma = in->alguma || in->n_letras > 0;
    in->ponteiro_livre = !IsCursorHidden(); // andando, o cursor fica preso e o clique não vale nas telas
    in->ponteiro = GetMousePosition();
    in->ponteiro_moveu = in->ponteiro_livre && (in->mouse.x != 0.0f || in->mouse.y != 0.0f);
    in->clique = in->ponteiro_livre && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    clique_aperta_teclas(in); // clicar numa tecla da barra do rodapé vale como apertá-la
    controle_le(in); // [REQ:RF2] o controle soma por cima (depois do teclado: usa in->alguma)
    dialogo_usa_controle(in->controle);
}

// ================================================================== piloto automático (--smoke)
// Joga a partida inteira duas vezes (final ruim, depois final bom) usando a mesma interface do jogador:
// teclas no terminal, no painel e no compositor. Nas saídas ele "anda" por teletransporte até o painel.
// A cada troca de fase confere se a sequência bate com regras_roteiro_partida (o mesmo do test_fluxo).
typedef struct {
    int partida; // 0 = final ruim, 1 = final bom
    Fase fase_vista;
    float tempo_na_fase;
    float espera;
    EventoFase roteiro[16];
    int roteiro_n, roteiro_i;
    float tempo_fase_anterior;
    float andando_t; // teste de colisão: anda de verdade até o vidro na primeira saída
    bool colisao_conferida;
    bool pego_testado;       // 1ª partida, S2: espera a criatura ouvir, perseguir e pegar
    unsigned estados_vistos; // bits dos EstadoCriatura que apareceram nesse teste
    int armario_etapa;       // 2ª partida, S1: 0 escondido à toa, 1 monta a perseguição, 2 espera, 3 ok
    float armario_t;         // tempo_fase em que a perseguição foi montada
    float placar_t;          // quanto tempo o placar final ficou na tela (precisa aparecer de verdade)
    bool porta_tentada;      // S2: já tentou a porta do Arquivo sem a chave
    bool porta_conferida;    // S2: a porta segurou sem a chave e abriu com ela
    bool sala_tentada;       // saídas: já apertou E na porta da sala, que começou fechada
    bool sala_conferida;     // saídas: a porta da sala segurou fechada e abriu com E
    int codigo_saida;        // −1 = ainda jogando; 0 = ok; 1 = falhou
} Piloto;

static Piloto piloto = {.codigo_saida = -1};

static void piloto_falha(const char *motivo) {
    printf("SMOKE FALHOU na fase %s (partida %d): %s\n", regras_nome_fase(estado.fase), piloto.partida + 1,
           motivo);
    piloto.codigo_saida = 1;
}

static void piloto_comeca_partida(void) {
    piloto.roteiro_n = regras_roteiro_partida(piloto.partida == 1, piloto.roteiro, 16);
    piloto.roteiro_i = 0;
}

// O nome só existe durante a partida: no menu o buffer inteiro está zerado; na R1, com o padrão (o piloto
// não digita nada nas perguntas da intro). Não imprime o nome.
static void piloto_confere_nome(Fase para) {
    if (para == FASE_MENU) {
        for (size_t i = 0; i < sizeof(estado.ident.nome); i++) // padrão FOLD: algum byte sobrou?
            if (estado.ident.nome[i] != '\0') {
                piloto_falha("o nome não foi apagado ao voltar ao menu");
                return;
            }
        printf("SMOKE  nome ok: buffer zerado no menu\n");
    } else if (para == FASE_R1) {
        if (strcmp(estado.ident.nome, dialogo_texto(TXT_NOME_PADRAO)) != 0)
            piloto_falha("a partida começou sem o nome padrão");
        else
            printf("SMOKE  nome ok: perguntas puladas, nome padrão em uso\n");
    }
}

// Confere a troca de fase contra o roteiro. Recomeços (vidro rompido, pego) mantêm a fase e são aceitos.
// Saída → rodada: a volta à sala tem de ter fechado a porta (sólida de novo) e continuar com o jogador onde
// ele estava, perto da porta (sem o teleporte para o início de antes).
static void piloto_confere_volta(const Estado *e, Fase de, Fase para) {
    if (!regras_fase_eh_saida(de) || !regras_fase_eh_rodada(para)) return;
    Vector3 p = e->nivel.porta_sala;
    bool parede = col_paredes_colide(&e->paredes, (Vector3){p.x, 0.0f, p.z}, 0.3f, 1.8f);
    bool no_inicio = Vector3Distance(e->jog.pos, e->nivel.inicio) < 1.0f;
    if (!retorno_ativo(e) || e->porta.aberta || !parede || no_inicio)
        piloto_falha("a volta à sala não fechou a porta ou teleportou o jogador");
    else
        printf("SMOKE  volta ok: a cena fechou a porta e a %s começou com o jogador ali, sem corte\n",
               regras_nome_fase(para));
}

static void piloto_confere_troca(Fase de, Fase para) {
    if (piloto.roteiro_i >= piloto.roteiro_n) {
        piloto_falha("fase além do roteiro");
        return;
    }
    Fase esperada = regras_proxima_fase(de, piloto.roteiro[piloto.roteiro_i]);
    if (para != esperada) {
        piloto_falha("troca de fase fora do roteiro");
        return;
    }
    piloto.roteiro_i++;
    printf("SMOKE  partida %d: %s -> %s\n", piloto.partida + 1, regras_nome_fase(de), regras_nome_fase(para));
    piloto_confere_nome(para);
    if (para != FASE_MENU) return;
    piloto.partida++;
    if (piloto.partida >= 2) {
        printf("SMOKE OK: a partida foi jogada até os dois finais.\n");
        piloto.codigo_saida = 0;
    } else {
        piloto_comeca_partida();
    }
}

// Anda 1,5 s para o norte a partir do início: o vidro (z ≈ 7) tem que segurar o jogador.
static bool piloto_confere_colisao(Estado *e, Entrada *in, float dt) {
    if (piloto.colisao_conferida) return false;
    if (piloto.andando_t == 0.0f) jogador_teleporta(e, e->nivel.inicio, PI);
    piloto.andando_t += dt;
    if (piloto.andando_t < 1.5f) {
        in->mover.y = 1.0f;
        return true;
    }
    piloto.colisao_conferida = true;
    if (e->jog.pos.z < e->nivel.vidro_z + 0.2f + JOGADOR_RAIO - 0.05f)
        piloto_falha("o jogador atravessou o vidro");
    else
        printf("SMOKE  colisão ok: andou até z=%.2f e parou antes do vidro (z=%.2f)\n", e->jog.pos.z,
               e->nivel.vidro_z);
    return true;
}

// 1ª partida, S2: fica no corredor de baixo, a 4 células do duto, e corre sem sair do lugar (barulho de 10 m)
// quando a criatura surge. Ela precisa ouvir, investigar, ver, perseguir e pegar; a saída recomeça.
static bool piloto_espera_ser_pego(Estado *e, Entrada *in) {
    if (piloto.partida != 0 || e->fase != FASE_S2 || piloto.pego_testado) return false;
    if (e->cri.ativo) piloto.estados_vistos |= 1u << e->cri.estado;
    if (e->pegos_na_fase > 0) {
        piloto.pego_testado = true;
        bool investigou = piloto.estados_vistos & (1u << CRIATURA_INVESTIGA);
        bool perseguiu = piloto.estados_vistos & (1u << CRIATURA_PERSEGUE);
        if (!investigou || !perseguiu)
            piloto_falha("a criatura pegou sem passar por INVESTIGA e PERSEGUE");
        else
            printf("SMOKE  criatura ok: ouviu (INVESTIGA), viu (PERSEGUE) e pegou; a saída recomeça\n");
        return false;
    }
    if (susto_ativo(e)) return true;
    if (piloto.tempo_na_fase > 60.0f) {
        piloto_falha("a criatura não pegou o jogador parado no corredor");
        return true;
    }
    // A leste do duto, fora da 1ª rota de patrulha (que vai para oeste): ela só o acha se ouvir.
    // Olhando para o duto (oeste) e "correndo" de lado contra a parede norte: não sai do lugar, mas faz
    // barulho.
    if (e->tempo_fase < 0.2f) jogador_teleporta(e, nivel_centro_celula(18, 11), -PI * 0.5f);
    // Corre já enquanto ela surge: assim o barulho chega antes de ela escolher a rota da patrulha (que tem
    // sorteio) e se afastar; esperar o fim do surgimento fazia o teste depender de poucos quadros.
    bool surgindo = e->cri.ativo && e->cri.surgindo > 0.5f;
    in->correr = surgindo;
    in->mover.x = surgindo ? 1.0f : 0.0f;
    return true;
}

// O armário do corredor leste (célula 21,10), perto do ponto de onde a perseguição parte.
static int piloto_armario_leste(const Estado *e) {
    int melhor = 0;
    Vector3 alvo = nivel_centro_celula(21, 10);
    for (int i = 1; i < e->nivel.n_armarios; i++) // padrão FOLD: o armário mais perto da célula
        if (Vector3Distance(e->nivel.armarios[i], alvo) < Vector3Distance(e->nivel.armarios[melhor], alvo))
            melhor = i;
    return melhor;
}

// Ele tinha visto o jogador e o perdeu de vista longe dali (~18 m, perto do duto): mesmo assim, como vinha
// atrás quando o jogador se escondeu, ele tem que atravessar o corredor até a porta do armário.
static void piloto_monta_perseguicao(Estado *e, Vector3 porta) {
    Criatura *c = &e->cri;
    c->pos = nivel_centro_celula(12, 11);
    c->estado = CRIATURA_PROCURA;
    c->ultima_vista = porta;
    c->caminho_n = 0;
    c->tempo_estado = 0.0f;
    c->tempo_replanejar = 99.0f;
    piloto.armario_t = e->tempo_fase;
}

// Escondido depois da perseguição: ele precisa vir andando, parar na porta e passar pela respiração (que o
// piloto faz a cada quadro em piloto_entrada); depois sai.
static void piloto_confere_respiracao(Estado *e, Entrada *in) {
    if (e->resp.erros > 0) { // o piloto só aperta com a linha na faixa: um erro é bug do jogo
        piloto_falha("a respiração contou um erro que o piloto não cometeu");
    } else if (e->resp.perseguido) {
        if (e->tempo_fase - piloto.armario_t > 30.0f) piloto_falha("perseguindo, ele não veio até o armário");
    } else if (e->resp.acertos < RESP_ACERTOS) {
        piloto_falha("ele chegou ao armário mas a respiração não começou");
    } else {
        in->interagir = true;
        piloto.armario_etapa = 3;
        printf("SMOKE  armário ok: perseguindo, ele veio até a porta; respiração sem erro\n");
    }
}

// 2ª partida, S1: (1) escondido desde o começo, ele sai do duto e patrulha sem nunca vir até a porta;
// (2) escondido logo depois de uma perseguição, ele vem até a porta e começa a respiração.
static bool piloto_testa_armario(Estado *e, Entrada *in) {
    if (piloto.partida != 1 || e->fase != FASE_S1 || piloto.armario_etapa >= 3) return false;
    int a = piloto_armario_leste(e);
    Vector3 dentro = e->nivel.armarios[a], fora = e->nivel.armario_saida[a];
    bool escondido = e->jog.modo == MODO_ARMARIO;
    if (!escondido && piloto.armario_etapa != 1) { // entra (de novo, se foi pego)
        jogador_teleporta(e, fora, atan2f(dentro.x - fora.x, dentro.z - fora.z));
        in->interagir = true;
        return true;
    }
    if (piloto.armario_etapa == 0) {
        if (respiracao_ativa(e) || e->resp.perseguido) {
            piloto_falha("sem perseguição, ele veio até o armário");
        } else if (e->tempo_fase > CRIATURA_SURGE_S + 6.0f) { // já saiu do duto e patrulha há uns segundos
            in->interagir = true;
            piloto.armario_etapa = 1;
            printf("SMOKE  armário ok: escondido sem perseguição, ele patrulhou e não veio até a porta\n");
        }
        return true;
    }
    if (piloto.armario_etapa == 1) {
        if (escondido) return true; // ainda saindo
        jogador_teleporta(e, fora, atan2f(dentro.x - fora.x, dentro.z - fora.z));
        piloto_monta_perseguicao(e, fora);
        in->interagir = true;
        piloto.armario_etapa = 2;
        return true;
    }
    piloto_confere_respiracao(e, in);
    return true;
}

// Na S2 ele lê o diário antes do painel (o terminal passa a mostrar a anotação recuperada).
static bool piloto_le_diario(Estado *e, Entrada *in) {
    if (e->fase != FASE_S2) return false;
    if (e->jog.modo == MODO_DIARIO) {
        in->interagir = true; // fecha a folha
        return true;
    }
    if (e->diario_lido || e->jog.modo != MODO_ANDANDO) return false;
    Vector3 d = e->nivel.diario;
    jogador_teleporta(e, (Vector3){d.x + 1.2f, 0.0f, d.z}, -PI * 0.5f);
    in->interagir = true;
    return true;
}

// Na S2 a porta do Arquivo está trancada: tenta abrir sem a chave (tem de continuar trancada e sólida), pega
// a chave no chaveiro ao lado do quadro e abre a porta.
static bool piloto_chave(Estado *e, Entrada *in) {
    if (e->fase != FASE_S2 || e->jog.modo != MODO_ANDANDO) return false;
    Vector3 p = e->nivel.porta_arquivo;
    bool parede = col_paredes_colide(&e->paredes, (Vector3){p.x, 0.0f, p.z}, 0.3f, 1.8f);
    if (e->chave.porta_aberta) {
        if (piloto.porta_conferida) return false;
        piloto.porta_conferida = true;
        if (!e->chave.pega || parede)
            piloto_falha("a porta do Arquivo abriu sem a chave ou continuou sólida");
        else
            printf("SMOKE  porta ok: trancada sem a chave; com a chave do chaveiro, abriu\n");
        return false;
    }
    if (piloto.porta_tentada && !parede) piloto_falha("a porta do Arquivo trancada não segura o jogador");
    Vector3 diante_da_porta = {p.x + 1.6f, 0.0f, p.z};
    if (!e->chave.pega && piloto.porta_tentada) // pega a chave: de frente para o chaveiro
        jogador_teleporta(e, (Vector3){CHAVEIRO_X, 0.0f, QUADRO_PAREDE_Z - 1.1f}, 0.0f);
    else
        jogador_teleporta(e, diante_da_porta, -PI * 0.5f); // de frente para a porta (oeste)
    piloto.porta_tentada = true;
    in->interagir = true;
    return true;
}

// Toda saída começa com a porta da sala fechada: ela tem de segurar o jogador; com E, abre e deixa passar.
static bool piloto_porta_sala(Estado *e, Entrada *in) {
    if (piloto.sala_conferida || e->jog.modo != MODO_ANDANDO) return false;
    Vector3 p = e->nivel.porta_sala;
    bool parede = col_paredes_colide(&e->paredes, (Vector3){p.x, 0.0f, p.z}, 0.3f, 1.8f);
    if (!piloto.sala_tentada) {
        if (e->porta.aberta || !parede) piloto_falha("a saída começou com a porta da sala aberta");
        jogador_teleporta(e, (Vector3){p.x - 1.3f, 0.0f, p.z}, PI * 0.5f); // de frente para a porta (leste)
        in->interagir = true;
        piloto.sala_tentada = true;
        return true;
    }
    if (porta_sala_abertura(e) < 1.0f) return true; // a folha ainda está abrindo
    piloto.sala_conferida = true;
    if (parede)
        piloto_falha("a porta da sala abriu mas continuou segurando o jogador");
    else
        printf("SMOKE  porta da sala ok: começou fechada e sólida; com E, abriu\n");
    return false;
}

static void piloto_saida(Estado *e, Entrada *in) {
    bool painel1 = e->fase == FASE_S1;
    if (piloto_porta_sala(e, in) || piloto_testa_armario(e, in) || piloto_chave(e, in) ||
        piloto_le_diario(e, in))
        return;
    if (e->painel.resolvido) { // entra na sala pela porta; dali, a volta à sala (retorno.c) assume
        Vector3 p = e->nivel.porta_sala;
        if (!retorno_ativo(e)) jogador_teleporta(e, (Vector3){p.x - 1.15f, 0.0f, p.z}, -PI * 0.5f);
        return;
    }
    if (e->jog.modo == MODO_PAINEL) {
        circuito_piloto(e, in);
        return;
    }
    if (e->jog.modo != MODO_ANDANDO) return; // escondido ou lendo: espera o próximo passo
    Vector3 p = painel1 ? e->nivel.painel1 : e->nivel.painel2;
    Vector3 em_pe = painel1 ? (Vector3){p.x, 0.0f, p.z + 1.2f} : (Vector3){p.x + 1.3f, 0.0f, p.z};
    jogador_teleporta(e, em_pe, painel1 ? PI : -PI * 0.5f);
    in->interagir = true;
}

// Para o smoke passar também pelos caminhos de erro: na 1ª partida o vidro rompe uma vez na R3
// (3 erros, jumpscare e recomeço); na 2ª, a R2 tem um erro.
static int piloto_erros_desejados(const Estado *e) {
    if (piloto.partida == 0 && e->fase == FASE_R3) return VIDAS_VIDRO;
    if (piloto.partida == 1 && e->fase == FASE_R2) return 1;
    return 0;
}

static void piloto_age(Estado *e, Entrada *in) {
    switch (e->fase) {
    case FASE_MENU:
        e->menu.cursor = 0;
        in->confirmar = true;
        break;
    case FASE_INTRO:
        in->confirmar = true;
        break;
    case FASE_R1:
    case FASE_R2:
    case FASE_R3:
        if (retorno_ativo(e)) break; // a volta à sala ainda está com o jogador
        if (e->jog.modo == MODO_TERMINAL) {
            rodadas_piloto(e, in, piloto_erros_desejados(e));
        } else if (e->jog.modo == MODO_ANDANDO) {
            jogador_poe_no_console(e); // na hora, para o E já mirar no console neste quadro
            in->interagir = true;
        }
        break;
    case FASE_S1:
    case FASE_S2:
        piloto_saida(e, in);
        break;
    case FASE_RESPOSTA_FINAL:
        compositor_piloto(e, in, piloto.partida == 1);
        break;
    case FASE_FIM_RUIM:
    case FASE_FIM_BOM:
        // lê o texto do final por meio segundo e segue ao placar; no placar, dá uma estrela à 1ª pergunta,
        // envia e vê o ranking; no ranking, meio segundo e volta ao menu
        if (e->fim.tela_final && e->fim.tela == 0 && e->fim.notas[0] == 0) {
            in->direita = true;
            break;
        }
        in->confirmar = (e->fim.tela_final && e->fim.tempo_tela > 0.5f) ||
                        (compositor_fim_lendo(e) && e->fim.leitura > 0.5f);
        break;
    default:
        break;
    }
}

static void piloto_entrada(Estado *e, Entrada *in, float dt) {
    memset(in, 0, sizeof(*in));
    bool era_fim = piloto.fase_vista == FASE_FIM_BOM || piloto.fase_vista == FASE_FIM_RUIM;
    if (era_fim && e->fase == FASE_MENU && piloto.placar_t < FIM_PLACAR_FOLGA_S) {
        piloto_falha("o placar final não ficou na tela");
        return;
    }
    bool no_fim = e->fase == FASE_FIM_BOM || e->fase == FASE_FIM_RUIM;
    if (no_fim && e->fim.tela_final) piloto.placar_t = e->fim.tempo_tela; // só o placar desta partida
    if (e->fase != piloto.fase_vista) {
        piloto.placar_t = 0.0f;
        piloto_confere_troca(piloto.fase_vista, e->fase);
        piloto_confere_volta(e, piloto.fase_vista, e->fase);
        piloto.fase_vista = e->fase;
        piloto.tempo_na_fase = 0.0f;
        piloto.porta_tentada = piloto.porta_conferida = false;
        piloto.sala_tentada = piloto.sala_conferida = false;
        piloto.tempo_fase_anterior = 0.0f;
    }
    if (e->tempo_fase + 0.001f < piloto.tempo_fase_anterior)
        printf("SMOKE  partida %d: %s recomeçou (%d erro(s) na fase)\n", piloto.partida + 1,
               regras_nome_fase(e->fase), e->erros_na_fase);
    piloto.tempo_fase_anterior = e->tempo_fase;
    if (retorno_ativo(e) && col_paredes_colide(&e->paredes, e->jog.pos, JOGADOR_RAIO, 1.8f))
        piloto_falha("a volta à sala atravessou uma parede ou um móvel");
    if (e->fase == FASE_S1 && piloto_confere_colisao(e, in, dt)) return;
    if (piloto_espera_ser_pego(e, in)) return; // a cada quadro: precisa segurar a corrida
    piloto.tempo_na_fase += dt;
    if (piloto.tempo_na_fase > SMOKE_LIMITE_FASE_S) {
        piloto_falha("tempo esgotado (travou?)");
        return;
    }
    if (e->jog.modo == MODO_ARMARIO && respiracao_ativa(e)) { // a cada quadro: a linha não espera
        respiracao_piloto(e, in);
        return;
    }
    piloto.espera -= dt;
    if (piloto.espera > 0.0f) return;
    piloto.espera = 0.15f;
    piloto_age(e, in);
}

// ================================================================== atualiza e desenha
static void atualiza(Estado *e, float dt) {
    e->tempo_total += dt;
    graficos_atualiza(e, dt); // a qualidade automática: antes do posfx, que recria os alvos se o nível mudou
    posfx_atualiza(e, dt);
    vhs_atualiza(e, dt);
    jogo_atualiza(e, dt);
    audio_atualiza(e, dt);
    trilhas_atualiza(e, dt);
    tubulacao_som_atualiza(e, dt);
}

// [REQ:RNF3] desenhar recebe const Estado *: não muda nada; o loop é entrada → atualiza → desenha
static void desenha(const Estado *e) {
    clique_limpa();   // as telas registram de novo, ao se desenhar, onde estão as opções clicáveis
    susto_prepara(e); // o rosto do susto, na textura dele
    posfx_inicia_cena(e);
    jogo_desenha_cena(e);
    posfx_termina_cena(e);

    BeginDrawing();
    ClearBackground(BLACK);
    posfx_desenha(e);
    jogo_desenha_interface(e);
    vhs_desenha(e);
    EndDrawing();
}

// Lê o quadro que acabou de ser desenhado e salva em PNG.
static void salva_captura(const char *caminho) {
    Image quadro = LoadImageFromScreen();
    // Tela com escala (Wayland, HiDPI): a imagem vem maior que a janela e o jogo fica no canto de baixo à
    // esquerda; recorta só ele.
    int w = GetScreenWidth(), h = GetScreenHeight();
    if (quadro.width > w && quadro.height > h)
        ImageCrop(&quadro, (Rectangle){0, (float)(quadro.height - h), (float)w, (float)h});
    if (ExportImage(quadro, caminho)) TraceLog(LOG_INFO, "PRECURSOR: captura salva em %s", caminho);
    UnloadImage(quadro);
}

// F12: docs/img/captura_001.png, captura_002.png...
static void captura_numerada(void) {
    char caminho[128];
    for (int i = 1; i < 1000; i++) {
        snprintf(caminho, sizeof(caminho), "docs/img/captura_%03d.png", i);
        if (!FileExists(caminho)) break;
    }
    salva_captura(caminho);
}

// ================================================================== início e fim
static void le_argumentos(Estado *e, int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (bancada_le_argumento(argc, argv, &i)) continue; // --olhar, --lanterna, --energia, --medir
        if (qualidade_le_argumento(argc, argv, &i)) continue; // --qualidade, --sem
        if (strcmp(argv[i], "--smoke") == 0) e->modo_smoke = true;
        if (strcmp(argv[i], "--feira") == 0) e->modo_feira = true;
        if (strcmp(argv[i], "--mudo") == 0) mudo = true;
        if (strcmp(argv[i], "--fps") == 0) e->mostra_fps = true; // abre com o contador do F4 ligado
        if (strcmp(argv[i], "--vhs") == 0 && i + 1 < argc) sscanf(argv[++i], "%d", &vhs_inicial);
        if (strcmp(argv[i], "--sanidade") == 0 && i + 1 < argc) sscanf(argv[++i], "%f", &sanidade_inicial);
        if (strcmp(argv[i], "--galeria-vhs") == 0 && i + 1 < argc) pasta_galeria = argv[++i];
        if (strcmp(argv[i], "--vitrine-qualidade") == 0) { // troca de qualidade sozinha (teste)
            float s = 2.0f;
            if (i + 1 < argc && argv[i + 1][0] != '-') sscanf(argv[++i], "%f", &s);
            graficos_vitrine(s);
        }
        if (strcmp(argv[i], "--vitrine-vhs") == 0) {
            vitrine_vhs_s = 4.0f;
            if (i + 1 < argc && argv[i + 1][0] != '-') sscanf(argv[++i], "%f", &vitrine_vhs_s);
        }
        if (strcmp(argv[i], "--captura") == 0 && i + 1 < argc) arquivo_captura = argv[++i];
        if (strcmp(argv[i], "--captura-em") == 0 && i + 1 < argc) sscanf(argv[++i], "%f", &captura_em);
        bool fase = strcmp(argv[i], "--fase") == 0, captura = strcmp(argv[i], "--captura-fase") == 0;
        if ((fase || captura) && i + 1 < argc) {
            const char *nome = argv[++i];
            for (int f = 0; f < FASE_TOTAL; f++) {
                if (strcmp(nome, regras_nome_fase((Fase)f)) != 0) continue;
                if (fase)
                    fase_inicial = (Fase)f;
                else
                    fase_captura = (Fase)f;
            }
        }
    }
}

static void abre_janela(void) {
    char titulo[128];
    snprintf(titulo, sizeof(titulo), "%s%s", TITULO_JOGO, TITULO_PROVISORIO ? " [NOME PROVISÓRIO]" : "");
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LARGURA_JANELA, ALTURA_JANELA, titulo);
    SetWindowMinSize(640, 360);
    SetExitKey(KEY_NULL); // Esc é do jogo (sair do terminal, pausar), não fecha a janela
    controle_inicia();
}

// --galeria-vhs: desenha o mesmo quadro (tempo parado) com cada preset e salva pasta/vhs_<N>.png; o nome do
// preset aparece no canto de cada imagem. Depois fecha o jogo.
static void salva_galeria_vhs(Estado *e) {
    MakeDirectory(pasta_galeria);
    for (int i = 0; i < vhs_total(); i++) { // padrão MAP: preset → captura
        vhs_escolhe(e, i);
        desenha(e);
        char caminho[512];
        snprintf(caminho, sizeof(caminho), "%s/vhs_%d.png", pasta_galeria, i);
        salva_captura(caminho);
    }
    printf("Galeria do VHS: %d capturas em %s\n", vhs_total(), pasta_galeria);
    e->sair = true;
}

// --vitrine-vhs: passa para o próximo preset a cada vitrine_vhs_s segundos (para comparar sem jogar).
static void avanca_vitrine_vhs(Estado *e, float dt) {
    static float t = 0.0f;
    if (vitrine_vhs_s <= 0.0f) return;
    t += dt;
    if (t < vitrine_vhs_s) return;
    t = 0.0f;
    vhs_escolhe(e, e->vhs_preset + 1);
}

static void quadro(Estado *e) {
    // [REQ:RF1] [REQ:RNF4] dt de GetFrameTime() limitado a DT_MAXIMO; no smoke, passo fixo (velocidade
    // acelerada)
    float dt = e->modo_smoke ? DT_MAXIMO : GetFrameTime();
    if (dt > DT_MAXIMO) dt = DT_MAXIMO;
    if (e->modo_smoke)
        piloto_entrada(e, &e->in, dt);
    else
        le_entrada(&e->in);
    atualiza(e, dt);
    desenha(e);
    bool na_hora = fase_captura == FASE_TOTAL ? e->tempo_total > captura_em
                                              : (e->fase == fase_captura && e->tempo_fase > captura_em);
    avanca_vitrine_vhs(e, dt);
    if (pasta_galeria != NULL && na_hora) {
        salva_galeria_vhs(e);
        pasta_galeria = NULL;
    }
    if (arquivo_captura != NULL && na_hora) {
        salva_captura(arquivo_captura);
        arquivo_captura = NULL;
    }
    if (e->pedir_captura) {
        captura_numerada();
        e->pedir_captura = false;
    }
}

// Carrega tudo o que depende da janela: render target e shaders, fonte, sons e o modelo opcional.
static void carrega_recursos(void) {
    posfx_inicia(&estado.rec);
    efeitos_carrega(&estado.rec); // depois do shader de luz e dos alvos
    ui_carrega_fonte(&estado.rec);
    texturas_carrega(&estado.rec); // depois da fonte: as placas de estêncil usam a fonte
    fita_carrega(&estado.rec);
    botoes_carrega(&estado.rec);
    audio_inicia(&estado.rec);
    trilhas_carrega(&estado.rec);
    tubulacao_som_carrega(&estado.rec);
    criatura_carrega_modelo(&estado.rec);
    lanterna_carrega_modelo(&estado.rec);
    console_modelo_carrega(&estado.rec); // depois da luz (posfx_inicia): usa o shader dela
    caixas_carrega(&estado.rec);
    mesa_bilhete_carrega(&estado.rec);
    armario_modelo_carrega(&estado.rec);
    porta_bunker_carrega(&estado.rec);
    cameras_carrega(&estado.rec);
    quadro_carrega(&estado.rec);
    lampada_sala_carrega(&estado.rec);
    corpo_carrega(&estado.rec);
    cena_final_carrega(&estado.rec);
    if (mudo || estado.modo_smoke) SetMasterVolume(0.0f); // o smoke roda calado
}

static void descarrega_recursos(void) {
    limites_esquece(); // as caixas guardadas valem só para os modelos que vão ser descarregados
    lampada_sala_descarrega(&estado.rec);
    corpo_descarrega(&estado.rec);
    cena_final_descarrega(&estado.rec);
    quadro_descarrega(&estado.rec);
    cameras_descarrega(&estado.rec);
    porta_bunker_descarrega(&estado.rec);
    armario_modelo_descarrega(&estado.rec);
    mesa_bilhete_descarrega(&estado.rec);
    caixas_descarrega(&estado.rec);
    console_modelo_descarrega(&estado.rec);
    lanterna_descarrega_modelo(&estado.rec);
    criatura_descarrega_modelo(&estado.rec);
    tubulacao_som_descarrega(&estado.rec);
    trilhas_descarrega(&estado.rec);
    audio_finaliza(&estado.rec);
    botoes_descarrega(&estado.rec);
    fita_descarrega(&estado.rec);
    texturas_descarrega(&estado.rec);
    ui_descarrega_fonte(&estado.rec);
    efeitos_descarrega();
    posfx_finaliza(&estado.rec);
    CloseWindow();
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "--exporta-sons") == 0) { // não abre janela: só grava os .wav
        audio_exporta(argv[2]);
        return 0;
    }
    le_argumentos(&estado, argc, argv);
    if (!estado.modo_smoke) ranking_carrega(&estado.ranking); // o smoke não lê nem grava o ranking
    abre_janela();
    if (!IsWindowReady()) { // sem monitor (tela dormindo, sessão remota): sai com uma mensagem, sem travar
        printf("Não foi possível abrir a janela do jogo (nenhum monitor disponível).\n");
        return 1;
    }
    // [REQ:RF1] janela e game loop a 60 FPS: entrada → atualiza → desenha
    SetTargetFPS(estado.modo_smoke ? 0 : FPS_ALVO);
    estado.vhs_preset = VHS_PRESET_PADRAO;
    if (vhs_inicial >= 0) vhs_escolhe(&estado, vhs_inicial); // mostra o nome do preset ao abrir
    carrega_recursos();
    if (estado.modo_smoke) {
        SetRandomSeed(1985); // o smoke é determinístico: mesmo resultado em toda execução
        piloto_comeca_partida();
    }
    jogo_inicia(&estado);
    if (!estado.modo_smoke) jogo_vai_para_fase(&estado, fase_inicial);
    bancada_aplica(&estado);
    if (sanidade_inicial >= 0.0f) { // já com o grão no ponto (sem a subida suave), para a captura sair certa
        estado.sanidade = fminf(sanidade_inicial, SANIDADE_MAX);
        estado.sanidade_grao = regras_sanidade_intensidade(estado.sanidade);
        estado.sanidade_barra = estado.sanidade_eco = estado.sanidade;
    }
    while (!WindowShouldClose() && !estado.sair) {
        quadro(&estado);
        if (estado.modo_smoke && piloto.codigo_saida >= 0) break;
        if (bancada_quadro(GetFrameTime())) break; // --medir terminou
    }
    memset(estado.ident.nome, 0, sizeof(estado.ident.nome)); // o jogo encerrou: o nome some junto
    descarrega_recursos();
    if (!estado.modo_smoke || piloto.codigo_saida == 0) return 0;
    if (piloto.codigo_saida < 0)
        printf("SMOKE FALHOU: a janela fechou antes do fim (fase %s)\n", regras_nome_fase(estado.fase));
    return 1;
}
