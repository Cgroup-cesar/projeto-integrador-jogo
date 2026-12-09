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

#endif
