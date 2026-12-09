// mapas.c — os mapas PBR dos materiais (ver mapas.h). Cada pixel sai de materiais_pixel (função pura): a cor
// vai para o albedo, a altura vira normal (diferenças centrais) e oclusão (o quanto o ponto está abaixo da
// média em volta), e a rugosidade e o metal vão direto para o ORM.
#include "mapas.h"
#include "tarefas.h"
#include <math.h>
#include <stdlib.h>

// ------------------------------------------------------------------ cores da paleta
typedef struct {
    Color base, secundaria; // a mistura do pixel vai de uma à outra
} CoresMaterial;

static const Color COR_TIJOLO = {0x4a, 0x30, 0x26, 255}; // onde a parede descascou até o tijolo

static CoresMaterial cores(TipoMaterial m) {
    switch (m) {
    case MATERIAL_CONCRETO: // tinta clara, verde-acinzentada; por baixo, o reboco úmido e escuro
        return (CoresMaterial){{0x6c, 0x86, 0x7e, 255}, {0x2a, 0x3a, 0x35, 255}};
    case MATERIAL_AZULEJO: // esmalte verde-água; sujeira e rejunte escuros
        return (CoresMaterial){{0x5c, 0x7e, 0x76, 255}, {0x1c, 0x22, 0x20, 255}};
    case MATERIAL_PISO: // ladrilho cinza-esverdeado; a poeira e o rejunte, escuros
        return (CoresMaterial){{0x3a, 0x44, 0x40, 255}, {0x18, 0x1a, 0x17, 255}};
    case MATERIAL_TETO: // a laje pintada; a mancha de infiltração, escura
        return (CoresMaterial){{0x74, 0x84, 0x7c, 255}, {0x2a, 0x34, 0x30, 255}};
    case MATERIAL_METAL:
        return (CoresMaterial){{0xf0, 0xf0, 0xf0, 255}, {0xa0, 0x5a, 0x34, 255}}; // neutro; ferrugem
    default:
        return (CoresMaterial){{0x35, 0x38, 0x2a, 255}, {0x44, 0x2c, 0x1c, 255}}; // porta
    }
}

static unsigned char canal(float valor) {
    return (unsigned char)Clamp(valor, 0.0f, 255.0f);
}

static Color cor_do_pixel(CoresMaterial c, PixelMaterial p) {
    float t = Clamp(p.mistura, 0.0f, 1.0f), k = Clamp(p.tijolo, 0.0f, 1.0f);
    return (Color){canal(Lerp(Lerp(c.base.r, c.secundaria.r, t), COR_TIJOLO.r, k) * p.brilho),
                   canal(Lerp(Lerp(c.base.g, c.secundaria.g, t), COR_TIJOLO.g, k) * p.brilho),
                   canal(Lerp(Lerp(c.base.b, c.secundaria.b, t), COR_TIJOLO.b, k) * p.brilho), 255};
}

// ------------------------------------------------------------------ escala do relevo
float mapas_metros(TipoMaterial m) {
    switch (m) {
    case MATERIAL_CONCRETO:
        return TEXTURA_METROS_CONCRETO;
    case MATERIAL_AZULEJO:
        return PE_DIREITO;
    case MATERIAL_PISO:
        return TEXTURA_METROS_PISO;
    case MATERIAL_TETO:
        return TEXTURA_METROS_TETO;
    default:
        return TEXTURA_METROS_METAL;
    }
}

// A diferença entre o fundo (altura 0) e a face (altura 1), em metros: o rejunte do azulejo é raso; o
// buraco no reboco, fundo.
static float profundidade(TipoMaterial m) {
    switch (m) {
    case MATERIAL_CONCRETO:
        return 0.007f;
    case MATERIAL_AZULEJO:
        return 0.004f;
    case MATERIAL_PISO:
        return 0.004f;
    case MATERIAL_TETO:
        return 0.005f;
    case MATERIAL_METAL:
        return 0.003f;
    default:
        return 0.006f;
    }
}

// ------------------------------------------------------------------ altura → normal e oclusão
static float amostra(const float *a, int w, int h, int x, int y) {
    x = ((x % w) + w) % w; // dá a volta: a textura repete sem emenda
    y = ((y % h) + h) % h;
    return a[y * w + x];
}

// Um passe da média de caixa: na linha (de lado) ou na coluna (de cima para baixo), raio r.
typedef struct {
    const float *de;
    float *para;
    int w, h, r;
    bool coluna;
} Borrao;

static void borra_linhas(void *contexto, int y0, int y1) {
    const Borrao *b = (const Borrao *)contexto;
    for (int y = y0; y < y1; y++) // carregamento: a média de cada pixel (não é map/filter/fold)
        for (int x = 0; x < b->w; x++) {
            float s = 0.0f;
            for (int k = -b->r; k <= b->r; k++)
                s += b->coluna ? amostra(b->de, b->w, b->h, x, y + k) : amostra(b->de, b->w, b->h, x + k, y);
            b->para[y * b->w + x] = s / (float)(2 * b->r + 1);
        }
}

// Média da altura numa janela de (2r+1)² pixels: dois passes de caixa (linha, depois coluna). Cada passe
// divide as linhas entre os núcleos; o da coluna só começa com o da linha inteiro pronto.
static void borra(const float *de, float *para, float *tmp, int w, int h, int r) {
    Borrao linha = {de, tmp, w, h, r, false}, coluna = {tmp, para, w, h, r, true};
    tarefas_em_faixas(borra_linhas, &linha, h);
    tarefas_em_faixas(borra_linhas, &coluna, h);
}

typedef struct {
    const float *alt, *media;
    Color *normal, *orm;
    int w, h;
    float forca;
} Relevo;

static void relevo_linhas(void *contexto, int y0, int y1) {
    const Relevo *g = (const Relevo *)contexto;
    const float *alt = g->alt;
    int w = g->w, h = g->h;
    for (int y = y0; y < y1; y++) // padrão MAP: cada pixel → a normal e a oclusão
        for (int x = 0; x < w; x++) {
            float dx = (amostra(alt, w, h, x + 1, y) - amostra(alt, w, h, x - 1, y)) * 0.5f * g->forca;
            float dy = (amostra(alt, w, h, x, y + 1) - amostra(alt, w, h, x, y - 1)) * 0.5f * g->forca;
            Vector3 n = Vector3Normalize((Vector3){-dx, -dy, 1.0f});
            g->normal[y * w + x] = (Color){canal((n.x * 0.5f + 0.5f) * 255.0f),
                                           canal((n.y * 0.5f + 0.5f) * 255.0f),
                                           canal((n.z * 0.5f + 0.5f) * 255.0f), 255};
            float fundo = g->media != NULL ? g->media[y * w + x] - alt[y * w + x] : 0.0f; // > 0: abaixo
            g->orm[y * w + x].r = canal(255.0f * Clamp(1.0f - 2.2f * fundo, 0.25f, 1.0f));
        }
}

static void normal_e_oclusao(const float *alt, Color *normal, Color *orm, int w, int h, float forca) {
    float *media = malloc(sizeof(float) * (size_t)w * (size_t)h);
    float *tmp = malloc(sizeof(float) * (size_t)w * (size_t)h);
    bool borrou = media != NULL && tmp != NULL;
    if (borrou) borra(alt, media, tmp, w, h, w / 128 > 2 ? w / 128 : 2);
    Relevo g = {alt, borrou ? media : NULL, normal, orm, w, h, forca};
    tarefas_em_faixas(relevo_linhas, &g, h);
    free(media);
    free(tmp);
}

// ------------------------------------------------------------------ gerar
// O que cada faixa de linhas precisa para gerar os seus pixels (as faixas não se tocam).
typedef struct {
    TipoMaterial m;
    CoresMaterial c;
    int largura, altura;
    Color *cor, *orm;
    float *alt;
} Geracao;

// As linhas [y0, y1) da textura: cada pixel sai só de (u, v), então a ordem e a thread não mudam nada.
static void gera_linhas(void *contexto, int y0, int y1) {
    const Geracao *g = (const Geracao *)contexto;
    // padrão MAP: cada pixel (u, v) → a cor, a altura, a rugosidade e o metal do material
    for (int y = y0; y < y1; y++)
        for (int x = 0; x < g->largura; x++) {
            float u = (x + 0.5f) / (float)g->largura, v = (y + 0.5f) / (float)g->altura;
            PixelMaterial p = materiais_pixel(g->m, u, v, TEXTURA_SUJEIRA, TEXTURA_SEMENTE);
            int i = y * g->largura + x;
            g->cor[i] = cor_do_pixel(g->c, p);
            g->orm[i] = (Color){255, canal(p.rugosidade * 255.0f), canal(p.metal * 255.0f), 255};
            if (g->alt != NULL) g->alt[i] = p.altura;
        }
}

MapasMaterial mapas_gera(TipoMaterial m, int largura, int altura) {
    MapasMaterial r = {GenImageColor(largura, altura, BLANK), GenImageColor(largura, altura, BLANK),
                       GenImageColor(largura, altura, BLANK)};
    float *alt = malloc(sizeof(float) * (size_t)largura * (size_t)altura);
    Geracao g = {m, cores(m), largura, altura, (Color *)r.cor.data, (Color *)r.orm.data, alt};
    // o grosso do carregamento (segundos numa thread só): as linhas divididas entre os núcleos
    tarefas_em_faixas(gera_linhas, &g, altura);
    Color *orm = g.orm;
    // força do relevo: a profundidade em metros dividida pelo tamanho de um pixel em metros
    float forca = profundidade(m) / (mapas_metros(m) / (float)largura);
    if (alt != NULL) normal_e_oclusao(alt, (Color *)r.normal.data, orm, largura, altura, forca);
    else ImageClearBackground(&r.normal, (Color){128, 128, 255, 255});
    free(alt);
    return r;
}

MapasMaterial mapas_lisos(float rugosidade) {
    MapasMaterial r = {{0}, GenImageColor(4, 4, (Color){128, 128, 255, 255}),
                       GenImageColor(4, 4, (Color){255, canal(rugosidade * 255.0f), 0, 255})};
    return r;
}
