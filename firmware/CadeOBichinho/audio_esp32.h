// Áudio pelo DAC interno do ESP32 (GPIO 26 -> amplificador da CYD, conector "SPEAK").
// Toca WAV PCM 8 ou 16 bits, mono ou estéreo, em qualquer taxa (faz reamostragem).
// Primeiro procura o arquivo no cartão microSD (/sons/<nome>.wav); se não
// existir, usa o som embutido no firmware. Assim dá para gravar a própria voz.
//
// Funciona com o core Arduino-ESP32 2.x (driver I2S antigo) e 3.x (dac_continuous).
#pragma once
#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include "assets.h"

#if ESP_ARDUINO_VERSION_MAJOR >= 3
#include "driver/dac_continuous.h"
#else
#include "driver/i2s.h"
#endif

namespace audio {

constexpr uint32_t TAXA_SAIDA = 22050;
constexpr int BLOCO = 256;

static volatile uint8_t vol = 6;
static volatile bool ocupado = false;
static volatile uint32_t pedido = 0;
static bool sdOk = false;
static Som fila[12];
static int nfila = 0;
static portMUX_TYPE trava = portMUX_INITIALIZER_UNLOCKED;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
static dac_continuous_handle_t dac;
static void saidaIniciar() {
  dac_continuous_config_t c = {};
  c.chan_mask = DAC_CHANNEL_MASK_CH1;  // GPIO 26
  c.desc_num = 4;
  c.buf_size = 1024;
  c.freq_hz = TAXA_SAIDA;
  c.offset = 0;
  c.clk_src = DAC_DIGI_CLK_SRC_APLL;
  c.chan_mode = DAC_CHANNEL_MODE_SIMUL;
  if (dac_continuous_new_channels(&c, &dac) != ESP_OK) {
    c.clk_src = DAC_DIGI_CLK_SRC_DEFAULT;
    dac_continuous_new_channels(&c, &dac);
  }
  dac_continuous_enable(dac);
}
static void saidaEscrever(const uint8_t* b, int n) {
  size_t feito = 0;
  dac_continuous_write(dac, (uint8_t*)b, n, &feito, -1);
}
#else
static void saidaIniciar() {
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  c.sample_rate = TAXA_SAIDA;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  c.intr_alloc_flags = 0;
  c.dma_buf_count = 4;
  c.dma_buf_len = BLOCO;
  c.use_apll = false;
  c.tx_desc_auto_clear = true;
  i2s_driver_install(I2S_NUM_0, &c, 0, nullptr);
  i2s_set_dac_mode(I2S_DAC_CHANNEL_LEFT_EN);  // GPIO 26
}
static void saidaEscrever(const uint8_t* b, int n) {
  static uint16_t q[BLOCO * 2];
  for (int i = 0; i < n; i++) q[2 * i] = q[2 * i + 1] = (uint16_t)b[i] << 8;
  size_t feito;
  i2s_write(I2S_NUM_0, q, n * 4, &feito, portMAX_DELAY);
}
#endif

// ---------------------------- leitura de WAV ----------------------------
struct Fonte {
  const uint8_t* mem = nullptr;
  uint32_t tam = 0, pos = 0;
  File arq;
  bool ehArquivo = false;
  uint8_t buf[512];
  int nbuf = 0, ibuf = 0;
  size_t ler(uint8_t* b, size_t n) {
    if (ehArquivo) return arq.read(b, n);
    if (pos + n > tam) n = tam - pos;
    memcpy(b, mem + pos, n);
    pos += n;
    return n;
  }
  void pular(uint32_t n) {
    if (ehArquivo) arq.seek(arq.position() + n);
    else pos = min(tam, pos + n);
  }
  void fechar() {
    if (ehArquivo) arq.close();
  }
};

struct Wav {
  uint16_t canais = 1, bits = 8;
  uint32_t taxa = 11025, restante = 0;
};

static bool abrirWav(Fonte& f, Wav& w) {
  uint8_t h[12];
  if (f.ler(h, 12) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return false;
  bool temFmt = false;
  for (int k = 0; k < 16; k++) {
    uint8_t c[8];
    if (f.ler(c, 8) != 8) return false;
    uint32_t tam = c[4] | c[5] << 8 | c[6] << 16 | (uint32_t)c[7] << 24;
    if (!memcmp(c, "fmt ", 4)) {
      uint8_t d[16];
      if (tam < 16 || f.ler(d, 16) != 16) return false;
      uint16_t formato = d[0] | d[1] << 8;
      w.canais = d[2] | d[3] << 8;
      w.taxa = d[4] | d[5] << 8 | d[6] << 16 | (uint32_t)d[7] << 24;
      w.bits = d[14] | d[15] << 8;
      if (formato != 1 || (w.bits != 8 && w.bits != 16) || w.canais < 1) return false;
      f.pular(tam - 16 + (tam & 1));
      temFmt = true;
    } else if (!memcmp(c, "data", 4)) {
      w.restante = tam;
      return temFmt;
    } else {
      f.pular(tam + (tam & 1));
    }
  }
  return false;
}

// lê a próxima amostra (-32768..32767), só do primeiro canal
static bool amostra(Fonte& f, Wav& w, int32_t& s) {
  uint8_t* buf = f.buf;
  int& nbuf = f.nbuf;
  int& ibuf = f.ibuf;
  int bytes = (w.bits / 8) * w.canais;
  if (w.restante < (uint32_t)bytes) return false;
  if (ibuf + bytes > nbuf) {
    int sobra = nbuf - ibuf;
    memmove(buf, buf + ibuf, sobra);
    uint32_t quero = min<uint32_t>(sizeof(f.buf) - sobra, w.restante);
    nbuf = sobra + f.ler(buf + sobra, quero - (quero % bytes));
    ibuf = 0;
    if (nbuf < bytes) return false;
  }
  if (w.bits == 8) s = ((int32_t)buf[ibuf] - 128) << 8;
  else s = (int16_t)(buf[ibuf] | buf[ibuf + 1] << 8);
  ibuf += bytes;
  w.restante -= bytes;
  return true;
}

static bool abrirSom(Som id, Fonte& f) {
  f = Fonte();
  if (sdOk) {
    char caminho[48];
    snprintf(caminho, sizeof(caminho), "/sons/%s.wav", SONS[id].nome);
    if (SD.exists(caminho)) {
      f.arq = SD.open(caminho);
      if (f.arq) {
        f.ehArquivo = true;
        return true;
      }
    }
  }
  f.mem = SONS[id].dados;
  f.tam = SONS[id].tamanho;
  return true;
}

static void silencio(int n) {
  static uint8_t z[BLOCO];
  memset(z, 128, sizeof(z));
  while (n > 0) {
    int k = min(n, BLOCO);
    saidaEscrever(z, k);
    n -= k;
  }
}

// toca um som; retorna false se um novo pedido chegou no meio
static bool tocarUm(Som id, uint32_t meuPedido) {
  Fonte f;
  Wav w;
  abrirSom(id, f);
  if (!abrirWav(f, w)) {
    f.fechar();
    return true;
  }
  uint32_t passo = (uint32_t)(((uint64_t)w.taxa << 16) / TAXA_SAIDA);
  uint32_t frac = 0;
  int32_t s0 = 0, s1 = 0;
  amostra(f, w, s0);
  bool fim = !amostra(f, w, s1);
  uint8_t out[BLOCO];
  int ganho = vol * 26;  // 0..260 (/256)
  while (!fim) {
    int n = 0;
    while (n < BLOCO && !fim) {
      int32_t v = s0 + (int32_t)(((int64_t)(s1 - s0) * frac) >> 16);
      v = (v * ganho) >> 8;
      v = 128 + (v >> 8);
      out[n++] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
      frac += passo;
      while (frac >= 65536 && !fim) {
        frac -= 65536;
        s0 = s1;
        fim = !amostra(f, w, s1);
      }
    }
    saidaEscrever(out, n);
    if (pedido != meuPedido) {
      f.fechar();
      return false;
    }
  }
  f.fechar();
  return true;
}

static void tarefa(void*) {
  uint32_t feito = 0;
  for (;;) {
    if (pedido == feito) {
      silencio(BLOCO);
      continue;
    }
    Som seq[12];
    int n;
    uint32_t meu;
    portENTER_CRITICAL(&trava);
    meu = pedido;
    n = nfila;
    memcpy(seq, fila, sizeof(Som) * n);
    portEXIT_CRITICAL(&trava);
    bool ok = true;
    for (int i = 0; i < n && ok; i++) {
      ok = tocarUm(seq[i], meu);
      if (ok) silencio(TAXA_SAIDA / 16);  // pausa curta entre as falas
    }
    feito = meu;
    if (pedido == meu) ocupado = false;
  }
}

inline void iniciar(bool cartaoSD) {
  sdOk = cartaoSD;
  saidaIniciar();
  xTaskCreatePinnedToCore(tarefa, "audio", 4096, nullptr, 5, nullptr, 0);
}

inline void tocar(const Som* seq, int n) {
  portENTER_CRITICAL(&trava);
  nfila = min(n, 12);
  memcpy(fila, seq, sizeof(Som) * nfila);
  ocupado = nfila > 0;
  pedido = pedido + 1;
  portEXIT_CRITICAL(&trava);
}

inline bool tocando() { return ocupado; }
inline void volume(uint8_t v) { vol = v > 10 ? 10 : v; }

}  // namespace audio
