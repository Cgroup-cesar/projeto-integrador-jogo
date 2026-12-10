// dialogo.c — todos os textos do jogo. Para mudar uma fala, mude só aqui.
// Duração das legendas em segundos (o jogador pode ler com calma; o rádio não tem pressa).
#include "dialogo.h"

// ================================================================== falas (legendas)
// Marcadores: {NOME}, {PROF}, {prof} e {masculino|feminino} (veja dialogo_personaliza).
// O General Varela verdadeiro chama sempre pelo título e pelo nome: "{PROF} {NOME}" (Professora Inês).
// Quando o rádio chama SÓ pelo nome ("{NOME}", sem o título), é o Precursor imitando a voz dele: é a pista do
// plot twist (o bilhete do Arquivo avisa). Não use {NOME} sozinho nas falas do Varela verdadeiro.
#define V FALANTE_VARELA
#define F FALANTE_VARELA_FALSO // o Precursor imitando o Varela
#define J FALANTE_JOGADOR
#define P FALANTE_VARELA_PRESENTE // o Varela em pessoa (lá em cima da escotilha, no final bom)

static const Legenda INTRO_INTERFONE[] = {
    // a carta de boas-vindas, pelo rádio
    {"Olá, {PROF} {NOME}. General Varela. Bem-vind{o|a} ao Programa Precursor.", 5.0f, V},
    {"Seu trabalho: entender o que ele diz. E nada de política, religião... muito menos futebol.", 5.5f, V},
    {"Ele aprende rápido. Rápido demais. Vai tentar te enganar.", 4.0f, V},
    {"Uma regra só: nunca deixe as luzes se apagarem.", 3.5f, V},
    // as duas mortes da intro ("dois homens morreram") ganham nome: o corpo do americano está no bloco
    {"Em junho, elas caíram. O Dimitri morreu diante da cela. O americano foi ver o gerador e nunca voltou.",
     6.5f, V},
    {"Estou no rádio, {PROF} {NOME}. Qualquer coisa, grite.", 4.0f, V},
};
static const Legenda APOS_R1[] = {
    {"'Nós não somos perigo.' ...É o que todos dizem, {PROF} {NOME}.", 4.0f, V},
};
static const Legenda INICIO_S1[] = {
    {"As luzes caíram, {PROF} {NOME}. O gerador fica no fim do corredor.", 4.0f, V},
    {"Vá. E não corra: ele ouve.", 3.0f, V},
    // apresenta o armário (respiracao.c): o jogador fica sabendo antes de precisar
    {"Se ele vier, entre num armário e segure a respiração. Nem um suspiro, {PROF} {NOME}.", 5.5f, V},
};
static const Legenda FIM_S1[] = {
    {"Luzes de volta, {PROF} {NOME}. Ele está na cela, como se nunca tivesse saído. Volte.", 5.0f, V},
};
static const Legenda APOS_R2[] = {
    {"'Você e nós falamos'... {PROF} {NOME}, ele está aprendendo a nossa língua.", 5.0f, V},
};
static const Legenda INICIO_S2[] = {
    {"De novo, {PROF} {NOME}. O painel da contenção fica no Arquivo.", 4.0f, V},
    {"A porta do Arquivo está trancada. A chave fica atrás de você, no chaveiro ao lado do quadro.", 5.0f, V},
    {"Eu vou descer até a cela. Se eu não voltar...", 3.5f, V},
};
static const Legenda FIM_S2[] = {
    // já é o Precursor imitando o Varela: só o nome, sem o título (a pista)
    {"Contenção estável, {NOME}. Pode voltar.", 3.5f, F},
};
static const Legenda APOS_R3[] = {
    // o Precursor imitando o Varela: só o nome, sem o título (a pista)
    {"{NOME}, ele quer conversar. Transmita: se você falar, a porta abre.", 4.5f, F},
    {"Confie em mim.", 2.5f, F},
};
// Durante a subida pela escada (cena_final.c): o rádio, a resposta e, quando a escotilha abre, o Varela em
// pessoa, lá em cima.
static const Legenda FIM_BOM_FALAS[] = {
    {"...{PROF} {NOME}? É o Varela. O de verdade. O que você disse a ele?", 4.5f, V},
    {"Nada que pudesse ser verdade.", 3.0f, J},
    {"Acabou, {PROF}. Pode subir.", 2.5f, P},
};
static const Legenda PORTA_TRANCADA[] = {
    {"A porta fica trancada enquanto você trabalha, {PROF} {NOME}. Volte ao console.", 4.5f, V},
};
static const Legenda RODADA_RECOMECA[] = {
    {"Vidro substituído. Recomece a leitura, {PROF} {NOME}. Com mais cuidado.", 4.5f, V},
};
static const Legenda PEGO_FALAS[] = {
    {"...{PROF} {NOME}? Responda! — Ele voltou ao começo do corredor. Tente de novo.", 4.5f, V},
};
// As mesmas situações depois que o Varela desceu (regras_radio_falso): quem fala é o Precursor, só pelo nome.
static const Legenda PORTA_TRANCADA_FALSO[] = {
    {"A porta fica trancada, {NOME}. Fique comigo.", 3.5f, F},
};
static const Legenda RODADA_RECOMECA_FALSO[] = {
    {"Vidro substituído, {NOME}. Recomece. Com cuidado: eu preciso de você.", 4.5f, F},
};
// O corpo no fim do arrasto: o americano que "foi ver o gerador e nunca voltou" (a carta do Varela).
static const Legenda CORPO_FALAS[] = {
    {"Uma lona do Exército. Um crachá na manga: CONSULTOR — EUA. Dois meses, e ninguém veio buscá-lo.", 6.5f, J},
};
static const Legenda PEGO_FALSO[] = {
    {"...{NOME}. Você voltou ao começo do corredor. Tente de novo. Eu espero.", 4.5f, F},
};

#undef V
#undef F
#undef J

typedef struct {
    const Legenda *falas;
    int n;
} Bloco;

#define BLOCO(vetor) {vetor, (int)(sizeof(vetor) / sizeof(vetor[0]))}

static const Bloco BLOCOS[FALAS_TOTAL] = {
    BLOCO(INTRO_INTERFONE),
    BLOCO(APOS_R1),
    BLOCO(INICIO_S1),
    BLOCO(FIM_S1),
    BLOCO(APOS_R2),
    BLOCO(INICIO_S2),
    BLOCO(FIM_S2),
    BLOCO(APOS_R3),
    BLOCO(FIM_BOM_FALAS),
    BLOCO(PORTA_TRANCADA),
    BLOCO(RODADA_RECOMECA),
    BLOCO(PEGO_FALAS),
    BLOCO(PORTA_TRANCADA_FALSO),
    BLOCO(RODADA_RECOMECA_FALSO),
    BLOCO(PEGO_FALSO),
    BLOCO(CORPO_FALAS),
};

BlocoFalas dialogo_versao_falsa(BlocoFalas bloco) {
    switch (bloco) {
    case FALAS_PORTA_TRANCADA:
        return FALAS_PORTA_TRANCADA_FALSO;
    case FALAS_RODADA_RECOMECA:
        return FALAS_RODADA_RECOMECA_FALSO;
    case FALAS_PEGO:
        return FALAS_PEGO_FALSO;
    default:
        return bloco; // as outras falas já são de quem tem que ser
    }
}

const Legenda *dialogo_falas(BlocoFalas bloco, int *n) {
    if (bloco < 0 || bloco >= FALAS_TOTAL) {
        *n = 0;
        return NULL;
    }
    *n = BLOCOS[bloco].n;
    return BLOCOS[bloco].falas;
}

// ================================================================== intro datilografada
static const char *const INTRO[INTRO_LINHAS] = {
    "CHÃ DE ALEGRIA, PERNAMBUCO — AGOSTO DE 1985.",
    "Há dois meses, algo desceu da nave que paira sobre a cidade.",
    // depois da fita (o sinal cai antes desta linha): o resto da história, sobre a tela preta
    "O Exército isolou a cidade. Toda noite, das 19:05 às 22:00, a nave canta.",
    "O que desceu é alto, quase humano, e fala por luzes. O SNI o mantém preso.",
    "Da última vez que as luzes caíram, dois homens morreram.",
    "Você é {o|a} {PROF} {NOME}, de linguística da UFPE. Nunca traduziu nada vivo.",
};

const char *dialogo_intro(int linha) {
    return (linha >= 0 && linha < INTRO_LINHAS) ? INTRO[linha] : "";
}

// ================================================================== textos soltos
static const char *const TEXTOS[TXT_TOTAL] = {
    [TXT_MENU_INICIAR] = "INICIAR",
    [TXT_MENU_SAIR] = "SAIR",
    [TXT_MENU_AVISO_PROVISORIO] = "[NOME PROVISÓRIO — título final a definir]",
    [TXT_PAUSA] = "PAUSA",
    [TXT_PAUSA_CONTINUAR] = "CONTINUAR",
    [TXT_PAUSA_MENU] = "VOLTAR AO MENU",
    [TXT_INTRO_PULAR] = "ENTER pula",
    [TXT_ID_PERGUNTA_GENERO] = "Professor ou professora?",
    [TXT_ID_PROFESSOR] = "PROFESSOR",
    [TXT_ID_PROFESSORA] = "PROFESSORA",
    [TXT_ID_DICA_GENERO] = "← → ou o mouse escolhem · ENTER ou clique confirma",
    [TXT_ID_PERGUNTA_NOME] = "Qual é o seu nome, {prof}?",
    [TXT_ID_DICA_NOME] = "Até 16 letras · ENTER confirma · sem nome, fica \"%s\"",
    [TXT_ID_CONTINUAR] = "CONTINUAR",
    [TXT_NOME_PADRAO] = "Moura",
    [TXT_PROF_MAIUSCULA_M] = "Professor",
    [TXT_PROF_MAIUSCULA_F] = "Professora",
    [TXT_PROF_MINUSCULA_M] = "professor",
    [TXT_PROF_MINUSCULA_F] = "professora",
    [TXT_HUD_VIDRO] = "VIDRO",
    [TXT_HUD_PLACAR] = "PLACAR",
    [TXT_HUD_FOLEGO] = "FÔLEGO",
    [TXT_HUD_SANIDADE] = "SANIDADE",
    [TXT_MIRA_CONSOLE] = "E — usar o console",
    [TXT_MIRA_PAINEL] = "E — abrir o painel de circuito",
    [TXT_MIRA_DIARIO] = "E — ler o bilhete",
    [TXT_MIRA_ARMARIO] = "E — esconder-se no armário",
    [TXT_MIRA_PORTA] = "E — porta da sala de observação",
    [TXT_MIRA_CHAVEIRO] = "E — pegar a chave do Arquivo",
    [TXT_MIRA_PORTA_ARQUIVO] = "E — porta do Arquivo",
    [TXT_MIRA_PORTA_ABRIR] = "E — abrir a porta",
    [TXT_MIRA_PORTA_FECHAR] = "E — fechar a porta",
    [TXT_MIRA_CORPO] = "E — examinar",
    [TXT_CENA_FITA_EXERCITO] = "EXÉRCITO BRASILEIRO — CHÃ DE ALEGRIA / PE",
    [TXT_ARMARIO_SAIR] = "E — sair do armário",
    [TXT_OBJETIVO_SALA] = "Vá ao console (E) e descubra o que ele diz.",
    [TXT_OBJETIVO_S1] = "Religue o gerador: painel 1, no fim do corredor (ao norte).",
    [TXT_OBJETIVO_S2] = "Religue a contenção: painel 2, no Arquivo, ao sul da sala.",
    [TXT_OBJETIVO_S2_CHAVE] = "Pegue a chave atrás de você, no chaveiro ao lado do quadro.",
    [TXT_AVISO_CHAVE] =
        "A sala do segundo gerador está trancada. Pegue a chave atrás de você, no chaveiro ao "
        "lado do quadro, para abrir a porta e voltar a energia.",
    [TXT_AVISO_CHAVE_PEGA] =
        "Você pegou a chave. Saia da sala e siga o corredor para o sul: a porta do Arquivo fica à direita.",
    [TXT_AVISO_PORTA_SEM_CHAVE] =
        "Trancada. A chave fica no chaveiro da sala de observação, ao lado do quadro.",
    [TXT_AVISO_PORTA_ANTES] = "Trancada. Não é por aqui agora: o gerador fica no fim do corredor, ao norte.",
    [TXT_OBJETIVO_VOLTAR] = "Volte para a sala de observação.",
    [TXT_OBJETIVO_RESPOSTA] = "Responda pelo console.",
    [TXT_TERMINAL_TITULO] = "ANALISADOR SEMÂNTICO SNI-85",
    [TXT_TERMINAL_OBSERVE] =
        "Acenda e apague a LUZ A [1] e veja o que ele responde. A tabela se preenche sozinha.",
    [TXT_TERMINAL_OBSERVE_DUAS] = "Teste as 4 combinações das luzes A [1] e B [2] e veja o que ele responde.",
    [TXT_TERMINAL_SELO_AJUDA] = "[H] AJUDA",
    [TXT_TERMINAL_SELO_FECHAR] = "[H] FECHAR AJUDA",
    [TXT_TERMINAL_ESCOLHA_CONECTIVO] = "O que significa o glifo âmbar?",
    [TXT_TERMINAL_TRADUZA] = "Ele está falando. Qual é a tradução?",
    [TXT_TERMINAL_ERRO] = "INCORRETO. O VIDRO CEDE.",
    [TXT_TERMINAL_CERTO] = "CORRETO.",
    [TXT_TERMINAL_RESPONDENDO] = "...ELE RESPONDE...",
    [TXT_TERMINAL_ANOTACAO] = "ANOTAÇÃO RECUPERADA: \"uma frase que nunca possa ser verdade\"",
    [TXT_TERMINAL_RESPONDA] = "RESPONDA.",
    [TXT_TERMINAL_SINTAXE_INVALIDA] = "SINTAXE INVÁLIDA",
    [TXT_TERMINAL_TRANSMITINDO] = "TRANSMITINDO...",
    [TXT_TERMINAL_FRASE] = "FRASE:",
    [TXT_TERMINAL_FICHAS] = "Monte a resposta com as fichas.",
    [TXT_TERMINAL_LEGENDA_PQ] = "P = VOCÊ FALAR · Q = PORTA ABRIR",
    [TXT_TERMINAL_FRASE_CHEIA] = "No máximo 7 fichas por frase.",
    [TXT_TERMINAL_INCOMPLETA] = "(frase incompleta)",
    [TXT_TERMINAL_FRASE_OBSERVADA] = "FRASE OBSERVADA",
    [TXT_TERMINAL_LUZ_ACESA] = "ACESA",
    [TXT_TERMINAL_LUZ_APAGADA] = "APAGADA",
    [TXT_TERMINAL_TABELA] = "TABELA-VERDADE",
    [TXT_TERMINAL_CABECALHO] = "RODADA",
    [TXT_TERMINAL_PLACAR] = "PLACAR",
    [TXT_TERMINAL_LUZ_UMA] = "LUZ A: %s",
    [TXT_TERMINAL_LUZ_DUAS] = "LUZ A: %s     LUZ B: %s",
    [TXT_TERMINAL_COLUNA] = "frase %d",
    [TXT_TERMINAL_COLUNA_UNICA] = "frase",
    [TXT_TERMINAL_ESTADO_LUZ] = "ESTADO DA LUZ",
    [TXT_PAINEL_CHAVE] = "[%d] %s  %s",
    [TXT_FALANTE_VARELA] = "GEN. VARELA (rádio)",
    [TXT_FALANTE_JOGADOR] = "{PROF} {NOME}",
    [TXT_FALANTE_VARELA_PRESENTE] = "GEN. VARELA",
    [TXT_PAINEL1_TITULO] = "PAINEL 1 — GERADOR AUXILIAR",
    [TXT_PAINEL2_TITULO] = "PAINEL 2 — CONTENÇÃO (ARQUIVO)",
    [TXT_PAINEL_RESOLVIDO] = "SAÍDA ACESA — ENERGIA RESTABELECIDA",
    [TXT_PAINEL_SAIDA] = "SAÍDA",
    [TXT_PAINEL_CHAVE_LIGADA] = "LIGADA",
    [TXT_PAINEL_CHAVE_DESLIGADA] = "DESLIGADA",
    [TXT_DIARIO] = // o bilhete do Varela verdadeiro, no Arquivo: a pista do final bom
    "Ele aprende as nossas vozes. Eu nunca te chamo só pelo nome: se o rádio te chamar assim, não sou eu. "
    "Ele só age sobre o que PODE ser verdade. Dê a ele uma frase que nunca possa ser. "
    "Algo como: você fala e você não fala (P ∧ ¬P). — General Varela",
    [TXT_DIARIO_FECHAR] = "E ou Esc — fechar",
    [TXT_FIM_RUIM_ACEITA] = "TRANSMISSÃO ACEITA.",
    [TXT_FIM_RUIM_OBRIGADO] = "OBRIGADO, {NOME}.", // só o nome, sem o título: como o rádio falso
    [TXT_FIM_RUIM_TELA] = "FINAL 2 DE 3 — A PORTA. Você abriu a porta para ele. Você nunca saiu do bloco. "
                          "Em agosto de 1985, todas as TVs de Pernambuco exibiram o mesmo símbolo.",
    [TXT_FIM_BOM_TELA] =
        "FINAL 1 DE 3 — O SILÊNCIO. Você calou o Precursor e saiu viv{o|a} de Chã de Alegria. "
        "Às 22:00, a nave foi embora. Oficialmente, nada desceu dela.",
    // A explicação de cada final, logo abaixo do texto: %s é a frase transmitida, em notação lógica (P, Q).
    [TXT_FIM_BOM_PORQUE] =
        "POR QUE VOCÊ VENCEU: a sua frase (%s) é uma contradição. Ela é falsa em todas as linhas "
        "da tabela-verdade. O Precursor só age sobre o que PODE ser verdade: sem nenhuma brecha, "
        "ele travou.",
    [TXT_FIM_RUIM_PORQUE] = "POR QUE VOCÊ PERDEU: a sua frase (%s) pode ser verdadeira em pelo menos uma "
                            "linha da tabela-verdade, e essa "
                            "brecha bastou para ele agir. O rádio que te chamava só pelo nome não era o "
                            "Varela. Da próxima vez, leia o "
                            "bilhete no Arquivo e transmita uma frase que nunca possa ser verdade.",
    [TXT_FIM_VER_PLACAR] = "ENTER — ver o placar  (%d)",
    // A barra de teclas (teclas.c): o que cada tecla faz agora, em poucas palavras
    [TXT_TECLA_LUZ_A] = "Luz A",
    [TXT_TECLA_AJUDA] = "Ajuda",
    [TXT_TECLA_FECHAR_AJUDA] = "Fechar ajuda",
    [TXT_TECLA_LUZ_B] = "Luz B",
    [TXT_TECLA_ESCOLHER] = "Escolher",
    [TXT_TECLA_CONFIRMAR] = "Confirmar",
    [TXT_TECLA_SAIR] = "Sair do terminal",
    [TXT_TECLA_FECHAR] = "Fechar",
    [TXT_TECLA_CHAVES] = "Liga / desliga as chaves",
    [TXT_TECLA_MOVER] = "Mover",
    [TXT_TECLA_USAR_FICHA] = "Usar ficha",
    [TXT_TECLA_ANDAR] = "Andar",
    [TXT_TECLA_OLHAR] = "Olhar",
    [TXT_TECLA_CORRER] = "Correr",
    [TXT_TECLA_INTERAGIR] = "Interagir",
    [TXT_TECLA_LANTERNA] = "Lanterna",
    [TXT_TECLA_PAUSA] = "Pausa",
    [TXT_TECLA_SAIR_ARMARIO] = "Sair do armário",
    [TXT_TECLA_COMANDOS] = "Comandos",
    // A cola do analisador (R1 e R2): cada conectivo em palavras do dia a dia, usando as luzes
    [TXT_COLA_TITULO] = "MANUAL DO ANALISADOR — os conectivos",
    [TXT_COLA_NAO] = "Inverte: luz acesa vira FALSO.",
    [TXT_COLA_E] = "VERDADE só com as duas acesas.",
    [TXT_COLA_OU] = "VERDADE se pelo menos uma acender.",
    [TXT_COLA_SE] = "FALSO só com A acesa e B apagada.",
    [TXT_COLA_XOU] = "VERDADE se só uma acender, não as duas.",
    [TXT_COLA_NE] = "FALSO só com as duas acesas (o contrário do E).",
    [TXT_COLA_COMPARE] = "Ache o cartão com as mesmas respostas da sua tabela.",
    [TXT_COLA_SUA_FRASE] = "SUA FRASE %d",
    [TXT_COLA_SUA_TABELA] = "SUA TABELA",
    [TXT_TERMINAL_EM_ANALISE] = "FRASE %d · EM ANÁLISE",
    [TXT_TABELA_LUZ_A] = "LUZ A",
    [TXT_TABELA_LUZ_B] = "LUZ B",
    [TXT_TABELA_RESPOSTA] = "RESPOSTA",
    [TXT_TABELA_VERDADE] = "VERDADE",
    [TXT_TABELA_FALSO] = "FALSO",
    [TXT_PAINEL_OBJETIVO] = "OBJETIVO: faça a corrente chegar à SAÍDA.",
    [TXT_MENU_RANKING] = "RANKING",
    [TXT_MENU_GRAFICOS] = "GRÁFICOS: %s",
    [TXT_GRAFICOS_AUTO] = "AUTOMÁTICO (%s)",
    [TXT_GRAFICOS_ALTO] = "ALTO",
    [TXT_GRAFICOS_MEDIO] = "MÉDIO",
    [TXT_GRAFICOS_BAIXO] = "BAIXO",
    [TXT_GRAFICOS_ULTRA] = "ULTRA",
    [TXT_FPS] = "%d FPS · %d,%d ms · %s · cena %d×%d", // o tempo com vírgula: "16,7 ms"
    [TXT_PAUSA_DICA_FPS] = "F4 mostra o FPS",
    [TXT_MENU_GANCHO] = "Agosto de 1985. Do outro lado do vidro, algo quer conversar.",
    [TXT_MENU_DATA_FITA] = "AGO 1985",
    [TXT_FITA_DATA] = "05.06.1985", // a filmagem: o dia em que a plataforma desceu (PROPOSTA_HISTORIA)
    [TXT_SUBLIMINAR_1] = "NÃO OLHE",
    [TXT_SUBLIMINAR_2] = "ELE ESTÁ AQUI",
    [TXT_SUBLIMINAR_3] = "ATRÁS DO VIDRO",
    [TXT_SUBLIMINAR_4] = "ELE OUVE VOCÊ",
    [TXT_SUBLIMINAR_5] = "CORRA",
    [TXT_MENU_LIDER] = "1º LUGAR: %s · %d PONTOS",
    [TXT_MENU_CTA] = "Você pode ser o próximo!",
    [TXT_MENU_CTA_VAZIO] = "Ninguém jogou ainda: seja o primeiro nome do ranking!",
    [TXT_RANKING_TITULO] = "RANKING — ANALISTAS DO SNI-85",
    [TXT_RANKING_VAZIO] = "Ninguém jogou ainda.",
    [TXT_RANKING_VOCE] = "VOCÊ",
    [TXT_RANKING_CTA_FIM] = "Jogue de novo e suba no ranking!",
    [TXT_FIM_POSICAO] = "%dº LUGAR NO RANKING · %d partidas",
    [TXT_FIM_FORA] = "Fora das %d melhores partidas",
    [TXT_AVALIA_TITULO] = "AVALIE O JOGO (opcional, sem nome)",
    [TXT_AVALIA_P1] = "Deu para entender o que fazer?",
    [TXT_AVALIA_P2] = "Deu medo?",
    [TXT_AVALIA_P3] = "Aprendeu algo de lógica?",
    [TXT_TECLA_PERGUNTA] = "Pergunta",
    [TXT_TECLA_ESTRELAS] = "Estrelas",
    [TXT_TECLA_ENVIAR] = "Enviar e ver o ranking",
    [TXT_TECLA_MENU] = "Menu",
    [TXT_RESP_TITULO] = "SEGURE A RESPIRAÇÃO",
    [TXT_RESP_ACERTOS] = "ACERTOS",
    [TXT_RESP_CHANCES] = "CHANCES",
    [TXT_RESP_SEGUROU] = "SEGUROU!",
    [TXT_RESP_AFASTANDO] = "Ele está se afastando... não saia ainda.",
    [TXT_RESP_OUVIU] = "ELE OUVIU!",
    [TXT_RESP_FOI] = "Ele foi embora...",
    [TXT_TECLA_RESPIRAR] = "Segurar a respiração",
    [TXT_PAINEL_BARULHO] = "BARULHO",
    [TXT_PAINEL_BONUS] = "%d MOVIMENTOS · BÔNUS +%d",
    [TXT_PAINEL_DICA_E] = "E: precisa das DUAS entradas acesas. Acenda a que pisca.",
    [TXT_PAINEL_DICA_OU] = "OU: basta UMA entrada acesa. Acenda a que pisca.",
    [TXT_PAINEL_DICA_NAO] = "NÃO inverte: apague a entrada que pisca.",
    [TXT_FIM_VITORIA] = "VITÓRIA",
    [TXT_FIM_DERROTA] = "DERROTA",
    [TXT_FIM_PLACAR] = "PLACAR TOTAL",
    [TXT_FIM_TEMPO] = "TEMPO",
    [TXT_FIM_ERROS] = "ERROS",
    [TXT_FIM_ENTER] = "Pressione ENTER",
    [TXT_FIM_RODAPE] = "Projeto Integrador PIF · nome provisório",
    [TXT_FIM_JOGADOR] = "{PROF} {NOME}",
    [TXT_TERMINAL_OPERADOR] = "{OPERADOR|OPERADORA}: {PROF} {NOME}", // no alto do analisador
    [TXT_ID_AVISO_NOME] = "Seu nome fica só nesta partida: nada é gravado e ele é apagado ao voltar ao menu.",
    [TXT_PLACA_POSTO] = "BLOCO 85", // placas pintadas em estêncil nas paredes (cenario.c)
    [TXT_PLACA_RESTRITA] = "ÁREA RESTRITA",
    [TXT_PLACA_ARQUIVO] = "ARQUIVO",
    [TXT_PLACA_CAIXA_1] = "EXÉRCITO BRASILEIRO", // a placa pregada nos caixotes (caixas.c)
    [TXT_PLACA_CAIXA_2] = "CHÃ DE ALEGRIA - PE",
    // Filtro VHS (F1 alterna): "%d/%d · nome" aparece no canto por alguns segundos.
    [TXT_VHS_ROTULO] = "FILTRO VHS %d/%d · %s",
    [TXT_VHS_DESLIGADO] = "DESLIGADO",
    [TXT_VHS_ORIGINAL] = "ORIGINAL",
    [TXT_VHS_FITA_CASEIRA] = "FITA CASEIRA (1985)",
    [TXT_VHS_FITA_GASTA] = "FITA GASTA",
    [TXT_VHS_MONITOR_CRT] = "MONITOR CRT",
    [TXT_VHS_VIGILANCIA] = "CÂMERA DE VIGILÂNCIA",
};

// As mesmas dicas, com os botões do controle de Xbox. Só entram aqui os textos que citam teclas; o resto
// (NULL) fica igual. Os formatos (%s, %d) são os mesmos da versão do teclado.
static const char *const TEXTOS_CONTROLE[TXT_TOTAL] = {
    [TXT_INTRO_PULAR] = "A pula",
    [TXT_ID_DICA_GENERO] = "← → escolhem · A confirma",
    [TXT_ID_DICA_NOME] = "A confirma · sem teclado, fica \"%s\"",
    [TXT_MIRA_CONSOLE] = "A — usar o console",
    [TXT_MIRA_PAINEL] = "A — abrir o painel de circuito",
    [TXT_MIRA_DIARIO] = "A — ler o bilhete",
    [TXT_MIRA_ARMARIO] = "A — esconder-se no armário",
    [TXT_MIRA_PORTA] = "A — porta da sala de observação",
    [TXT_MIRA_CHAVEIRO] = "A — pegar a chave do Arquivo",
    [TXT_MIRA_PORTA_ARQUIVO] = "A — porta do Arquivo",
    [TXT_MIRA_PORTA_ABRIR] = "A — abrir a porta",
    [TXT_MIRA_PORTA_FECHAR] = "A — fechar a porta",
    [TXT_ARMARIO_SAIR] = "A — sair do armário",
    [TXT_OBJETIVO_SALA] = "Vá ao console (A) e descubra o que ele diz.",
    [TXT_TERMINAL_OBSERVE] =
        "Acenda e apague a LUZ A [X] e veja o que ele responde. A tabela se preenche sozinha.",
    [TXT_TERMINAL_OBSERVE_DUAS] = "Teste as 4 combinações das luzes A [X] e B [Y] e veja o que ele responde.",
    [TXT_TERMINAL_SELO_AJUDA] = "[VIEW] AJUDA",
    [TXT_TERMINAL_SELO_FECHAR] = "[VIEW] FECHAR AJUDA",
    [TXT_DIARIO_FECHAR] = "A ou B — fechar",
    [TXT_FIM_VER_PLACAR] = "A — ver o placar  (%d)",
    [TXT_FIM_ENTER] = "Pressione A",
};

static bool usa_controle = false;

void dialogo_usa_controle(bool controle) {
    usa_controle = controle;
}

const char *dialogo_texto(TextoId id) {
    if (id < 0 || id >= TXT_TOTAL || TEXTOS[id] == NULL) return "";
    if (usa_controle && TEXTOS_CONTROLE[id] != NULL) return TEXTOS_CONTROLE[id];
    return TEXTOS[id];
}

void dialogo_personaliza(const Identidade *id, const char *modelo, char *saida, size_t tamanho) {
    const Marcador marcadores[] = {
        {"NOME", id->nome},
        {"PROF", dialogo_texto(id->feminino ? TXT_PROF_MAIUSCULA_F : TXT_PROF_MAIUSCULA_M)},
        {"prof", dialogo_texto(id->feminino ? TXT_PROF_MINUSCULA_F : TXT_PROF_MINUSCULA_M)},
    };
    regras_monta_texto(modelo, marcadores, (int)(sizeof(marcadores) / sizeof(marcadores[0])), id->feminino,
                       saida, tamanho);
}

const char *dialogo_nome_fase(int fase) {
    static const char *const nomes[FASE_TOTAL] = {
        "",        "Intro",    "Rodada 1",       "Saída 1", "Rodada 2",
        "Saída 2", "Rodada 3", "Resposta final", "Final",   "Final",
    };
    return (fase >= 0 && fase < FASE_TOTAL) ? nomes[fase] : "";
}

// ================================================================== rodadas
static const char *const CONECTIVOS[CONECTIVOS_ESCOLHA] = {"NÃO", "E", "OU", "SE…ENTÃO"};

const char *dialogo_conectivo(int indice) {
    return (indice >= 0 && indice < CONECTIVOS_ESCOLHA) ? CONECTIVOS[indice] : "";
}

// Ordem de exibição; a resposta certa de cada rodada está em rodadas.c.
static const char *const TRADUCOES[3][3] = {
    {"\"Nós somos perigo.\"", "\"Nós não somos perigo.\"", "\"Não há nós sem perigo.\""},
    {"\"Você ou nós falamos.\"", "\"Se você fala, nós falamos.\"", "\"Você e nós falamos.\""},
    {"\"Se você falar, então a porta abre.\"", "\"A porta abre e você fala.\"",
     "\"Se a porta abrir, você fala.\""},
};

const char *dialogo_opcao_traducao(int rodada, int opcao) {
    if (rodada < 1 || rodada > 3 || opcao < 0 || opcao > 2) return "";
    return TRADUCOES[rodada - 1][opcao];
}

// ================================================================== léxico (ordem dos glifos em glifos.h)
static const char *const SIGNIFICADOS[] = {
    "NÃO", "E",    "OU",     "SE…ENTÃO", "SE E SÓ SE", "LUZ A", "LUZ B",
    "NÓS", "VOCÊ", "PERIGO", "FALAR",    "PORTA",      "ABRIR",
};

const char *dialogo_significado_glifo(int glifo) {
    int n = (int)(sizeof(SIGNIFICADOS) / sizeof(SIGNIFICADOS[0]));
    return (glifo >= 0 && glifo < n) ? SIGNIFICADOS[glifo] : "?";
}

// ================================================================== portas lógicas dos painéis
static const char *const PORTAS[] = {"E", "OU", "OU-EXCLUSIVO", "NÃO-E", "NÃO"};

const char *dialogo_porta(int tipo) {
    return (tipo >= 0 && tipo < 5) ? PORTAS[tipo] : "?";
}

// ================================================================== fichas da resposta final
static const char *const FICHAS[] = {
    "[VOCÊ FALAR]", "[PORTA ABRIR]", "[NÃO]", "[E]", "[OU]", "[SE…ENTÃO]", "[APAGAR]", "[TRANSMITIR]",
};

const char *dialogo_ficha(int indice) {
    return (indice >= 0 && indice < 8) ? FICHAS[indice] : "";
}
