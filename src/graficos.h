// graficos.h — a qualidade gráfica que a pessoa vê: o modo automático (mede a partida e desce de nível
// quando a máquina não aguenta) e a opção GRÁFICOS do menu (Automático, Alto, Médio, Baixo).
// O Alto é o visual de referência; nenhum nível muda as texturas (ver qualidade.c).
#ifndef GRAFICOS_H
#define GRAFICOS_H

#include "estado.h"

void graficos_atualiza(Estado *e, float dt); // no automático, mede os quadros da partida e desce se precisar
// O texto da linha do menu ("GRÁFICOS: AUTOMÁTICO (ALTO)", "GRÁFICOS: MÉDIO"...).
void graficos_texto_menu(char *saida, size_t tamanho);
// Avança (+1) ou volta (−1) na lista Automático → Alto → Médio → Baixo.
void graficos_troca(int passo);

#endif
