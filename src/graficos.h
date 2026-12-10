// graficos.h — a qualidade gráfica que a pessoa vê: o modo automático (mede a partida e desce de nível
// quando a máquina não aguenta) e a opção GRÁFICOS do menu (Automático, Alto, Médio, Baixo).
// O Alto é o visual de referência; nenhum nível muda as texturas (ver qualidade.c).
#ifndef GRAFICOS_H
#define GRAFICOS_H

#include "estado.h"

void graficos_atualiza(Estado *e, float dt); // F4 e, no automático, mede os quadros e desce se precisar
// F4 ligado: o FPS, o tempo do quadro, a qualidade e a resolução da cena, no canto de baixo à direita.
void graficos_desenha(const Estado *e);
// O texto da linha do menu ("GRÁFICOS: AUTOMÁTICO (ALTO)", "GRÁFICOS: MÉDIO"...).
void graficos_texto_menu(char *saida, size_t tamanho);
// Avança (+1) ou volta (−1) na lista Automático → Alto → Médio → Baixo.
void graficos_troca(int passo);
// Teste (--vitrine-qualidade s): troca de nível sozinha a cada `s` segundos (Alto, Médio, Baixo, Ultra...),
// com o jogo rodando, para conferir que nenhuma troca quebra a imagem. 0 = desligada.
void graficos_vitrine(float segundos);

#endif
