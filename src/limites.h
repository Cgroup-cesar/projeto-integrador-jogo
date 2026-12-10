// limites.h — a caixa (BoundingBox) de cada modelo e de cada malha, calculada uma vez só.
//
// GetModelBoundingBox e GetMeshBoundingBox percorrem todos os vértices na CPU. Chamadas no desenho, em
// cada passe (sombra, reflexo e cena) e para cada cópia (as 7 câmeras), custavam mais de 10 ms por quadro.
// Os vértices não mudam depois do carregamento, então a primeira resposta vale para sempre: estas funções
// devolvem exatamente o que a raylib devolveria, guardado numa tabela fixa (sem malloc).
#ifndef LIMITES_H
#define LIMITES_H

#include "raylib.h"

BoundingBox limites_modelo(const Model *m); // = GetModelBoundingBox(*m)
BoundingBox limites_malha(Mesh m);          // = GetMeshBoundingBox(m)
void limites_esquece(void);                 // esvazia a tabela (ao descarregar os modelos)
// false se a caixa (no espaço do modelo, levada por `transforma`, como no DrawMesh) está inteira fora do que
// o passe atual vê (a câmera da cena, a do reflexo ou a da lanterna, pelas matrizes da rlgl). Conservador:
// só diz false quando os 8 cantos estão do lado de fora do mesmo plano, então nunca some o que apareceria.
bool limites_na_tela(BoundingBox caixa, Matrix transforma);
// O mesmo teste para um DrawModelEx com estes parâmetros (a mesma matriz que ele monta), com a caixa das
// malhas como estão no arquivo.
bool limites_modelo_na_tela(const Model *m, Vector3 pos, Vector3 eixo, float graus, Vector3 escala);

#endif
