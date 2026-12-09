// limites.c — a caixa de cada modelo e de cada malha, calculada uma vez (ver limites.h).
#include "limites.h"
#include <string.h>

#define MAX_LIMITES 64 // modelos e malhas diferentes que pedem a caixa (o jogo usa uns 20)

// A chave: os vértices (o ponteiro e a quantidade) e, num modelo, também a transformação, que a raylib
// aplica na caixa. Ponteiro igual com os mesmos números é a mesma malha, porque nada mexe nos vértices
// depois do carregamento (as peças separadas de armario_modelo.c e porta_bunker.c são malhas novas).
typedef struct {
    const void *dados;
    int quantidade;
    Matrix transforma;
    BoundingBox caixa;
} Limite;

static Limite tabela[MAX_LIMITES];
static int n_limites;

static const Limite *procura(const void *dados, int quantidade, const Matrix *t) {
    for (int i = 0; i < n_limites; i++) // padrão FILTER: a entrada com a mesma chave (no máximo uma)
        if (tabela[i].dados == dados && tabela[i].quantidade == quantidade &&
            memcmp(&tabela[i].transforma, t, sizeof(Matrix)) == 0)
            return &tabela[i];
    return NULL;
}

static BoundingBox guarda(const void *dados, int quantidade, Matrix t, BoundingBox caixa) {
    if (n_limites < MAX_LIMITES) tabela[n_limites++] = (Limite){dados, quantidade, t, caixa};
    return caixa; // tabela cheia: só não guarda (fica correto, só mais lento)
}

BoundingBox limites_modelo(const Model *m) {
    const Limite *l = procura(m->meshes, m->meshCount, &m->transform);
    return l != NULL ? l->caixa : guarda(m->meshes, m->meshCount, m->transform, GetModelBoundingBox(*m));
}

BoundingBox limites_malha(Mesh m) {
    Matrix sem = {0}; // as malhas não têm transformação: a chave fica com a matriz zerada
    const Limite *l = procura(m.vertices, m.vertexCount, &sem);
    return l != NULL ? l->caixa : guarda(m.vertices, m.vertexCount, sem, GetMeshBoundingBox(m));
}

void limites_esquece(void) {
    n_limites = 0;
}
