// =====================================================================
//  CADÊ O BICHINHO? Jogo de toque para crianças pequenas
//  Placa: ESP32-2432S028 ("Cheap Yellow Display", tela touch 2.8")
//
//  Jogos: Toca e brinca | Cadê o bichinho? | Quem faz esse som? |
//         Esconde-esconde | Cadê a letra? | Grande e pequeno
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

void setup() {
  Serial.begin(115200);
  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  plataforma.led(false, false, false);
  pinMode(PINO_BOOT, INPUT_PULLUP);

  lcd.init();
  lcd.setRotation(DISPLAY_GIRAR_180 ? 3 : 1);  // paisagem 320x240
  if (DISPLAY_INVERTER_CORES) lcd.invertDisplay(!lcd.getInvert());
  {
    // Mostra no Monitor Serial qual chip de tela foi detectado (ajuda a diagnosticar)
    uint32_t id = lcd.getPanel()->readCommand(0x04, 1, 3);
    const char* chip = lcd.getBoard() == lgfx::board_t::board_unknown ? "NAO DETECTADO"
                       : (id & 0xFF) == 0x85 ? "ST7789" : "ILI9341";
    Serial.printf("Tela: %s (ID 0x%06X, %dx%d)\n", chip, (unsigned)id, lcd.width(), lcd.height());
  }
  lcd.fillScreen(0xFFF4D6u);
  touch.iniciar();
  prefs.begin("cadebicho", false);

  // Segurar BOOT ao ligar: apaga as configurações (inclusive a calibração)
  if (digitalRead(PINO_BOOT) == LOW) {
    Serial.println("BOOT pressionado: restaurando configuracoes de fabrica");
    prefs.clear();
    while (digitalRead(PINO_BOOT) == LOW) delay(10);
  }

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
