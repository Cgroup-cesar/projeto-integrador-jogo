// posfx.c — os render targets (cena HDR com profundidade e o quadro LDR), o shader de luz (PBR, textos em
// sombreadores.c), os mapas de material e o tone mapping. O VHS fica em vhs.c.
#include "posfx.h"
#include "vhs.h"
#include "sombreadores.h"
#include "efeitos.h"
#include "qualidade.h"
#include "rlgl.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

static bool usa_glsl_100(void) {
    return rlGetVersion() == RL_OPENGL_ES_20;
}

// Unidades de textura que a raylib não usa (ela usa a 0 e, no lote, da 1 à 4): os mapas ficam ligados nelas.
#define UNIDADE_NORMAL 9
#define UNIDADE_ORM    10
#define UNIDADE_REFLEXO 11
#define UNIDADE_ALCANCE 13 // o mapa de alcance das luzes (12 é a sombra da lanterna, em efeitos.c)
#define UNIDADE_COR     14 // a cor do material, no modo triplanar

static Texture2D alcance_luz; // Nivel.alcance_luz numa textura (o mapa não muda: criada uma vez)

// Um alvo de render com cor em ponto flutuante (o que passa de 1 não satura). profundidade: 0 = nenhuma,
// 1 = numa textura (os passes de tela leem a distância de cada pixel), 2 = renderbuffer (só o teste de
// profundidade). id 0 = não montou (o chamador segue sem o efeito).
RenderTexture2D posfx_cria_alvo_float(int w, int h, int formato, int profundidade) {
    RenderTexture2D t = {0};
    t.id = rlLoadFramebuffer();
    if (t.id == 0) return t;
    rlEnableFramebuffer(t.id);
    t.texture = (Texture2D){rlLoadTexture(NULL, w, h, formato, 1), w, h, 1, formato};
    rlFramebufferAttach(t.id, t.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    if (profundidade > 0) {
        t.depth = (Texture2D){rlLoadTextureDepth(w, h, profundidade == 2), w, h, 1, 19};
        rlFramebufferAttach(t.id, t.depth.id, RL_ATTACHMENT_DEPTH,
                            profundidade == 2 ? RL_ATTACHMENT_RENDERBUFFER : RL_ATTACHMENT_TEXTURE2D, 0);
    }
    bool completo = rlFramebufferComplete(t.id);
    rlDisableFramebuffer();
    if (!completo) {
        TraceLog(LOG_WARNING, "PRECURSOR: um alvo de render (%d x %d) não montou; o efeito fica desligado", w,
                 h);
        posfx_libera_alvo_float(&t);
        return (RenderTexture2D){0};
    }
    rlTextureParameters(t.texture.id, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_LINEAR);
    rlTextureParameters(t.texture.id, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_LINEAR);
    rlTextureParameters(t.texture.id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_CLAMP);
    rlTextureParameters(t.texture.id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP);
    return t;
}

// O framebuffer primeiro: rlUnloadFramebuffer consulta a profundidade presa a ele e a apaga (como faz a
// UnloadRenderTexture da raylib). Antes a profundidade era apagada aqui também, e na segunda vez o mesmo ID
// já podia ser de uma textura nova, que sumia: trocar de qualidade com o jogo rodando deixava a tela
// vermelha ou preta (quando a ordem dos IDs mudou, com o alvo do FXAA).
void posfx_libera_alvo_float(RenderTexture2D *t) {
    if (t->id == 0) return;
    rlUnloadFramebuffer(t->id);
    rlUnloadTexture(t->texture.id);
    *t = (RenderTexture2D){0};
}

static RenderTexture2D cria_hdr(int w, int h) {
    return posfx_cria_alvo_float(w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, 1);
}

static void libera_hdr(RenderTexture2D *t) {
    posfx_libera_alvo_float(t);
}

// O tamanho da cena 3D para uma janela: a escala do preset e, se passar do teto de pixels, a mesma proporção
// reduzida até caber (a cena é ampliada até a janela; o custo dela cresce com os pixels).
static void tamanho_alvo(int largura_janela, int altura_janela, int *w, int *h) {
    float escala = usa_glsl_100() ? ESCALA_RENDER : qualidade()->escala;
    float fw = largura_janela * escala, fh = altura_janela * escala;
    int teto = usa_glsl_100() ? 0 : qualidade()->pixels_max;
    if (teto > 0 && fw * fh > (float)teto) {
        float k = sqrtf((float)teto / (fw * fh));
        fw *= k;
        fh *= k;
    }
    *w = fw < 64.0f ? 64 : (int)fw;
    *h = fh < 36.0f ? 36 : (int)fh;
}

static void cria_alvo(Recursos *rec, int largura_janela, int altura_janela) {
    int w, h;
    tamanho_alvo(largura_janela, altura_janela, &w, &h);
    rec->alvo = LoadRenderTexture(w, h);
    rec->alvo_susto = LoadRenderTexture(w, h);
    rec->alvo_vhs = LoadRenderTexture(w, h);
    SetTextureFilter(rec->alvo_vhs.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(rec->alvo.texture, TEXTURE_FILTER_BILINEAR);
    rec->hdr = usa_glsl_100() ? (RenderTexture2D){0} : cria_hdr(w, h);
    float fr = qualidade()->reflexo;
    int rw = (int)(w * fr), rh = (int)(h * fr);
    rec->reflexo = rec->hdr.id != 0 && fr > 0.0f ? cria_hdr(rw > 16 ? rw : 16, rh > 16 ? rh : 16)
                                                 : (RenderTexture2D){0};
    if (rec->reflexo.id != 0) { // os mipmaps são o borrado do reflexo no chão rugoso
        int mips = 1;
        rlGenTextureMipmaps(rec->reflexo.texture.id, rec->reflexo.texture.width, rec->reflexo.texture.height,
                            rec->reflexo.texture.format, &mips);
        rec->reflexo.texture.mipmaps = mips;
        rlTextureParameters(rec->reflexo.texture.id, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_MIP_LINEAR);
    }
    rec->alvo_largura = w;
    rec->alvo_altura = h;
}

static void libera_alvo(Recursos *rec) {
    UnloadRenderTexture(rec->alvo);
    UnloadRenderTexture(rec->alvo_susto);
    UnloadRenderTexture(rec->alvo_vhs);
    libera_hdr(&rec->hdr);
    libera_hdr(&rec->reflexo);
}

static void carrega_emissivo(Recursos *rec) {
    rec->emissivo = usa_glsl_100() ? (Shader){0} : LoadShaderFromMemory(NULL, sombreador_emissivo_fs());
    rec->emissivo_ok = rec->emissivo.id != 0 && IsShaderValid(rec->emissivo);
    if (rec->emissivo_ok) rec->loc_emissivo_intensidade = GetShaderLocation(rec->emissivo, "intensidade");
}

static void carrega_tom(Recursos *rec) {
    rec->tom = usa_glsl_100() ? (Shader){0} : LoadShaderFromMemory(NULL, sombreador_tom_fs());
    rec->tom_ok = rec->tom.id != 0 && IsShaderValid(rec->tom);
    if (rec->tom_ok) rec->loc_tom_exposicao = GetShaderLocation(rec->tom, "exposicao");
}

static void carrega_luz(Recursos *rec) {
    bool v100 = usa_glsl_100();
    rec->luz = LoadShaderFromMemory(sombreador_luz_vs(v100), sombreador_luz_fs(v100));
    rec->luz_ok = IsShaderValid(rec->luz);
    if (!rec->luz_ok) {
        TraceLog(LOG_WARNING, "PRECURSOR: shader de luz não compilou; seguindo com cores chapadas");
        return;
    }
    rec->loc_luz_pos = GetShaderLocation(rec->luz, "luzPos");
    rec->loc_luz_cor = GetShaderLocation(rec->luz, "luzCor");
    rec->loc_luz_ambiente = GetShaderLocation(rec->luz, "ambiente");
    rec->loc_luz_nevoa = GetShaderLocation(rec->luz, "nevoa");
    rec->loc_luz_camera = GetShaderLocation(rec->luz, "camera");
    rec->loc_luz_modelo = GetShaderLocation(rec->luz, "matModel");
    rec->loc_luz_cone = GetShaderLocation(rec->luz, "luzCone");
    rec->loc_luz_queda = GetShaderLocation(rec->luz, "luzQueda");
    rec->loc_luz_contraluz = GetShaderLocation(rec->luz, "contraluz");
    rec->loc_luz_molhado = GetShaderLocation(rec->luz, "molhado");
    rec->loc_luz_usa_mapas = GetShaderLocation(rec->luz, "usaMapas");
    rec->loc_luz_rugosidade = GetShaderLocation(rec->luz, "rugosidade");
    rec->loc_luz_metalico = GetShaderLocation(rec->luz, "metalico");
    rec->loc_luz_reflexo = GetShaderLocation(rec->luz, "reflexo");
    rec->loc_luz_lanterna = GetShaderLocation(rec->luz, "indiceLanterna");
    rec->loc_luz_direto = GetShaderLocation(rec->luz, "direto");
    rec->loc_luz_id = GetShaderLocation(rec->luz, "luzId");
    rec->loc_luz_triplanar = GetShaderLocation(rec->luz, "triplanar");
    rec->loc_luz_vidro = GetShaderLocation(rec->luz, "vidro");
    rec->loc_luz_recorte = GetShaderLocation(rec->luz, "recorte");
    int cor = UNIDADE_COR;
    SetShaderValue(rec->luz, GetShaderLocation(rec->luz, "mapaCor"), &cor, SHADER_UNIFORM_INT);
    int alcance = UNIDADE_ALCANCE;
    SetShaderValue(rec->luz, GetShaderLocation(rec->luz, "mapaAlcance"), &alcance, SHADER_UNIFORM_INT);
    float exposicao = EXPOSICAO;
    SetShaderValue(rec->luz, GetShaderLocation(rec->luz, "exposicao"), &exposicao, SHADER_UNIFORM_FLOAT);
    rec->loc_luz_agua = GetShaderLocation(rec->luz, "agua");
    rec->loc_luz_tela = GetShaderLocation(rec->luz, "tela");
    // os samplers apontam sempre para as mesmas unidades
    int normal = UNIDADE_NORMAL, orm = UNIDADE_ORM, reflexo = UNIDADE_REFLEXO;
    SetShaderValue(rec->luz, GetShaderLocation(rec->luz, "mapaNormal"), &normal, SHADER_UNIFORM_INT);
    SetShaderValue(rec->luz, GetShaderLocation(rec->luz, "mapaOrm"), &orm, SHADER_UNIFORM_INT);
    SetShaderValue(rec->luz, GetShaderLocation(rec->luz, "mapaReflexo"), &reflexo, SHADER_UNIFORM_INT);
    rec->loc_luz_cela_min = GetShaderLocation(rec->luz, "celaMin");
    rec->loc_luz_cela_max = GetShaderLocation(rec->luz, "celaMax");
    rec->loc_luz_cela_densidade = GetShaderLocation(rec->luz, "celaDensidade");
    rec->loc_luz_cela_cor = GetShaderLocation(rec->luz, "celaCor");
    rec->loc_luz_cela_espalha = GetShaderLocation(rec->luz, "celaEspalha");
    rec->loc_luz_cela_lanterna = GetShaderLocation(rec->luz, "celaEspalhaLanterna");
}

void posfx_inicia(Recursos *rec) {
    cria_alvo(rec, GetScreenWidth(), GetScreenHeight());
    vhs_carrega(rec);
    carrega_luz(rec);
    carrega_tom(rec);
    carrega_emissivo(rec);
}

void posfx_finaliza(Recursos *rec) {
    libera_alvo(rec);
    vhs_descarrega(rec);
    if (rec->luz_ok) UnloadShader(rec->luz);
    if (rec->tom_ok) UnloadShader(rec->tom);
    if (alcance_luz.id != 0) UnloadTexture(alcance_luz);
    alcance_luz = (Texture2D){0};
    if (rec->emissivo_ok) UnloadShader(rec->emissivo);
}

// A névoa da cela: a caixa vem do mapa (nivel.c); densidade e cor em config.h.
static void envia_nevoa_da_cela(const Estado *e) {
    const Recursos *r = &e->rec;
    float densidade = NEVOA_CELA_DENSIDADE, espalha = NEVOA_CELA_ESPALHA,
          lanterna = NEVOA_CELA_ESPALHA_LANTERNA;
    Vector3 cor = {NEVOA_CELA_COR_R, NEVOA_CELA_COR_G, NEVOA_CELA_COR_B};
    SetShaderValue(r->luz, r->loc_luz_cela_min, &e->nivel.cela_min, SHADER_UNIFORM_VEC3);
    SetShaderValue(r->luz, r->loc_luz_cela_max, &e->nivel.cela_max, SHADER_UNIFORM_VEC3);
    SetShaderValue(r->luz, r->loc_luz_cela_densidade, &densidade, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_cela_cor, &cor, SHADER_UNIFORM_VEC3);
    SetShaderValue(r->luz, r->loc_luz_cela_espalha, &espalha, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_cela_lanterna, &lanterna, SHADER_UNIFORM_FLOAT);
}

// O mapa de alcance das luzes (bits por célula) numa textura RGBA8: R = bits 0..7, G = bits 8..15.
static void liga_alcance(const Estado *e) {
    if (alcance_luz.id == 0) {
        Image img = GenImageColor(MAPA_LARGURA, MAPA_ALTURA, BLACK);
        Color *px = (Color *)img.data;
        for (int l = 0; l < MAPA_ALTURA; l++) // padrão MAP: cada célula → os bits em dois canais
            for (int c = 0; c < MAPA_LARGURA; c++) {
                unsigned short b = e->nivel.alcance_luz[l][c];
                px[l * MAPA_LARGURA + c] =
                    (Color){(unsigned char)(b & 0xffu), (unsigned char)(b >> 8), 0, 255};
            }
        alcance_luz = LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(alcance_luz, TEXTURE_FILTER_POINT);
    }
    rlActiveTextureSlot(UNIDADE_ALCANCE);
    rlEnableTexture(alcance_luz.id);
    rlActiveTextureSlot(0);
}

Texture2D posfx_textura_alcance(void) {
    return alcance_luz;
}

void posfx_comeca_luz(const Estado *e, const Vector3 *posicoes, const Vector3 *cores, const Vector4 *cones,
                      const float *quedas, const int *ids, int n, int lanterna, float ambiente) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok) return;
    Vector3 pos[LUZES_SHADER] = {0}, cor[LUZES_SHADER] = {0}, sem_contraluz = {0};
    Vector4 cone[LUZES_SHADER];
    float queda[LUZES_SHADER];
    int id[LUZES_SHADER];
    for (int i = 0; i < LUZES_SHADER; i++) { // padrão MAP: as luzes do quadro → os vetores do shader
        bool tem = i < n;
        id[i] = tem && ids != NULL ? ids[i] : -1;
        pos[i] = tem ? posicoes[i] : (Vector3){0};
        cor[i] = tem ? cores[i] : (Vector3){0};
        cone[i] = tem ? cones[i] : (Vector4){0, -1, 0, -2.0f};
        queda[i] = tem ? quedas[i] : 1.0f;
    }
    // com a névoa volumétrica, a névoa simples fica bem mais fraca (a volumétrica faz o resto)
    float nevoa = NEVOA_DENSIDADE * (qualidade()->volume_passos > 0 && r->hdr.id != 0 ? 0.35f : 1.0f);
    SetShaderValueV(r->luz, r->loc_luz_pos, pos, SHADER_UNIFORM_VEC3, LUZES_SHADER);
    SetShaderValueV(r->luz, r->loc_luz_cor, cor, SHADER_UNIFORM_VEC3, LUZES_SHADER);
    SetShaderValueV(r->luz, r->loc_luz_cone, cone, SHADER_UNIFORM_VEC4, LUZES_SHADER);
    SetShaderValueV(r->luz, r->loc_luz_queda, queda, SHADER_UNIFORM_FLOAT, LUZES_SHADER);
    SetShaderValueV(r->luz, r->loc_luz_id, id, SHADER_UNIFORM_INT, LUZES_SHADER);
    liga_alcance(e);
    SetShaderValue(r->luz, r->loc_luz_contraluz, &sem_contraluz, SHADER_UNIFORM_VEC3);
    float seco = 0.0f;
    Vector2 tela = {(float)r->alvo_largura, (float)r->alvo_altura};
    SetShaderValue(r->luz, r->loc_luz_molhado, &seco, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_reflexo, &seco, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_agua, &seco, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_tela, &tela, SHADER_UNIFORM_VEC2);
    SetShaderValue(r->luz, r->loc_luz_ambiente, &ambiente, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_lanterna, &lanterna, SHADER_UNIFORM_INT);
    float direto = r->hdr.id == 0 ? 1.0f : 0.0f; // sem o alvo HDR, o tone mapping sai no próprio shader
    SetShaderValue(r->luz, r->loc_luz_direto, &direto, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_nevoa, &nevoa, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_camera, &e->camera.position, SHADER_UNIFORM_VEC3);
    SetShaderValueMatrix(r->luz, r->loc_luz_modelo, MatrixIdentity());
    envia_nevoa_da_cela(e);
    posfx_superficie(e, POSFX_RUGOSIDADE_PADRAO, 0.0f);
    BeginShaderMode(r->luz);
}

void posfx_termina_luz(const Estado *e) {
    if (e->rec.luz_ok) EndShaderMode();
}

void posfx_retoma_luz(const Estado *e) {
    if (e->rec.luz_ok) BeginShaderMode(e->rec.luz);
}

void posfx_olho(const Estado *e, Vector3 olho) {
    const Recursos *r = &e->rec;
    if (r->luz_ok) SetShaderValue(r->luz, r->loc_luz_camera, &olho, SHADER_UNIFORM_VEC3);
}

// A geometria imediata (DrawCube...) fica num lote até ser enviada; esvaziar o lote antes de trocar o
// uniforme garante que a contraluz pegue só o que for desenhado depois desta chamada.
// Chame FORA de rlPushMatrix/rlPopMatrix: ao enviar o lote, a raylib manda a transformação atual como
// matModel.
void posfx_contraluz(const Estado *e, Color cor, float intensidade) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok) return;
    rlDrawRenderBatchActive();
    Vector3 v = {cor.r / 255.0f * intensidade, cor.g / 255.0f * intensidade, cor.b / 255.0f * intensidade};
    SetShaderValue(r->luz, r->loc_luz_contraluz, &v, SHADER_UNIFORM_VEC3);
}

// O material da geometria que vem a seguir: liga a normal e o ORM dele nas unidades fixas. Sai o lote
// pendente antes (ele foi montado com o material anterior).
bool posfx_material(const Estado *e, TipoMaterial m) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok || r->material_normal[m].id == 0 || !qualidade()->mapas) return false;
    rlDrawRenderBatchActive();
    rlActiveTextureSlot(UNIDADE_NORMAL);
    rlEnableTexture(r->material_normal[m].id);
    rlActiveTextureSlot(UNIDADE_ORM);
    rlEnableTexture(r->material_orm[m].id);
    rlActiveTextureSlot(0);
    float sim = 1.0f, nao = 0.0f;
    SetShaderValue(r->luz, r->loc_luz_usa_mapas, &sim, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_triplanar, &nao, SHADER_UNIFORM_FLOAT);
    return true;
}

// O material inteiro (cor, normal e ORM) projetado pela posição no mundo, uma repetição a cada `metros`:
// para modelos glTF cuja UV não combina com as texturas do jogo (o armário de metal).
void posfx_material_triplanar(const Estado *e, TipoMaterial m, float metros) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok || r->material_normal[m].id == 0 || !qualidade()->mapas) return;
    posfx_material(e, m);
    rlActiveTextureSlot(UNIDADE_COR);
    rlEnableTexture(r->material[m].id);
    rlActiveTextureSlot(0);
    SetShaderValue(r->luz, r->loc_luz_triplanar, &metros, SHADER_UNIFORM_FLOAT);
}

// O vidro (depois dos emissivos, fora do shader de luz): volta ao shader de luz no modo vidro, sem escrever
// profundidade (a névoa da cela e os passes de tela continuam vendo o que está atrás). false = sem o shader.
bool posfx_comeca_vidro(const Estado *e) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok || r->hdr.id == 0) return false;
    posfx_retoma_luz(e);
    posfx_superficie(e, 0.03f, 0.0f);
    float sim = 1.0f;
    SetShaderValue(r->luz, r->loc_luz_vidro, &sim, SHADER_UNIFORM_FLOAT);
    rlDisableDepthMask();
    return true;
}

void posfx_termina_vidro(const Estado *e) {
    const Recursos *r = &e->rec;
    rlDrawRenderBatchActive();
    float nao = 0.0f;
    SetShaderValue(r->luz, r->loc_luz_vidro, &nao, SHADER_UNIFORM_FLOAT);
    rlEnableDepthMask();
    posfx_termina_luz(e);
}

// Sem mapas: a superfície inteira com a mesma rugosidade e o mesmo metal (modelos, decalques, caixas soltas).
void posfx_superficie(const Estado *e, float rugosidade, float metal) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok) return;
    rlDrawRenderBatchActive();
    float nao = 0.0f;
    SetShaderValue(r->luz, r->loc_luz_usa_mapas, &nao, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_triplanar, &nao, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_rugosidade, &rugosidade, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_metalico, &metal, SHADER_UNIFORM_FLOAT);
}

// Luzes acesas (fora do shader de luz): o que vier a seguir brilha `intensidade` vezes a cor (HDR). Sem o
// shader emissivo, a cor sai como está. Envia o lote antes de trocar a intensidade.
void posfx_emissivo(const Estado *e, float intensidade) {
    const Recursos *r = &e->rec;
    if (!r->emissivo_ok || r->hdr.id == 0) return;
    rlDrawRenderBatchActive();
    SetShaderValue(r->emissivo, r->loc_emissivo_intensidade, &intensidade, SHADER_UNIFORM_FLOAT);
}

void posfx_comeca_emissivo(const Estado *e) {
    if (e->rec.emissivo_ok && e->rec.hdr.id != 0) BeginShaderMode(e->rec.emissivo);
}

void posfx_termina_emissivo(const Estado *e) {
    if (e->rec.emissivo_ok && e->rec.hdr.id != 0) EndShaderMode();
}

// Saída direta para um alvo LDR (o rosto do susto): o tone mapping no próprio shader de luz.
void posfx_saida_direta(const Estado *e) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok) return;
    rlDrawRenderBatchActive();
    float sim = 1.0f;
    SetShaderValue(r->luz, r->loc_luz_direto, &sim, SHADER_UNIFORM_FLOAT);
}

// O chão: liga a água (manchas e rejunte) e o reflexo planar no que vem a seguir. Sem o alvo espelhado
// (desligado ou sem HDR), só a água.
void posfx_chao(const Estado *e, bool liga) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok) return;
    rlDrawRenderBatchActive();
    float agua = liga ? AGUA_NO_CHAO : 0.0f, reflexo = liga && r->reflexo.id != 0 ? 1.0f : 0.0f;
    SetShaderValue(r->luz, r->loc_luz_agua, &agua, SHADER_UNIFORM_FLOAT);
    SetShaderValue(r->luz, r->loc_luz_reflexo, &reflexo, SHADER_UNIFORM_FLOAT);
}

// O passe espelhado: fecha a cena HDR (nada foi desenhado nela ainda) e abre o alvo do reflexo.
bool posfx_comeca_reflexo(const Estado *e) {
    const Recursos *r = &e->rec;
    if (r->reflexo.id == 0 || !r->luz_ok) return false;
    EndTextureMode();
    // a textura não pode ser lida enquanto é o alvo (o driver para tudo para resolver)
    rlActiveTextureSlot(UNIDADE_REFLEXO);
    rlEnableTexture(0);
    rlActiveTextureSlot(0);
    BeginTextureMode(r->reflexo);
    ClearBackground(BLACK);
    return true;
}

// Fecha o reflexo, refaz os mipmaps (o borrado), deixa ele ligado na unidade fixa e volta para a cena HDR.
void posfx_termina_reflexo(const Estado *e) {
    const Recursos *r = &e->rec;
    EndTextureMode();
    int mips = 1;
    rlGenTextureMipmaps(r->reflexo.texture.id, r->reflexo.texture.width, r->reflexo.texture.height,
                        r->reflexo.texture.format, &mips);
    rlActiveTextureSlot(UNIDADE_REFLEXO);
    rlEnableTexture(r->reflexo.texture.id);
    rlActiveTextureSlot(0);
    BeginTextureMode(r->hdr);
}

// Mesmo cuidado da contraluz: o lote pendente sai antes, com o brilho antigo.
void posfx_molhado(const Estado *e, float brilho) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok) return;
    rlDrawRenderBatchActive();
    SetShaderValue(r->luz, r->loc_luz_molhado, &brilho, SHADER_UNIFORM_FLOAT);
}

void posfx_nevoa_cela(const Estado *e, float densidade) {
    const Recursos *r = &e->rec;
    if (!r->luz_ok) return;
    rlDrawRenderBatchActive();
    SetShaderValue(r->luz, r->loc_luz_cela_densidade, &densidade, SHADER_UNIFORM_FLOAT);
}

// Refaz os alvos quando a janela muda de tamanho ou o preset de qualidade muda (F7). O tamanho esperado sai
// da mesma conta de cria_alvo: se as duas contas divergirem, os alvos seriam refeitos a cada quadro.
void posfx_atualiza(Estado *e, float dt) {
    (void)dt;
    static NivelQualidade nivel = QUALIDADE_TOTAL;
#if TECLAS_DEBUG
    if (e->in.f7 && !e->modo_feira) { // F7: o próximo preset (escolhido à mão: sai do automático)
        qualidade_define_automatica(false);
        qualidade_escolhe((NivelQualidade)((qualidade()->nivel + 1) % QUALIDADE_TOTAL));
    }
#endif
    int w, h;
    tamanho_alvo(GetScreenWidth(), GetScreenHeight(), &w, &h);
    bool mudou = nivel != QUALIDADE_TOTAL && nivel != qualidade()->nivel;
    nivel = qualidade()->nivel;
    if (mudou) TraceLog(LOG_INFO, "PRECURSOR: qualidade %s", qualidade_nome(nivel));
    if (mudou || w != e->rec.alvo_largura || h != e->rec.alvo_altura) {
        libera_alvo(&e->rec);
        cria_alvo(&e->rec, GetScreenWidth(), GetScreenHeight());
        efeitos_redimensiona(&e->rec);
    }
}

// A cena 3D vai para o alvo HDR (sem ele, direto para o quadro LDR, como antes).
void posfx_inicia_cena(const Estado *e) {
    BeginTextureMode(e->rec.hdr.id != 0 ? e->rec.hdr : e->rec.alvo);
}

// Fecha a cena HDR e a passa para o quadro LDR com o tone mapping. Depois daqui, o que for desenhado (ripas
// do armário, o susto, os escurecimentos) cai direto no quadro final, sem tone mapping.
void posfx_resolve(const Estado *e) {
    const Recursos *r = &e->rec;
    if (r->hdr.id == 0) return;
    if (efeitos_compoe(e)) return; // os passes de tela e a composição (AO, névoa, bloom, gradação)
    EndTextureMode();
    BeginTextureMode(r->alvo);
    ClearBackground(BLACK);
    float exposicao = EXPOSICAO;
    if (r->tom_ok) {
        SetShaderValue(r->tom, r->loc_tom_exposicao, &exposicao, SHADER_UNIFORM_FLOAT);
        BeginShaderMode(r->tom);
    }
    Rectangle origem = {0, 0, (float)r->hdr.texture.width, -(float)r->hdr.texture.height};
    DrawTexturePro(r->hdr.texture, origem, (Rectangle){0, 0, (float)r->alvo_largura, (float)r->alvo_altura},
                   (Vector2){0, 0}, 0.0f, WHITE);
    if (r->tom_ok) EndShaderMode();
}

void posfx_termina_cena(const Estado *e) {
    (void)e;
    EndTextureMode();
}

void posfx_desenha(const Estado *e) {
    const Recursos *r = &e->rec;
    Texture2D quadro = efeitos_antisserrilha(e); // sem os degraus das bordas (o alvo não tem MSAA)
    // A textura do render target fica de cabeça para baixo: altura negativa desvira.
    Rectangle origem = {0, 0, (float)r->alvo.texture.width, -(float)r->alvo.texture.height};
    Rectangle destino = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
    bool amplia =
        r->alvo_vhs.id != 0 && (GetScreenWidth() > r->alvo_largura || GetScreenHeight() > r->alvo_altura);
    // Com a cena menor que a janela, o VHS roda no tamanho da cena e só o resultado é ampliado: o filtro já
    // conta em pixels da cena (o grão, as linhas e a aberração usam `resolucao` = o alvo), e rodá-lo em cada
    // pixel de uma janela grande custava ~3 ms em tela cheia (3360 × 2100) para quase o mesmo desenho.
    if (amplia && vhs_comeca(e)) {
        BeginTextureMode(r->alvo_vhs);
        Rectangle cena = {0, 0, (float)r->alvo_largura, (float)r->alvo_altura};
        DrawTexturePro(quadro, origem, cena, (Vector2){0, 0}, 0.0f, WHITE);
        vhs_termina(e);
        EndTextureMode();
        DrawTexturePro(r->alvo_vhs.texture, origem, destino, (Vector2){0, 0}, 0.0f, WHITE);
        return;
    }
    bool com_vhs = vhs_comeca(e);
    DrawTexturePro(quadro, origem, destino, (Vector2){0, 0}, 0.0f, WHITE);
    if (com_vhs) vhs_termina(e);
}
