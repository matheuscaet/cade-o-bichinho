// =====================================================================
//  Cadê o Bichinho? Jogo de toque para crianças pequenas (1 a 3 anos)
//  Toda a lógica e o desenho ficam aqui, sem depender do hardware.
// =====================================================================
#include "jogo.h"
#include <math.h>
#include <string.h>

namespace {

constexpr int W = 320, H = 240;
constexpr float PI_F = 3.14159265f;

// ------------------------------- cores ------------------------------
constexpr uint32_t C_FUNDO = 0xFFF4D6;     // creme
constexpr uint32_t C_CEU = 0xBFE7FF;
constexpr uint32_t C_GRAMA = 0x8BD46A;
constexpr uint32_t C_GRAMA2 = 0x74C057;
constexpr uint32_t C_TEXTO = 0x4A3B5C;
constexpr uint32_t C_SOMBRA = 0xE2D3B0;
constexpr uint32_t C_OURO = 0xFFF0A0;
constexpr uint32_t C_NOITE = 0x1C2350;
constexpr uint32_t CARTOES[] = {0xFFD6E0, 0xD6ECFF, 0xDFF7D0, 0xFFE9B0, 0xEADCFF, 0xFFE0C2};
constexpr uint32_t CORES_FESTA[] = {0xFFD23F, 0xFF6B9A, 0x5BC0EB, 0x9BE564, 0xFF9F1C, 0xC77DFF};

const lgfx::IFont* const FONTE_PEQ = &fonts::FreeSansBold9pt7b;
const lgfx::IFont* const FONTE_MED = &fonts::FreeSansBold12pt7b;

Jogo* g_jogo = nullptr;
LovyanGFX* tela = nullptr;
Plataforma* P = nullptr;
LGFX_Sprite* faixa = nullptr;
int faixaH = 0;
Config cfg;
uint32_t agora = 0;

int limitar(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

float easeOutBack(float k) {
  const float c1 = 1.70158f, c3 = c1 + 1;
  float x = k - 1;
  return 1 + c3 * x * x * x + c1 * x * x;
}
int aleat(int n) { return n <= 1 ? 0 : (int)(P->aleatorio() % (uint32_t)n); }
float aleatf(float a, float b) { return a + (b - a) * (P->aleatorio() % 10000) / 10000.0f; }

// ------------------------- pincel por faixa -------------------------
// A tela é desenhada em faixas horizontais (economiza RAM). Todas as
// coordenadas são de tela; o pincel desconta o deslocamento da faixa.
struct Pincel {
  LGFX_Sprite* s;
  int oy;
  bool ve(int y0, int y1) const { return y1 >= oy && y0 < oy + s->height(); }
  void rect(int x, int y, int w, int h, uint32_t c) { if (ve(y, y + h)) s->fillRect(x, y - oy, w, h, c); }
  void rrect(int x, int y, int w, int h, int r, uint32_t c) { if (ve(y, y + h)) s->fillRoundRect(x, y - oy, w, h, r, c); }
  void circ(int x, int y, int r, uint32_t c) { if (ve(y - r, y + r)) s->fillCircle(x, y - oy, r, c); }
  void anel(int x, int y, int r0, int r1, float a0, float a1, uint32_t c) {
    if (ve(y - r1, y + r1)) s->fillArc(x, y - oy, r0, r1, a0, a1, c);
  }
  void tri(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t c) {
    s->fillTriangle(x0, y0 - oy, x1, y1 - oy, x2, y2 - oy, c);
  }
  void linha(int x0, int y0, int x1, int y1, float r, uint32_t c) { s->drawWideLine(x0, y0 - oy, x1, y1 - oy, r, c); }
  void estrela(float x, float y, float r, float ang, uint32_t c) {
    if (!ve(y - r, y + r)) return;
    float px[10], py[10];
    for (int i = 0; i < 10; i++) {
      float a = ang + i * PI_F / 5 - PI_F / 2;
      float rr = (i & 1) ? r * 0.45f : r;
      px[i] = x + cosf(a) * rr;
      py[i] = y + sinf(a) * rr;
    }
    for (int i = 0; i < 10; i++) {
      int j = (i + 1) % 10;
      tri((int)x, (int)y, (int)px[i], (int)py[i], (int)px[j], (int)py[j], c);
    }
  }
};

// Texto em português: as fontes só têm ASCII, então os acentos são desenhados à mão
void texto(Pincel& p, const char* utf8, int cx, int cy, const lgfx::IFont* fonte, float tam, uint32_t cor) {
  char base[64];
  uint8_t acento[64];
  int n = 0;
  for (const uint8_t* s = (const uint8_t*)utf8; *s && n < 63;) {
    uint32_t c = *s++;
    if (c >= 0xC0 && *s) c = ((c & 0x1F) << 6) | (*s++ & 0x3F);
    char b = (char)c;
    uint8_t a = 0;
    switch (c) {
      case 0xE1: b = 'a'; a = 1; break; case 0xE9: b = 'e'; a = 1; break;
      case 0xED: b = 'i'; a = 1; break; case 0xF3: b = 'o'; a = 1; break;
      case 0xFA: b = 'u'; a = 1; break; case 0xE3: b = 'a'; a = 2; break;
      case 0xF5: b = 'o'; a = 2; break; case 0xE2: b = 'a'; a = 3; break;
      case 0xEA: b = 'e'; a = 3; break; case 0xF4: b = 'o'; a = 3; break;
      case 0xE7: b = 'c'; a = 4; break; case 0xE0: b = 'a'; a = 5; break;
      case 0xC1: b = 'A'; a = 1; break; case 0xC9: b = 'E'; a = 1; break;
      case 0xC3: b = 'A'; a = 2; break; case 0xCA: b = 'E'; a = 3; break;
      case 0xC7: b = 'C'; a = 4; break; case 0xD3: b = 'O'; a = 1; break;
      default: if (c > 127) b = '?';
    }
    base[n] = b;
    acento[n] = a;
    n++;
  }
  base[n] = 0;
  auto* s = p.s;
  s->setFont(fonte);
  s->setTextSize(tam);
  s->setTextColor(cor);
  s->setTextDatum(textdatum_t::top_left);
  int w = s->textWidth(base);
  int h = s->fontHeight();
  int x0 = cx - w / 2, y0 = cy - h / 2;
  if (!p.ve(y0 - 6, y0 + h + 6)) return;
  s->drawString(base, x0, y0 - p.oy);
  char tmp[64];
  for (int i = 0; i < n; i++) {
    if (!acento[i]) continue;
    memcpy(tmp, base, i);
    tmp[i] = 0;
    int px = x0 + s->textWidth(tmp);
    char um[2] = {base[i], 0};
    int cw = s->textWidth(um);
    float ax = px + cw * 0.5f;
    bool mai = base[i] >= 'A' && base[i] <= 'Z';
    float ay = y0 + h * (mai ? 0.0f : 0.15f);
    float aw = cw * 0.36f + 1, ah = h * 0.11f + 1, r = tam * (fonte == FONTE_PEQ ? 0.9f : 1.2f);
    switch (acento[i]) {
      case 1: p.linha(ax - aw * 0.4f, ay + ah, ax + aw * 0.6f, ay - ah * 0.6f, r, cor); break;
      case 5: p.linha(ax + aw * 0.4f, ay + ah, ax - aw * 0.6f, ay - ah * 0.6f, r, cor); break;
      case 3:
        p.linha(ax - aw, ay + ah, ax, ay - ah * 0.6f, r, cor);
        p.linha(ax, ay - ah * 0.6f, ax + aw, ay + ah, r, cor);
        break;
      case 2:
        p.linha(ax - aw, ay + ah * 0.6f, ax - aw * 0.35f, ay - ah * 0.4f, r, cor);
        p.linha(ax - aw * 0.35f, ay - ah * 0.4f, ax + aw * 0.35f, ay + ah * 0.4f, r, cor);
        p.linha(ax + aw * 0.35f, ay + ah * 0.4f, ax + aw, ay - ah * 0.6f, r, cor);
        break;
      case 4: {
        float by = y0 + h * 0.80f;
        p.linha(ax, by, ax + aw * 0.3f, by + ah * 1.2f, r, cor);
        p.linha(ax + aw * 0.3f, by + ah * 1.2f, ax - aw * 0.5f, by + ah * 2.2f, r, cor);
        break;
      }
    }
  }
}

// --------------------------- cache de imagens ------------------------
// Cada imagem é decodificada do PNG uma vez para um sprite 16 bits, já
// pintada sobre a cor de fundo onde vai aparecer (sem bordas serrilhadas).
struct Cache {
  LGFX_Sprite spr;
  int img = -1, tam = 0;
  uint32_t fundo = 0;
  uint32_t uso = 0;
};
constexpr int NUM_CACHE = 8;
Cache cache[NUM_CACHE];

// Cada sprite da LovyanGFX guarda o seu próprio decodificador de PNG (~43 KB)
// depois de usar drawPng. Com várias imagens no cache isso esgota a memória do
// ESP32 e as próximas imagens saem vazias. Por isso liberamos logo depois.
// (Versões antigas da biblioteca não têm releasePngMemory e já liberam sozinhas.)
template <class T>
auto liberarPng(T& s, int) -> decltype(s.releasePngMemory(), void()) { s.releasePngMemory(); }
template <class T>
void liberarPng(T&, long) {}

bool decodificar(Cache& c, Img img, int tam, uint32_t fundo) {
  c.spr.deleteSprite();
  c.img = -1;
  c.spr.setColorDepth(16);
  if (!c.spr.createSprite(tam, tam)) return false;
  c.spr.fillScreen(fundo);
  const Recurso& r = IMAGENS[img];
  bool ok = c.spr.drawPng(r.dados, r.tamanho, 0, 0, 0, 0, 0, 0, tam / 120.0f, tam / 120.0f);
  liberarPng(c.spr, 0);
  if (!ok) {
    c.spr.deleteSprite();
    return false;
  }
  c.img = img;
  c.tam = tam;
  c.fundo = fundo;
  c.uso = agora;
  return true;
}

LGFX_Sprite* imagem(Img img, int tam, uint32_t fundo) {
  for (auto& c : cache)
    if (c.img == img && c.tam == tam && c.fundo == fundo) {
      c.uso = agora;
      return &c.spr;
    }
  // usa um espaço livre ou o menos usado recentemente
  Cache* alvo = &cache[0];
  for (auto& c : cache) {
    if (c.img < 0) { alvo = &c; break; }
    if (c.uso < alvo->uso) alvo = &c;
  }
  if (decodificar(*alvo, img, tam, fundo)) return &alvo->spr;
  // Sem memória: descarta as imagens que não estão na tela agora e tenta de novo
  for (auto& c : cache)
    if (&c != alvo && c.uso != agora) {
      c.spr.deleteSprite();
      c.img = -1;
    }
  if (decodificar(*alvo, img, tam, fundo)) return &alvo->spr;
  return nullptr;
}

void limparCache() {
  for (auto& c : cache) {
    c.spr.deleteSprite();
    c.img = -1;
  }
}

void desenharImagem(Pincel& p, Img img, int tam, uint32_t fundo, float x, float y, float zoom, float ang) {
  float meio = tam * zoom * 0.75f;
  if (!p.ve((int)(y - meio), (int)(y + meio))) return;
  LGFX_Sprite* s = imagem(img, tam, fundo);
  if (!s) return;
  if (fabsf(zoom - 1) < 0.01f && fabsf(ang) < 0.5f)
    s->pushSprite(p.s, (int)(x - tam / 2), (int)(y - tam / 2) - p.oy, fundo);
  else if (zoom < 1)
    s->pushRotateZoomWithAA(p.s, x, y - p.oy, ang, zoom, zoom, fundo);
  else
    s->pushRotateZoom(p.s, x, y - p.oy, ang, zoom, zoom, fundo);
}

// ------------------------------- atores ------------------------------
enum Anim : uint8_t { A_NADA, A_ENTRA, A_PULO, A_NAO, A_DICA, A_FESTA, A_SAI, A_SOME };
enum TipoAtor : uint8_t { T_BICHO, T_LETRA, T_ICONE };

struct Ator {
  bool ativo = false;
  TipoAtor tipo = T_BICHO;
  int valor = 0;       // índice do bicho ou da letra
  Img img = IMG_LEAO;
  float x = 0, y = 0;  // centro
  int tam = 120;       // lado da imagem em px
  float escala = 1;    // escala extra (jogo grande/pequeno)
  int cw = 0, ch = 0;  // cartão (0 = sem cartão)
  uint32_t corCartao = 0xFFFFFF;
  uint32_t fundoImg = 0xFFFFFF;  // cor sob a imagem
  Anim anim = A_NADA;
  uint32_t t0 = 0;
  uint32_t atraso = 0;  // começa a animação de entrada depois de X ms
  bool mostrarBicho = false;  // letra: mostra o bicho embaixo depois do acerto
  uint32_t tBicho = 0;
  int extra = 0;  // ícones do menu: 1 = nota musical, 2 = elefante pequeno, 3 = letra A
  bool coberto = false;  // esconde-esconde: arbusto na frente
  uint32_t tDescobre = 0;
};
constexpr int MAX_ATORES = 6;
Ator atores[MAX_ATORES];
int numAtores = 0;

void anima(Ator& a, Anim an) {
  a.anim = an;
  a.t0 = agora;
  a.atraso = 0;
}

float duracao(Anim a) {
  switch (a) {
    case A_ENTRA: return 0.45f;
    case A_PULO: return 0.6f;
    case A_NAO: return 0.6f;
    case A_DICA: return 2.4f;
    case A_FESTA: return 2.4f;
    case A_SAI: return 0.35f;
    default: return 0;
  }
}

// calcula deslocamento / zoom / rotação da animação atual
void avaliar(const Ator& a, float& dx, float& dy, float& zoom, float& ang) {
  dx = dy = ang = 0;
  zoom = 1;
  float t = (int32_t)(agora - a.t0 - a.atraso) / 1000.0f;
  if (a.anim == A_SOME) { zoom = 0; return; }
  if (a.anim == A_ENTRA && t < 0) { zoom = 0; return; }
  if (t < 0) { zoom = 1 + 0.025f * sinf(agora / 450.0f + a.x * 0.05f); return; }
  float d = duracao(a.anim);
  float k = d > 0 ? t / d : 1;
  if (k >= 1 || a.anim == A_NADA) {
    if (a.anim == A_SAI) { zoom = 0; return; }
    // "respirando" bem de leve, para parecer vivo
    zoom = 1 + 0.025f * sinf(agora / 450.0f + a.x * 0.05f);
    return;
  }
  switch (a.anim) {
    case A_ENTRA: zoom = easeOutBack(k); break;
    case A_PULO:
      dy = -sinf(PI_F * k) * 24;
      zoom = 1 + 0.08f * sinf(PI_F * k);
      break;
    case A_NAO: ang = sinf(t * 30) * 14 * (1 - k); break;
    case A_DICA:
      dy = -fabsf(sinf(t * 6)) * 8;
      zoom = 1 + 0.10f * fabsf(sinf(t * 6));
      break;
    case A_FESTA:
      zoom = 1 + 0.22f * fminf(1, t / 0.25f);
      dy = -fabsf(sinf(t * 7)) * 14 * (1 - k);
      ang = sinf(t * 9) * 10 * (1 - k);
      break;
    case A_SAI: zoom = 1 - k; break;
    default: break;
  }
}

bool emAnimacao(const Ator& a) {
  float t = (int32_t)(agora - a.t0 - a.atraso) / 1000.0f;
  return a.anim != A_NADA && a.anim != A_SOME && t < duracao(a.anim);
}

bool dentro(const Ator& a, int x, int y) {
  int hw = (a.cw ? a.cw : (int)(a.tam * a.escala)) / 2 + 6;
  int hh = (a.ch ? a.ch : (int)(a.tam * a.escala)) / 2 + 6;
  return x >= a.x - hw && x <= a.x + hw && y >= a.y - hh && y <= a.y + hh;
}

void desenharNota(Pincel& p, float x, float y, uint32_t c) {
  p.circ((int)x, (int)y, 7, c);
  p.rect((int)x + 4, (int)y - 26, 4, 26, c);
  p.tri((int)x + 8, (int)y - 26, (int)x + 20, (int)y - 18, (int)x + 8, (int)y - 14, c);
}

void desenharAtor(Pincel& p, Ator& a) {
  if (!a.ativo) return;
  float dx, dy, zoom, ang;
  avaliar(a, dx, dy, zoom, ang);
  bool festa = a.anim == A_FESTA && emAnimacao(a);

  if (a.cw) {  // cartão
    float cz = (a.anim == A_ENTRA || a.anim == A_SAI || a.anim == A_SOME) ? zoom : 1;
    if (cz > 0.05f) {
      int w = (int)(a.cw * cz), h = (int)(a.ch * cz);
      int x0 = (int)a.x - w / 2, y0 = (int)a.y - h / 2;
      p.rrect(x0 + 3, y0 + 5, w, h, 18, C_SOMBRA);
      p.rrect(x0, y0, w, h, 18, festa ? C_OURO : a.corCartao);
    }
    if (a.anim == A_ENTRA || a.anim == A_SAI) zoom = fmaxf(0, zoom);
  }
  float x = a.x + dx, y = a.y + dy;
  uint32_t fundo = festa ? C_OURO : a.fundoImg;

  if (zoom > 0.05f) switch (a.tipo) {
    case T_LETRA: {
      // letra (imagem gerada com a fonte DejaVu Sans Bold) e, depois do acerto, o bichinho
      float yl = a.mostrarBicho ? y - a.ch * 0.2f : y;
      float tz = a.mostrarBicho ? 0.62f : 1.0f;
      desenharImagem(p, LETRAS[a.valor].img, a.tam, fundo, x, yl, zoom * tz, ang);
      if (a.mostrarBicho) {
        float tb = (agora - a.tBicho) / 1000.0f;
        float zb = tb < 0.45f ? easeOutBack(tb / 0.45f) : 1;
        int b = LETRAS[a.valor].bicho;
        int tam = a.cw > 120 ? 84 : 64;
        desenharImagem(p, BICHOS[b].img, tam, fundo, x, y + a.ch * 0.22f, zb, 0);
      }
      break;
    }
    default: {
      desenharImagem(p, a.img, a.tam, fundo, x, y, zoom * a.escala, ang);
      if (a.extra == 1) desenharNota(p, x + a.tam * 0.38f, y - a.tam * 0.12f, 0x6A4C93);
      if (a.extra == 2) desenharImagem(p, a.img, a.tam, fundo, x + a.tam * 0.42f, y + a.tam * 0.22f, zoom * 0.45f, 0);
      break;
    }
  }

  // arbusto do esconde-esconde
  if (a.coberto || (a.tDescobre && agora - a.tDescobre < 500)) {
    float k = a.coberto ? 0 : (agora - a.tDescobre) / 500.0f;
    float bz = (a.coberto && a.anim == A_ENTRA) ? zoom : 1;
    float sh = a.coberto && a.anim == A_NAO ? sinf(agora / 30.0f) * 4 : 0;
    if (bz > 0.05f) desenharImagem(p, IMG_ARBUSTO, 104, C_GRAMA, a.x + sh, a.y + 4 + k * 140, bz, 0);
  }
}

// ----------------------------- partículas ----------------------------
struct Part {
  float x, y, vx, vy, vida, max, ang, va, r;
  uint32_t cor;
};
constexpr int MAX_PART = 40;
Part parts[MAX_PART];

void explodir(float x, float y, int n, float forca = 1) {
  for (auto& q : parts) {
    if (n <= 0) break;
    if (q.vida > 0) continue;
    float a = aleatf(0, 2 * PI_F), v = aleatf(60, 190) * forca;
    q = {x, y, cosf(a) * v, sinf(a) * v - 60, 0, aleatf(0.7f, 1.3f), aleatf(0, 6), aleatf(-8, 8), aleatf(5, 10),
         CORES_FESTA[aleat(6)]};
    q.vida = q.max;
    n--;
  }
}

void atualizarParticulas(float dt) {
  for (auto& q : parts) {
    if (q.vida <= 0) continue;
    q.vida -= dt;
    q.x += q.vx * dt;
    q.y += q.vy * dt;
    q.vy += 220 * dt;
    q.vx *= 0.98f;
    q.ang += q.va * dt;
  }
}

void desenharParticulas(Pincel& p) {
  for (auto& q : parts)
    if (q.vida > 0) p.estrela(q.x, q.y, q.r * fminf(1, q.vida / (q.max * 0.4f)), q.ang, q.cor);
}

bool temParticulas() {
  for (auto& q : parts)
    if (q.vida > 0) return true;
  return false;
}

// --------------------------------- som -------------------------------
Som fila[12];
int nfila = 0;
uint32_t tUltimaFala = 0;
void falar(std::initializer_list<int> sons) {
  nfila = 0;
  for (int s : sons)
    if (s != SOM_NENHUM && nfila < 12) fila[nfila++] = (Som)s;
  P->falar(fila, nfila);
  tUltimaFala = agora;
}
Som elogio() {
  static const Som e[] = {SOM_ISSO, SOM_MUITO_BEM, SOM_PARABENS, SOM_OBA};
  return e[aleat(4)];
}
Som cadeArtigo(int b) { return BICHOS[b].feminino ? SOM_CADE_A : SOM_CADE_O; }
Som esseArtigo(int b) { return BICHOS[b].feminino ? SOM_ESSA_E_A : SOM_ESSE_E_O; }
Som eArtigo(int b) { return BICHOS[b].feminino ? SOM_E_A : SOM_E_O; }

// ------------------------------ toque --------------------------------
struct Toque {
  bool pressionado = false;
  bool comecou = false;  // começou neste quadro
  int x = 0, y = 0;
  uint32_t desde = 0;
  int contaOn = 0, contaOff = 0;
  uint32_t ultimoInicio = 0;
  uint32_t ultimoToque = 0;
} toque;

bool modoCalibrar = false;
int brutoX = 0, brutoY = 0;

void lerToque() {
  static const int limiar[] = {700, 450, 300, 180, 100};
  int rx = 0, ry = 0;
  int z = P->toqueBruto(rx, ry);
  int lim = modoCalibrar ? 300 : limiar[limitar(cfg.sensibilidade, 1, 5) - 1];
  bool on = z > lim;
  toque.comecou = false;
  if (on) {
    toque.contaOff = 0;
    // posição suavizada
    float sx = cfg.cal[0] * rx + cfg.cal[1] * ry + cfg.cal[2];
    float sy = cfg.cal[3] * rx + cfg.cal[4] * ry + cfg.cal[5];
    int ix = limitar((int)sx, 0, W - 1), iy = limitar((int)sy, 0, H - 1);
    if (toque.contaOn == 0) {
      toque.x = ix; toque.y = iy; brutoX = rx; brutoY = ry;
    } else {
      toque.x = (toque.x * 2 + ix) / 3; toque.y = (toque.y * 2 + iy) / 3;
      brutoX = (brutoX * 3 + rx) / 4; brutoY = (brutoY * 3 + ry) / 4;
    }
    toque.contaOn++;
    // precisa de 2 leituras seguidas para valer (filtra ruído)
    if (!toque.pressionado && toque.contaOn >= 2) {
      toque.pressionado = true;
      toque.desde = agora;
      if (agora - toque.ultimoInicio > 250) {
        toque.comecou = true;
        toque.ultimoInicio = agora;
      }
    }
    toque.ultimoToque = agora;
  } else {
    toque.contaOn = 0;
    if (toque.pressionado && ++toque.contaOff >= 3) toque.pressionado = false;
  }
}

// =============================== estados ===============================
enum Estado { E_OLA, E_MENU, E_JOGO, E_PAIS, E_CALIBRAR, E_DORMIR };
enum Modo { M_LIVRE, M_CADE, M_SOM, M_ESCONDE, M_LETRA, M_TAMANHO, NUM_MODOS };
Estado estado = E_OLA;
Modo modo = M_CADE;
uint32_t tEstado = 0;
uint32_t tempoJogo = 0;  // ms jogados desde o último descanso
bool telaApagada = false;
bool escurecida = false;
uint32_t ultimoQuadro = 0;

struct Rodada {
  int n = 2;
  int alvo = 0;        // índice do ator certo
  int valorAlvo = -1;  // para não repetir
  bool resolvida = false;
  bool perguntou = false;
  uint32_t tProxima = 0;
  int erros = 0;
  int seguidos = 0;  // acertos de primeira seguidos
  bool grande = true;
  int toquesLivre = 0;
} rod;

void mudarEstado(Estado e) {
  estado = e;
  tEstado = agora;
  for (auto& a : atores) a.ativo = false;
  numAtores = 0;
  for (auto& q : parts) q.vida = 0;
}

void aplicarBrilho() {
  static const uint8_t niveis[] = {40, 80, 130, 190, 255};
  P->brilho(niveis[limitar(cfg.brilho, 1, 5) - 1]);
}

// ---------------------------- layout comum ----------------------------
void layoutCartoes(int n, int tamImg) {
  numAtores = n;
  int w = n == 2 ? 148 : 100, h = n == 2 ? 190 : 170;
  int gap = (W - n * w) / (n + 1);
  int cores = aleat(6);
  for (int i = 0; i < n; i++) {
    Ator& a = atores[i];
    a = Ator();
    a.ativo = true;
    a.x = gap + w / 2 + i * (w + gap);
    a.y = 34 + (H - 34) / 2 + 2;
    a.cw = w;
    a.ch = h;
    a.tam = tamImg;
    a.corCartao = a.fundoImg = CARTOES[(cores + i) % 6];
    anima(a, A_ENTRA);
    a.atraso = i * 120;
  }
}

bool temSom(int b) { return BICHOS[b].somBicho != SOM_NENHUM; }

void escolherDistintos(int* out, int n, int total, bool (*ok)(int), int evitarPrimeiro) {
  for (int i = 0; i < n; i++) {
    int v, tent = 0;
    bool repetido;
    do {
      v = aleat(total);
      repetido = (ok && !ok(v)) || (i == 0 && v == evitarPrimeiro && tent < 20);
      for (int j = 0; j < i; j++) repetido |= out[j] == v;
      tent++;
    } while (repetido && tent < 200);
    out[i] = v;
  }
}

int numEscolhas() {
  if (modo == M_TAMANHO) return 2;
  if (cfg.escolhas == 2 || cfg.escolhas == 3) return cfg.escolhas;
  return rod.seguidos >= 4 ? 3 : 2;
}

void falarPergunta() {
  Ator& a = atores[rod.alvo];
  switch (modo) {
    case M_CADE: falar({cadeArtigo(a.valor), BICHOS[a.valor].somNome}); break;
    case M_SOM: falar({SOM_QUEM_FAZ, BICHOS[a.valor].somBicho}); break;
    case M_LETRA: falar({SOM_CADE_LETRA, LETRAS[a.valor].som}); break;
    case M_TAMANHO: falar({rod.grande ? SOM_CADE_GRANDE : SOM_CADE_PEQUENO}); break;
    default: break;
  }
}

void novaRodadaQuiz() {
  rod.resolvida = false;
  rod.perguntou = false;
  rod.erros = 0;
  int n = numEscolhas();
  rod.n = n;
  int valores[3];
  int tam = n == 2 ? 120 : 90;
  layoutCartoes(n, tam);
  rod.alvo = aleat(n);
  switch (modo) {
    case M_CADE: escolherDistintos(valores, n, NUM_BICHOS, nullptr, rod.valorAlvo); break;
    case M_SOM: escolherDistintos(valores, n, NUM_BICHOS, temSom, rod.valorAlvo); break;
    case M_LETRA: escolherDistintos(valores, n, NUM_LETRAS, nullptr, rod.valorAlvo); break;
    case M_TAMANHO: {
      int b = aleat(NUM_BICHOS);
      valores[0] = valores[1] = b;
      rod.grande = aleat(2) == 0;
      break;
    }
    default: break;
  }
  // o primeiro sorteado é o alvo
  if (modo != M_TAMANHO) {
    int tmp = valores[0];
    valores[0] = valores[rod.alvo];
    valores[rod.alvo] = tmp;
  }
  for (int i = 0; i < n; i++) {
    Ator& a = atores[i];
    a.valor = valores[i];
    if (modo == M_LETRA) {
      a.tipo = T_LETRA;
    } else {
      a.tipo = T_BICHO;
      a.img = BICHOS[a.valor].img;
    }
    if (modo == M_TAMANHO) {
      bool eGrande = (i == rod.alvo) == rod.grande;
      a.escala = eGrande ? 1.12f : 0.5f;
    }
  }
  rod.valorAlvo = valores[rod.alvo];
}

void novaRodadaLivre() {
  numAtores = 4;
  int vals[4];
  escolherDistintos(vals, 4, NUM_BICHOS, nullptr, -1);
  int c0 = aleat(6);
  for (int i = 0; i < 4; i++) {
    Ator& a = atores[i];
    a = Ator();
    a.ativo = true;
    a.valor = vals[i];
    a.img = BICHOS[a.valor].img;
    a.x = i % 2 ? 240 : 80;
    a.y = i < 2 ? 86 : 188;
    a.cw = 150;
    a.ch = 96;
    a.tam = 84;
    a.corCartao = a.fundoImg = CARTOES[(c0 + i) % 6];
    anima(a, A_ENTRA);
    a.atraso = i * 100;
  }
  rod.toquesLivre = 0;
}

void novaRodadaEsconde() {
  numAtores = 3;
  int vals[3];
  escolherDistintos(vals, 3, NUM_BICHOS, nullptr, -1);
  for (int i = 0; i < 3; i++) {
    Ator& a = atores[i];
    a = Ator();
    a.ativo = true;
    a.valor = vals[i];
    a.img = BICHOS[a.valor].img;
    a.x = 55 + i * 105;
    a.y = 168;
    a.tam = 90;
    a.fundoImg = C_GRAMA;
    a.coberto = true;
    anima(a, A_ENTRA);
    a.atraso = i * 150;
  }
  rod.resolvida = false;
}

void iniciarModo(Modo m) {
  modo = m;
  mudarEstado(E_JOGO);
  limparCache();
  rod.valorAlvo = -1;
  switch (m) {
    case M_LIVRE: novaRodadaLivre(); break;
    case M_ESCONDE: novaRodadaEsconde(); break;
    default: novaRodadaQuiz(); break;
  }
}

void sairRodada() {
  for (int i = 0; i < numAtores; i++) anima(atores[i], A_SAI);
}

// ------------------------------ menu ----------------------------------
const Som SOM_MODO[NUM_MODOS] = {SOM_JOGO_LIVRE, SOM_JOGO_CADE, SOM_JOGO_SOM, SOM_JOGO_ESCONDE, SOM_JOGO_LETRA,
                                 SOM_JOGO_TAMANHO};
int menuEscolhido = -1;

// "Quem faz esse som?" só funciona com alto-falante. Sem ele, troque para 0
// e o jogo some do menu (os outros 5 mostram a pergunta escrita na tela).
#ifndef JOGO_DE_SOM
#define JOGO_DE_SOM 0
#endif
#if JOGO_DE_SOM
const Modo MODOS_MENU[] = {M_LIVRE, M_CADE, M_SOM, M_ESCONDE, M_LETRA, M_TAMANHO};
#else
const Modo MODOS_MENU[] = {M_LIVRE, M_CADE, M_ESCONDE, M_LETRA, M_TAMANHO};
#endif
constexpr int NUM_MENU = sizeof(MODOS_MENU) / sizeof(MODOS_MENU[0]);

void montarMenu() {
  mudarEstado(E_MENU);
  limparCache();
  numAtores = NUM_MENU;
  const Img icones[NUM_MODOS] = {IMG_BALAO, IMG_LEAO, IMG_VACA, IMG_ARBUSTO, IMG_ABELHA, IMG_ELEFANTE};
  for (int i = 0; i < NUM_MENU; i++) {
    Modo m = MODOS_MENU[i];
    Ator& a = atores[i];
    a = Ator();
    a.ativo = true;
    a.tipo = T_ICONE;
    a.img = icones[m];
    // 3 em cima; embaixo os que sobram, centralizados
    int emBaixo = NUM_MENU - 3;
    a.x = i < 3 ? 56 + i * 104 : 160 - (emBaixo - 1) * 52 + (i - 3) * 104;
    a.y = i < 3 ? 86 : 186;
    a.cw = 96;
    a.ch = 92;
    a.tam = m == M_TAMANHO ? 64 : 72;
    a.corCartao = a.fundoImg = CARTOES[m];
    a.extra = m == M_SOM ? 1 : m == M_TAMANHO ? 2 : 0;
    if (m == M_LETRA) {  // letra A com a abelha
      a.tipo = T_LETRA;
      a.valor = 0;
    }
    if (m == M_TAMANHO && a.x > 250) a.x -= 10;  // na borda direita
    anima(a, A_ENTRA);
    a.atraso = i * 70;
  }
  menuEscolhido = -1;
}

void atualizarMenu() {
  if (menuEscolhido >= 0) {
    if (agora - tEstado > 600 && !P->falando()) iniciarModo(MODOS_MENU[menuEscolhido]);
    return;
  }
  if (!toque.comecou) return;
  for (int i = 0; i < numAtores; i++) {
    if (dentro(atores[i], toque.x, toque.y)) {
      anima(atores[i], A_PULO);
      explodir(atores[i].x, atores[i].y, 10, 0.8f);
      falar({SOM_FX_MENU, SOM_MODO[MODOS_MENU[i]]});
      menuEscolhido = i;
      tEstado = agora;
      return;
    }
  }
  explodir(toque.x, toque.y, 5, 0.6f);
  falar({SOM_FX_POP});
}

// ------------------------------ jogos ----------------------------------
void acertou(Ator& a) {
  rod.resolvida = true;
  if (rod.erros == 0) rod.seguidos++;
  anima(a, A_FESTA);
  explodir(a.x, a.y - 20, 24, 1.2f);
  P->led(false, true, false);
  switch (modo) {
    case M_CADE: falar({SOM_FX_FESTA, elogio(), eArtigo(a.valor), BICHOS[a.valor].somNome, BICHOS[a.valor].somBicho}); break;
    case M_SOM: falar({SOM_FX_FESTA, elogio(), eArtigo(a.valor), BICHOS[a.valor].somNome, BICHOS[a.valor].somBicho}); break;
    case M_LETRA: {
      a.mostrarBicho = true;
      a.tBicho = agora;
      int b = LETRAS[a.valor].bicho;
      falar({SOM_FX_FESTA, elogio(), LETRAS[a.valor].som, SOM_DE, BICHOS[b].somNome});
      break;
    }
    case M_TAMANHO: falar({SOM_FX_FESTA, elogio(), rod.grande ? SOM_E_O_GRANDE : SOM_E_O_PEQUENO}); break;
    default: break;
  }
  rod.tProxima = 0;
}

void errou(Ator& a) {
  rod.erros++;
  if (rod.erros >= 2) rod.seguidos = 0;
  anima(a, A_NAO);
  anima(atores[rod.alvo], A_DICA);
  atores[rod.alvo].atraso = 700;  // dica começa depois do "não"
  Ator& alvo = atores[rod.alvo];
  // diz o nome do que ela tocou (aprende também com o "erro") e pergunta de novo
  switch (modo) {
    case M_CADE:
    case M_SOM:
      if (modo == M_SOM)
        falar({SOM_FX_BOING, esseArtigo(a.valor), BICHOS[a.valor].somNome, SOM_QUEM_FAZ, BICHOS[alvo.valor].somBicho});
      else
        falar({SOM_FX_BOING, esseArtigo(a.valor), BICHOS[a.valor].somNome, cadeArtigo(alvo.valor), BICHOS[alvo.valor].somNome});
      break;
    case M_LETRA: falar({SOM_FX_BOING, LETRAS[a.valor].som, SOM_CADE_LETRA, LETRAS[alvo.valor].som}); break;
    case M_TAMANHO:
      falar({SOM_FX_BOING, rod.grande ? SOM_E_O_PEQUENO : SOM_E_O_GRANDE, rod.grande ? SOM_CADE_GRANDE : SOM_CADE_PEQUENO});
      break;
    default: break;
  }
}

void atualizarQuiz() {
  bool entrando = false;
  for (int i = 0; i < numAtores; i++) entrando |= atores[i].anim == A_ENTRA && emAnimacao(atores[i]);

  if (rod.resolvida) {
    // espera a fala e a festa terminarem; então troca a rodada
    if (!rod.tProxima && !P->falando() && !emAnimacao(atores[rod.alvo])) {
      rod.tProxima = agora + 500;
      P->led(false, false, false);
    }
    if (rod.tProxima && agora > rod.tProxima) {
      if (atores[0].anim != A_SAI) sairRodada();
      else if (!emAnimacao(atores[0])) novaRodadaQuiz();
    }
    return;
  }
  if (!rod.perguntou && !entrando) {
    falarPergunta();
    rod.perguntou = true;
  }
  // dica: se ficou um tempo sem acertar, pergunta de novo e o certo pula
  if (rod.perguntou && !P->falando() && agora - tUltimaFala > 8000) {
    falarPergunta();
    anima(atores[rod.alvo], A_DICA);
  }
  if (!toque.comecou || entrando) return;
  for (int i = 0; i < numAtores; i++) {
    if (!dentro(atores[i], toque.x, toque.y)) continue;
    if (i == rod.alvo) acertou(atores[i]);
    else errou(atores[i]);
    return;
  }
  explodir(toque.x, toque.y, 5, 0.6f);
  falar({SOM_FX_POP});
}

void atualizarLivre() {
  // troca o bichinho depois que o pulo termina
  for (int i = 0; i < numAtores; i++) {
    Ator& a = atores[i];
    if (a.anim == A_SAI && !emAnimacao(a)) {
      int vals[1];
      bool ok;
      do {
        escolherDistintos(vals, 1, NUM_BICHOS, nullptr, -1);
        ok = true;
        for (int j = 0; j < numAtores; j++) ok &= atores[j].valor != vals[0];
      } while (!ok);
      a.valor = vals[0];
      a.img = BICHOS[a.valor].img;
      anima(a, A_ENTRA);
    }
  }
  if (!toque.comecou) return;
  for (int i = 0; i < numAtores; i++) {
    Ator& a = atores[i];
    if (!dentro(a, toque.x, toque.y) || a.anim == A_SAI) continue;
    if (++rod.toquesLivre % 6 == 0 && !P->falando()) {
      anima(a, A_SAI);
      falar({SOM_FX_WHOOSH});
      return;
    }
    anima(a, A_PULO);
    explodir(a.x, a.y - 10, 10, 0.8f);
    falar({BICHOS[a.valor].somNome, BICHOS[a.valor].somBicho != SOM_NENHUM ? BICHOS[a.valor].somBicho : SOM_FX_BRILHO});
    return;
  }
  explodir(toque.x, toque.y, 8, 0.7f);
  falar({SOM_FX_POP});
}

void atualizarEsconde() {
  int cobertos = 0;
  for (int i = 0; i < numAtores; i++) cobertos += atores[i].coberto;
  if (cobertos == 0 && !rod.resolvida && !P->falando()) {
    rod.resolvida = true;
    for (int i = 0; i < numAtores; i++) anima(atores[i], A_FESTA);
    explodir(W / 2, 120, 30, 1.3f);
    falar({SOM_FX_FESTA, SOM_ACHOU_TODOS});
    rod.tProxima = 0;
  }
  if (rod.resolvida) {
    if (!rod.tProxima && !P->falando() && !emAnimacao(atores[0])) rod.tProxima = agora + 400;
    if (rod.tProxima && agora > rod.tProxima) {
      if (atores[0].anim != A_SAI) sairRodada();
      else if (!emAnimacao(atores[0])) novaRodadaEsconde();
    }
    return;
  }
  if (!toque.comecou) return;
  for (int i = 0; i < numAtores; i++) {
    Ator& a = atores[i];
    if (!dentro(a, toque.x, toque.y)) continue;
    if (a.coberto) {
      a.coberto = false;
      a.tDescobre = agora;
      anima(a, A_ENTRA);
      a.atraso = 120;
      explodir(a.x, a.y - 30, 12, 0.9f);
      falar({SOM_FX_WHOOSH, SOM_ACHOU, eArtigo(a.valor), BICHOS[a.valor].somNome, BICHOS[a.valor].somBicho});
    } else {
      anima(a, A_PULO);
      falar({BICHOS[a.valor].somNome, BICHOS[a.valor].somBicho});
    }
    return;
  }
  explodir(toque.x, toque.y, 5, 0.6f);
  falar({SOM_FX_POP});
}

// ---------------------- botões de sair / pais --------------------------
// Casinha (canto superior esquerdo): segurar 1,5 s volta ao menu.
// Canto superior direito: segurar 5 s abre o menu dos pais (ou botão BOOT).
float progressoSegurar = 0;
int cantoSegurando = 0;

void checarCantos() {
  progressoSegurar = 0;
  cantoSegurando = 0;
  if (!toque.pressionado) return;
  float t = (agora - toque.desde) / 1000.0f;
  if (estado == E_JOGO && toque.x < 44 && toque.y < 40) {
    cantoSegurando = 1;
    progressoSegurar = t / 1.5f;
    if (t > 1.5f) {
      falar({SOM_FX_MENU});
      montarMenu();
    }
  } else if (estado != E_PAIS && estado != E_CALIBRAR && toque.x > W - 40 && toque.y < 36) {
    cantoSegurando = 2;
    progressoSegurar = t / 5.0f;
    if (t > 5.0f) mudarEstado(E_PAIS);
  }
}

// ------------------------------ pais -----------------------------------
const char* const ROTULOS[] = {"Volume", "Brilho", "Toque leve", "Escolhas", "Tempo"};

void valorTexto(int i, char* buf) {
  switch (i) {
    case 0: snprintf(buf, 16, "%d", cfg.volume); break;
    case 1: snprintf(buf, 16, "%d", cfg.brilho); break;
    case 2: snprintf(buf, 16, "%d", cfg.sensibilidade); break;
    case 3: snprintf(buf, 16, "%s", cfg.escolhas == 0 ? "auto" : cfg.escolhas == 2 ? "2" : "3"); break;
    case 4:
      if (cfg.limiteMin == 0) snprintf(buf, 16, "livre");
      else snprintf(buf, 16, "%d min", cfg.limiteMin);
      break;
  }
}

void ajustar(int i, int d) {
  static const uint8_t tempos[] = {0, 5, 10, 15, 20, 30, 45, 60};
  switch (i) {
    case 0: cfg.volume = limitar(cfg.volume + d, 0, 10); P->volume(cfg.volume); falar({SOM_FX_POP}); break;
    case 1: cfg.brilho = limitar(cfg.brilho + d, 1, 5); aplicarBrilho(); break;
    case 2: cfg.sensibilidade = limitar(cfg.sensibilidade + d, 1, 5); break;
    case 3: {
      static const uint8_t ops[] = {0, 2, 3};
      int k = cfg.escolhas == 0 ? 0 : cfg.escolhas == 2 ? 1 : 2;
      cfg.escolhas = ops[(k + d + 3) % 3];
      break;
    }
    case 4: {
      int k = 0;
      for (int j = 0; j < 8; j++)
        if (tempos[j] == cfg.limiteMin) k = j;
      cfg.limiteMin = tempos[limitar(k + d, 0, 7)];
      break;
    }
  }
}

void atualizarPais() {
  if (!toque.comecou) return;
  int x = toque.x, y = toque.y;
  for (int i = 0; i < 5; i++) {
    int yy = 40 + i * 32;
    if (y >= yy - 2 && y < yy + 30) {
      if (x >= 170 && x < 210) ajustar(i, -1);
      if (x >= 270 && x < 310) ajustar(i, +1);
    }
  }
  if (y >= 204) {
    if (x < 160) {
      mudarEstado(E_CALIBRAR);
      modoCalibrar = true;
    } else {
      P->salvar(cfg);
      tempoJogo = 0;
      montarMenu();
    }
  }
}

// --------------------------- calibração --------------------------------
const int CAL_X[3] = {30, 290, 30}, CAL_Y[3] = {30, 120, 210};
int calPasso = 0;
float calRX[3], calRY[3];
bool calSegurando = false;

bool resolverAfim(const float* rx, const float* ry, const int* s, float* out) {
  // resolve s = a*rx + b*ry + c para os 3 pontos (regra de Cramer)
  float det = rx[0] * (ry[1] - ry[2]) - ry[0] * (rx[1] - rx[2]) + (rx[1] * ry[2] - rx[2] * ry[1]);
  if (fabsf(det) < 1) return false;
  out[0] = (s[0] * (ry[1] - ry[2]) - ry[0] * (s[1] - s[2]) + (s[1] * ry[2] - s[2] * ry[1])) / det;
  out[1] = (rx[0] * (s[1] - s[2]) - s[0] * (rx[1] - rx[2]) + (rx[1] * s[2] - rx[2] * s[1])) / det;
  out[2] = (rx[0] * (ry[1] * s[2] - ry[2] * s[1]) - ry[0] * (rx[1] * s[2] - rx[2] * s[1]) +
            s[0] * (rx[1] * ry[2] - rx[2] * ry[1])) / det;
  return true;
}

void atualizarCalibrar() {
  if (toque.pressionado && agora - toque.desde > 300) {
    calSegurando = true;
    calRX[calPasso] = brutoX;
    calRY[calPasso] = brutoY;
  }
  if (!toque.pressionado && calSegurando) {
    calSegurando = false;
    falar({SOM_FX_POP});
    if (++calPasso == 3) {
      float a[3], b[3];
      if (resolverAfim(calRX, calRY, CAL_X, a) && resolverAfim(calRX, calRY, CAL_Y, b)) {
        cfg.cal[0] = a[0]; cfg.cal[1] = a[1]; cfg.cal[2] = a[2];
        cfg.cal[3] = b[0]; cfg.cal[4] = b[1]; cfg.cal[5] = b[2];
        cfg.calibrado = true;
        P->salvar(cfg);
      }
      calPasso = 0;
      modoCalibrar = false;
      mudarEstado(E_PAIS);
    }
  }
}

// ============================== desenho ================================
void desenharCasinha(Pincel& p) {
  p.circ(20, 18, 15, 0xFFFFFF);
  p.tri(10, 19, 20, 9, 30, 19, C_TEXTO);
  p.rect(13, 19, 14, 9, C_TEXTO);
  p.rect(18, 22, 4, 6, 0xFFFFFF);
}

void desenharProgresso(Pincel& p) {
  if (cantoSegurando == 0 || progressoSegurar < 0.1f) return;
  int x = cantoSegurando == 1 ? 20 : W - 20;
  p.anel(x, 18, 16, 20, -90, -90 + 360 * fminf(1, progressoSegurar), 0xFF6B9A);
}

const char* textoPergunta(char* buf) {
  if (estado != E_JOGO) return "";
  Ator& a = atores[rod.alvo];
  switch (modo) {
    case M_LIVRE: return "Toca e brinca!";
    case M_ESCONDE: return "Cadê os bichinhos?";
    case M_CADE:
      snprintf(buf, 48, "Cadê %s %s?", BICHOS[a.valor].feminino ? "a" : "o", BICHOS[a.valor].nome);
      return buf;
    case M_SOM: return "Quem faz esse som?";
    case M_LETRA: snprintf(buf, 48, "Cadê a letra %c?", LETRAS[a.valor].letra); return buf;
    case M_TAMANHO: return rod.grande ? "Cadê o grandão?" : "Cadê o pequenininho?";
    default: return "";
  }
}

void desenharCena(Pincel& p) {
  char buf[64];
  switch (estado) {
    case E_OLA: {
      p.rect(0, p.oy, W, faixaH, C_CEU);
      float t = (agora - tEstado) / 1000.0f;
      desenharImagem(p, IMG_BALAO, 120, C_CEU, 160, 100 + sinf(t * 3) * 8, fminf(1, easeOutBack(fminf(1, t / 0.6f))), sinf(t * 2) * 5);
      texto(p, "Cadê o Bichinho?", 160, 200, FONTE_MED, 1.2f, C_TEXTO);
      break;
    }
    case E_MENU:
      p.rect(0, p.oy, W, faixaH, C_FUNDO);
      texto(p, "Cadê o Bichinho?", 160, 20, FONTE_MED, 1, C_TEXTO);
      for (int i = 0; i < numAtores; i++) desenharAtor(p, atores[i]);
      break;
    case E_JOGO:
      if (modo == M_ESCONDE) {
        p.rect(0, p.oy, W, faixaH, C_CEU);
        p.rect(0, 130, W, H - 130, C_GRAMA);
        for (int i = 0; i < 9; i++) p.circ(i * 40 + 10, 132, 14, C_GRAMA);
        p.circ(280, 60, 22, 0xFFE66D);  // sol
        p.circ(70, 70, 16, 0xFFFFFF); p.circ(90, 64, 20, 0xFFFFFF); p.circ(110, 72, 14, 0xFFFFFF);
      } else {
        p.rect(0, p.oy, W, faixaH, C_FUNDO);
      }
      for (int i = 0; i < numAtores; i++) desenharAtor(p, atores[i]);
      texto(p, textoPergunta(buf), 168, 18, modo == M_TAMANHO ? FONTE_PEQ : FONTE_MED, 1, C_TEXTO);
      desenharCasinha(p);
      break;
    case E_PAIS: {
      p.rect(0, p.oy, W, faixaH, 0xEEF1F6);
      texto(p, "Menu dos pais", 160, 16, FONTE_MED, 1, C_TEXTO);
      for (int i = 0; i < 5; i++) {
        int y = 40 + i * 32;
        p.rrect(6, y, W - 12, 28, 8, 0xFFFFFF);
        texto(p, ROTULOS[i], 80, y + 14, FONTE_PEQ, 1, C_TEXTO);
        p.rrect(172, y + 2, 36, 24, 6, 0xFFB3C6);
        p.rrect(272, y + 2, 36, 24, 6, 0xA8E6A1);
        texto(p, "-", 190, y + 13, FONTE_MED, 1, C_TEXTO);
        texto(p, "+", 290, y + 13, FONTE_MED, 1, C_TEXTO);
        valorTexto(i, buf);
        texto(p, buf, 240, y + 14, FONTE_PEQ, 1, C_TEXTO);
      }
      p.rrect(6, 204, 148, 32, 8, 0xD6ECFF);
      p.rrect(166, 204, 148, 32, 8, 0xFFE9B0);
      texto(p, "Calibrar toque", 80, 220, FONTE_PEQ, 1, C_TEXTO);
      texto(p, "Salvar e voltar", 240, 220, FONTE_PEQ, 1, C_TEXTO);
      break;
    }
    case E_CALIBRAR: {
      p.rect(0, p.oy, W, faixaH, 0xFFFFFF);
      texto(p, "Segure a caneta no centro do alvo", 160, 100, FONTE_PEQ, 1, C_TEXTO);
      snprintf(buf, sizeof(buf), "Ponto %d de 3", calPasso + 1);
      texto(p, buf, 160, 128, FONTE_PEQ, 1, 0x888888);
      int x = CAL_X[calPasso], y = CAL_Y[calPasso];
      uint32_t c = calSegurando ? 0x3BB273 : 0xE84A5F;
      p.circ(x, y, 12, c);
      p.circ(x, y, 8, 0xFFFFFF);
      p.circ(x, y, 3, c);
      p.rect(x - 18, y - 1, 36, 2, c);
      p.rect(x - 1, y - 18, 2, 36, c);
      break;
    }
    case E_DORMIR: {
      p.rect(0, p.oy, W, faixaH, C_NOITE);
      static const int ex[] = {30, 80, 250, 290, 200, 120, 40, 270};
      static const int ey[] = {40, 20, 30, 90, 15, 50, 120, 160};
      for (int i = 0; i < 8; i++) p.estrela(ex[i], ey[i], 4 + (i % 3) * 2, 0, 0xFFF3B0);
      desenharImagem(p, IMG_LUA, 120, C_NOITE, 160, 95, 1, sinf(agora / 900.0f) * 6);
      texto(p, "Hora de descansar", 160, 190, FONTE_MED, 1, 0xFFFFFF);
      float t = (agora - tEstado) / 1000.0f;
      for (int i = 0; i < 3; i++) {
        float k = fmodf(t * 0.5f + i / 3.0f, 1);
        texto(p, "z", 225 + k * 30, 70 - k * 40, FONTE_PEQ, 1 + k, 0xBFC9FF);
      }
      break;
    }
  }
  desenharParticulas(p);
  desenharProgresso(p);
}

bool precisaRedesenhar() {
  // a cena tem animações contínuas ("respirando"), então sempre redesenha,
  // exceto no menu dos pais / calibração / tela apagada
  if (telaApagada) return false;
  return true;
}

void renderizar() {
  Pincel p{faixa, 0};
  for (int y0 = 0; y0 < H; y0 += faixaH) {
    p.oy = y0;
    desenharCena(p);
    faixa->pushSprite(tela, 0, y0);
  }
}

}  // namespace

// =============================== API ===================================
bool Jogo::iniciar() {
  g_jogo = this;
  ::tela = _tela;
  P = _p;
  P->carregar(cfg);
  faixa = new LGFX_Sprite(_tela);
  faixa->setColorDepth(16);
  for (int h : {120, 80, 60, 48, 40, 30}) {
    if (faixa->createSprite(W, h)) {
      faixaH = h;
      break;
    }
  }
  _faixaH = faixaH;
  if (!faixaH) return false;
  agora = P->ms();
  P->volume(cfg.volume);
  aplicarBrilho();
  P->led(false, false, false);
  mudarEstado(E_OLA);
  falar({SOM_OLA});
  // primeira vez: calibra o touch
  if (!cfg.calibrado) {
    modoCalibrar = true;
    mudarEstado(E_CALIBRAR);
  }
  return true;
}

void Jogo::passo() {
  uint32_t antes = agora;
  agora = P->ms();
  float dt = fminf(0.1f, (agora - antes) / 1000.0f);

  lerToque();

  // botão BOOT: menu dos pais (ou acorda depois do descanso)
  static bool bootAntes = false;
  bool boot = P->botaoPais();
  if (boot && !bootAntes) {
    if (estado == E_DORMIR) {
      telaApagada = false;
      tempoJogo = 0;
      aplicarBrilho();
      montarMenu();
    } else if (estado != E_PAIS && estado != E_CALIBRAR) {
      mudarEstado(E_PAIS);
    }
  }
  bootAntes = boot;

  // escurece a tela depois de 3 minutos sem toque
  if (estado != E_DORMIR) {
    if (!escurecida && agora - toque.ultimoToque > 180000) {
      escurecida = true;
      P->brilho(15);
    }
    if (escurecida && toque.comecou) {
      escurecida = false;
      aplicarBrilho();
      toque.comecou = false;  // esse toque só acorda a tela
    }
  }

  // limite de tempo: ao terminar uma rodada, vai descansar
  if (estado == E_JOGO || estado == E_MENU) tempoJogo += (uint32_t)(dt * 1000);
  bool podeParar = estado == E_MENU || (estado == E_JOGO && (rod.resolvida || modo == M_LIVRE)) ;
  if (cfg.limiteMin && tempoJogo > cfg.limiteMin * 60000u && podeParar && !P->falando()) {
    mudarEstado(E_DORMIR);
    falar({SOM_TCHAU});
  }

  checarCantos();
  atualizarParticulas(dt);

  switch (estado) {
    case E_OLA:
      if (agora - tEstado > 2500 && !P->falando()) montarMenu();
      else if (toque.comecou && agora - tEstado > 600) montarMenu();
      break;
    case E_MENU: atualizarMenu(); break;
    case E_JOGO:
      if (modo == M_LIVRE) atualizarLivre();
      else if (modo == M_ESCONDE) atualizarEsconde();
      else atualizarQuiz();
      break;
    case E_PAIS: atualizarPais(); break;
    case E_CALIBRAR: atualizarCalibrar(); break;
    case E_DORMIR:
      if (!telaApagada && agora - tEstado > 20000 && !P->falando()) {
        telaApagada = true;
        P->brilho(0);
      }
      break;
  }

  if (precisaRedesenhar()) renderizar();
}

const char* Jogo::estadoTexto() const {
  static const char* const e[] = {"ola", "menu", "jogo", "pais", "calibrar", "dormir"};
  static const char* const m[] = {"livre", "cade", "som", "esconde", "letra", "tamanho"};
  static char buf[32];
  if (estado == E_JOGO) {
    snprintf(buf, sizeof(buf), "jogo:%s", m[modo]);
    return buf;
  }
  return e[estado];
}

bool Jogo::posicaoItem(bool certo, int& x, int& y) const {
  if (estado != E_JOGO || numAtores == 0) return false;
  if (modo == M_ESCONDE) {
    for (int i = 0; i < numAtores; i++)
      if (atores[i].coberto) { x = (int)atores[i].x; y = (int)atores[i].y; return true; }
    return false;
  }
  if (modo == M_LIVRE) {
    int i = aleat(numAtores);
    x = (int)atores[i].x; y = (int)atores[i].y;
    return true;
  }
  if (rod.resolvida) return false;
  int i = rod.alvo;
  if (!certo) i = (rod.alvo + 1) % numAtores;
  x = (int)atores[i].x;
  y = (int)atores[i].y;
  return true;
}
