// Simulador no PC: roda o mesmo jogo.cpp do ESP32, com toques roteirizados,
// e grava os quadros em PPM (usados para gerar o GIF e as imagens do README).
//
//   make && ./sim demo saida/
//
#include <LovyanGFX.hpp>
#include <cstdio>
#include <cstring>
#include <functional>
#include <random>
#include <string>
#include <vector>
#include "../firmware/CadeOBichinho/jogo.h"

static constexpr int W = 320, H = 240, PASSO_MS = 33;

struct Sim : Plataforma {
  uint32_t t = 0;
  std::mt19937 rng{2024};
  bool tocando = false;
  int tx = 0, ty = 0;
  bool boot = false;
  uint32_t fimFala = 0;
  std::vector<std::pair<uint32_t, int>> agenda;  // início de cada som
  Config cfgSalva;
  int bril = 255;

  Sim() {
    cfgSalva.calibrado = true;
    float id[6] = {1, 0, 0, 0, 1, 0};
    memcpy(cfgSalva.cal, id, sizeof(id));
    cfgSalva.limiteMin = 0;
  }
  uint32_t ms() override { return t; }
  uint32_t aleatorio() override { return rng(); }
  int toqueBruto(int& rx, int& ry) override {
    if (!tocando) return 0;
    rx = tx;
    ry = ty;
    return 800;
  }
  bool botaoPais() override { return boot; }
  static uint32_t duracaoMs(int s) {
    // WAV 8 bits mono 11025 Hz, cabeçalho de 44 bytes
    return (SONS[s].tamanho - 44) * 1000u / 11025u;
  }
  void falar(const Som* s, int n) override {
    agenda.clear();
    uint32_t tt = t;
    for (int i = 0; i < n; i++) {
      agenda.push_back({tt, s[i]});
      tt += duracaoMs(s[i]) + 60;
    }
    fimFala = tt;
  }
  bool falando() override { return t < fimFala; }
  int somAtual() const {
    if (t >= fimFala) return -1;
    int atual = -1;
    for (auto& a : agenda)
      if (t >= a.first) atual = a.second;
    return atual;
  }
  void volume(uint8_t) override {}
  void brilho(uint8_t b) override { bril = b; }
  void led(bool, bool, bool) override {}
  void salvar(const Config& c) override { cfgSalva = c; }
  void carregar(Config& c) override { c = cfgSalva; }
};

static Sim sim;
static LGFX_Sprite telaSim;
static Jogo* jogo;
static std::string pasta;
static int quadro = 0, passoGravacao = 2, contador = 0;
static FILE* registro;
static bool gravando = true;

static void salvarQuadro() {
  static std::vector<uint8_t> buf(W * H * 3);
  telaSim.readRectRGB(0, 0, W, H, buf.data());
  char nome[512];
  snprintf(nome, sizeof(nome), "%s/q%05d.ppm", pasta.c_str(), quadro);
  FILE* f = fopen(nome, "wb");
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  fwrite(buf.data(), 1, buf.size(), f);
  fclose(f);
  std::string frase = "-";
  if (sim.falando()) {
    frase.clear();
    for (auto& a : sim.agenda) frase += std::string(frase.empty() ? "" : "+") + SONS[a.second].nome;
  }
  fprintf(registro, "%d %s %s %d %d %d\n", quadro, jogo->estadoTexto(), frase.c_str(),
          sim.tocando ? sim.tx : -1, sim.tocando ? sim.ty : -1, sim.bril);
  quadro++;
}

static void passo() {
  jogo->passo();
  if (gravando && (contador++ % passoGravacao) == 0) salvarQuadro();
  sim.t += PASSO_MS;
}

static void espera(int ms) {
  for (int i = 0; i < ms / PASSO_MS; i++) passo();
}
static void esperaFala(int extra = 300) {
  int lim = 400;
  while (sim.falando() && lim--) passo();
  espera(extra);
}
static void toca(int x, int y, int dur = 200) {
  sim.tocando = true;
  sim.tx = x;
  sim.ty = y;
  espera(dur);
  sim.tocando = false;
}
static void segura(int x, int y, int ms) { toca(x, y, ms); }
static bool tocaItem(bool certo) {
  int x, y;
  if (!jogo->posicaoItem(certo, x, y)) return false;
  toca(x + 4, y + 6);
  return true;
}
static void irMenu() {
  segura(20, 18, 1700);
  espera(900);
}
static void foto(const char* nome) {
  static std::vector<uint8_t> buf(W * H * 3);
  telaSim.readRectRGB(0, 0, W, H, buf.data());
  std::string n = pasta + "/" + nome + ".ppm";
  FILE* f = fopen(n.c_str(), "wb");
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  fwrite(buf.data(), 1, buf.size(), f);
  fclose(f);
}

// Menu: posições dos ícones
static const int MX[6] = {56, 160, 264, 56, 160, 264}, MY[6] = {86, 86, 86, 186, 186, 186};

static void roteiroDemo() {
  espera(3000);  // olá -> menu
  espera(1200);
  foto("menu");
  // Cadê o bichinho?
  toca(MX[1], MY[1]);
  esperaFala(600);
  esperaFala(400);
  foto("cade");
  tocaItem(false);  // erra uma vez
  espera(700);
  foto("cade_erro");
  esperaFala(800);
  tocaItem(true);
  espera(500);
  foto("cade_acerto");
  esperaFala(200);
  espera(1800);
  esperaFala(800);
  tocaItem(true);
  espera(400);
  esperaFala(200);
  espera(1800);
  irMenu();
  // Esconde-esconde
  toca(MX[3], MY[3]);
  esperaFala(1200);
  foto("esconde");
  for (int i = 0; i < 3; i++) {
    tocaItem(false);
    if (i == 1) {
      espera(400);
      foto("esconde_achou");
    }
    esperaFala(500);
  }
  espera(300);
  esperaFala(1500);
  irMenu();
  // Letras
  toca(MX[4], MY[4]);
  esperaFala(600);
  esperaFala(400);
  foto("letra");
  tocaItem(true);
  espera(900);
  foto("letra_acerto");
  esperaFala(1500);
  irMenu();
  // Quem faz esse som?
  toca(MX[2], MY[2]);
  esperaFala(600);
  esperaFala(300);
  foto("som");
  tocaItem(true);
  esperaFala(1500);
  irMenu();
  // Grande e pequeno
  toca(MX[5], MY[5]);
  esperaFala(600);
  esperaFala(300);
  foto("tamanho");
  tocaItem(true);
  espera(600);
  esperaFala(1500);
  irMenu();
  // Toca e brinca
  toca(MX[0], MY[0]);
  esperaFala(800);
  for (int i = 0; i < 3; i++) {
    tocaItem(true);
    espera(500);
    if (i == 1) foto("livre");
    esperaFala(300);
  }
  // Menu dos pais (botão BOOT)
  gravando = false;
  sim.boot = true;
  espera(100);
  sim.boot = false;
  espera(300);
  foto("pais");
  // Calibração
  toca(80, 220);
  espera(300);
  foto("calibrar");
  for (int i = 0; i < 3; i++) {
    static const int cx[] = {30, 290, 30}, cy[] = {30, 120, 210};
    segura(cx[i], cy[i], 600);
    espera(300);
  }
  toca(240, 220);
  espera(500);
}

static void roteiroDormir() {
  gravando = false;
  espera(3500);
  toca(MX[0], MY[0]);
  espera(2000);
  for (int i = 0; i < 400 && std::string(jogo->estadoTexto()) != "dormir"; i++) {
    toca(80, 86, 100);
    espera(800);
    sim.t += 1000;  // acelera o relógio
  }
  espera(4000);
  foto("dormir");
}

int main(int argc, char** argv) {
  std::string roteiro = argc > 1 ? argv[1] : "demo";
  pasta = argc > 2 ? argv[2] : "saida";
  std::string cmd = "mkdir -p '" + pasta + "'";
  if (system(cmd.c_str()) != 0) return 1;
  registro = fopen((pasta + "/quadros.txt").c_str(), "w");

  telaSim.setColorDepth(24);
  telaSim.createSprite(W, H);
  if (roteiro == "dormir") sim.cfgSalva.limiteMin = 5;
  jogo = new Jogo(&telaSim, &sim);
  if (!jogo->iniciar()) {
    fprintf(stderr, "sem memoria\n");
    return 1;
  }
  if (roteiro == "dormir") roteiroDormir();
  else roteiroDemo();
  fclose(registro);
  printf("%d quadros em %s (tempo simulado %.1f s)\n", quadro, pasta.c_str(), sim.t / 1000.0);
  return 0;
}
