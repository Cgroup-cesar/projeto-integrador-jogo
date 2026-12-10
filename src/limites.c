// limites.c — a caixa de cada modelo e de cada malha, calculada uma vez (ver limites.h).
#include "limites.h"
#include "rlgl.h"
#include "raymath.h"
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

bool limites_na_tela(BoundingBox caixa, Matrix transforma) {
    // a mesma conta do DrawMesh: modelo × transformação acumulada × vista × projeção
    Matrix m = MatrixMultiply(MatrixMultiply(MatrixMultiply(transforma, rlGetMatrixTransform()),
                                             rlGetMatrixModelview()),
                              rlGetMatrixProjection());
    int fora[6] = {0};
    for (int k = 0; k < 8; k++) { // padrão FOLD: quantos cantos ficam fora de cada plano do recorte
        float x = k & 1 ? caixa.max.x : caixa.min.x, y = k & 2 ? caixa.max.y : caixa.min.y;
        float z = k & 4 ? caixa.max.z : caixa.min.z;
        float cx = m.m0 * x + m.m4 * y + m.m8 * z + m.m12, cy = m.m1 * x + m.m5 * y + m.m9 * z + m.m13;
        float cz = m.m2 * x + m.m6 * y + m.m10 * z + m.m14, cw = m.m3 * x + m.m7 * y + m.m11 * z + m.m15;
        fora[0] += cx < -cw;
        fora[1] += cx > cw;
        fora[2] += cy < -cw;
        fora[3] += cy > cw;
        fora[4] += cz < -cw;
        fora[5] += cz > cw;
    }
    for (int p = 0; p < 6; p++) // padrão FILTER: algum plano com os 8 cantos do lado de fora
        if (fora[p] == 8) return false;
    return true;
}

bool limites_modelo_na_tela(const Model *m, Vector3 pos, Vector3 eixo, float graus, Vector3 escala) {
    if (m->meshCount <= 0) return false;
    BoundingBox caixa = limites_malha(m->meshes[0]);
    for (int i = 1; i < m->meshCount; i++) { // padrão FOLD: a caixa que cobre todas as malhas
        BoundingBox b = limites_malha(m->meshes[i]);
        caixa.min = Vector3Min(caixa.min, b.min);
        caixa.max = Vector3Max(caixa.max, b.max);
    }
    Matrix t = MatrixMultiply(MatrixMultiply(MatrixScale(escala.x, escala.y, escala.z),
                                             MatrixRotate(eixo, graus * DEG2RAD)),
                              MatrixTranslate(pos.x, pos.y, pos.z));
    return limites_na_tela(caixa, MatrixMultiply(m->transform, t));
}
