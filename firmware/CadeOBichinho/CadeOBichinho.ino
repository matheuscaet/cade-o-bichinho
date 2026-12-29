// =====================================================================
//  CADÊ O BICHINHO? Jogo de toque para crianças pequenas
//  Placa: ESP32-2432S028 ("Cheap Yellow Display", tela touch 2.8")
//
//  Jogos: Toca e brinca | Cadê o bichinho? | Quem faz esse som? |
//         Esconde-esconde | Cadê a letra? | Grande e pequeno
//
//  Primeira vez: calibração do touch. A tela está fixa em ST7789
//  (DISPLAY_VARIANTE em display_config.h).
//
//  Pais: botão BOOT (ou segurar o canto superior direito por 5 s) abre
//  o menu dos pais (volume, brilho, sensibilidade, tempo de uso...).
//  Na criança: segurar a casinha (canto superior esquerdo) volta ao menu.
//
//  Sons: alto-falante no conector "SPEAK". Para usar a sua voz, grave
//  arquivos WAV no cartão microSD em /sons/<nome>.wav (veja o README).
// =====================================================================

#include <Preferences.h>
#include <SPI.h>
#include <SD.h>
#include "display_config.h"
#include "toque_xpt2046.h"
#include "audio_esp32.h"
#include "jogo.h"

constexpr int LED_R = 4, LED_G = 16, LED_B = 17;  // LED RGB (ativo em nível baixo)
constexpr int PINO_BOOT = 0;
constexpr int SD_SCK = 18, SD_MISO = 19, SD_MOSI = 23, SD_CS = 5;

static LGFX lcd;
static ToqueXPT2046 touch;
static SPIClass spiSD(VSPI);
static Preferences prefs;

class PlataformaESP32 : public Plataforma {
 public:
  uint32_t ms() override { return millis(); }
  uint32_t aleatorio() override { return esp_random(); }
  int toqueBruto(int& rx, int& ry) override { return touch.ler(rx, ry); }
  bool botaoPais() override { return digitalRead(PINO_BOOT) == LOW; }
  void falar(const Som* seq, int n) override { audio::tocar(seq, n); }
  bool falando() override { return audio::tocando(); }
  void volume(uint8_t v) override { audio::volume(v); }
  void brilho(uint8_t b) override { lcd.setBrightness(b); }
  void led(bool r, bool g, bool b) override {
    digitalWrite(LED_R, r ? LOW : HIGH);
    digitalWrite(LED_G, g ? LOW : HIGH);
    digitalWrite(LED_B, b ? LOW : HIGH);
  }
  void salvar(const Config& c) override {
    prefs.putUChar("versao", 1);
    prefs.putBytes("cfg", &c, sizeof(c));
  }
  void carregar(Config& c) override {
    if (prefs.getUChar("versao", 0) == 1 && prefs.getBytesLength("cfg") == sizeof(c)) prefs.getBytes("cfg", &c, sizeof(c));
  }
};

static PlataformaESP32 plataforma;
static Jogo jogo(&lcd, &plataforma);

// Primeira vez: mostra um padrão de cores. Toque = está certo (salva).
// BOOT = tenta a próxima configuração de tela (reinicia a placa).
[[maybe_unused]] static void testeDeTela(int v) {
  lcd.fillScreen(0xFFF4D6u);
  const uint32_t cores[3] = {0xE02020u, 0x20B020u, 0x2040E0u};
  const char* nomes[3] = {"VERMELHO", "VERDE", "AZUL"};
  lcd.setFont(&fonts::FreeSansBold9pt7b);
  lcd.setTextDatum(middle_center);
  for (int i = 0; i < 3; i++) {
    lcd.fillRoundRect(10 + i * 103, 70, 94, 70, 10, cores[i]);
    lcd.setTextColor(TFT_WHITE);
    lcd.drawString(nomes[i], 57 + i * 103, 105);
  }
  lcd.setTextColor(0x303030u);
  char t[48];
  snprintf(t, sizeof(t), "Teste de tela  (opcao %d de %d)", v + 1, NUM_VARIANTES_TELA);
  lcd.drawString(t, 160, 25);
  lcd.drawString("Fundo creme e cores certas?", 160, 170);
  lcd.drawString("TOQUE NA TELA", 160, 195);
  lcd.drawString("Errado? Aperte BOOT", 160, 222);
  Serial.println("TESTE DE TELA: se a tela estiver certa, toque nela.");
  Serial.println("Se estiver errada/embaralhada/preta, aperte BOOT (ou digite 0 a 11 aqui e Enter).");

  int seguidos = 0;
  while (true) {
    int x, y;
    if (touch.ler(x, y) > 300) {
      if (++seguidos >= 3) break;
    } else {
      seguidos = 0;
    }
    if (digitalRead(PINO_BOOT) == LOW) {
      delay(30);
      while (digitalRead(PINO_BOOT) == LOW) delay(10);  // age ao soltar
      prefs.putUChar("tela", (v + 1) % NUM_VARIANTES_TELA);
      Serial.println("Tentando a proxima opcao de tela...");
      delay(100);
      ESP.restart();
    }
    if (Serial.available()) {
      int n = Serial.parseInt();
      if (n >= 0 && n < NUM_VARIANTES_TELA) {
        prefs.putUChar("tela", n);
        Serial.printf("Usando opcao %d\n", n);
        delay(100);
        ESP.restart();
      }
    }
    delay(20);
  }
  prefs.putBool("telaok", true);
  Serial.println("Tela confirmada e salva.");
  lcd.fillScreen(0x20B020u);
  delay(300);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  plataforma.led(false, false, false);
  pinMode(PINO_BOOT, INPUT_PULLUP);

  touch.iniciar();
  prefs.begin("cadebicho", false);

  // Segurar BOOT ao ligar: apaga as configurações (inclusive a calibração e o teste de tela)
  if (digitalRead(PINO_BOOT) == LOW) {
    Serial.println("BOOT pressionado: restaurando configuracoes de fabrica");
    prefs.clear();
    while (digitalRead(PINO_BOOT) == LOW) delay(10);
  }

#if DISPLAY_VARIANTE < 0
  int variante = prefs.getUChar("tela", 0);
  if (variante >= NUM_VARIANTES_TELA) variante = 0;
#else
  int variante = DISPLAY_VARIANTE;
#endif
  lcd.escolher(variante);
  lcd.init();
  lcd.setRotation(DISPLAY_GIRAR_180 ? 3 : 1);  // paisagem 320x240
  Serial.printf("Tela: opcao %d de %d (%s)\n", variante, NUM_VARIANTES_TELA - 1, VARIANTES_TELA[variante].nome);
#if DISPLAY_VARIANTE < 0
  if (!prefs.getBool("telaok", false)) testeDeTela(variante);
#endif
  lcd.fillScreen(0xFFF4D6u);

  // Memória de vídeo antes de qualquer outra coisa
  if (!jogo.iniciar()) {
    Serial.println("Sem memoria para a tela!");
  }
  Serial.printf("Faixa de render: %d linhas | heap livre: %u\n", jogo.alturaFaixa(), ESP.getFreeHeap());

  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  bool sd = SD.begin(SD_CS, spiSD, 20000000);
  Serial.printf("Cartao microSD: %s\n", sd ? "ok" : "nao encontrado (usando sons embutidos)");
  audio::iniciar(sd);
}

void loop() {
  uint32_t t0 = millis();
  jogo.passo();
  uint32_t gasto = millis() - t0;
  delay(gasto < 33 ? 33 - gasto : 1);  // ~30 quadros por segundo
}
