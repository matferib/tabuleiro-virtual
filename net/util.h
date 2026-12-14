#ifndef NET_UTIL_H
#define NET_UTIL_H

#include <chrono>
#include <string>
#include <vector>

namespace net {

constexpr int INTERVALO_ANUNCIO_MS = 100;

// Codifica tamanho da mensagem em 4 bytes e usa de prefixo.
const std::string CodificaDados(const std::string& dados);
// Decodifica tamanho (lendo 4 bytes do iterador).
unsigned int DecodificaTamanho(const std::string::iterator& string);

// Porta para aceitar conexoes http.
int PortaPadrao();

// Porta de anuncio (broadcast) do endereco do servidor.
//inline int PortaAnuncio() { return 22114; }
inline int PortaAnuncio() { return 11224; }

// Porta para conexoes http para receber planilha.
int PortaPlanilha();


// Conversao de numero para string independente de plataforma.
const std::string to_string(int numero);
inline const std::string to_string(unsigned int numero) { return to_string((int)numero); }
const std::string to_string(float numero);


constexpr uint64_t SEGUNDOS_PARA_MS = 1000;
constexpr uint64_t MINUTOS_PARA_MS = 60 * SEGUNDOS_PARA_MS;

// Para computo de tempos de renderização.
class Cronometro {
 public:
  // Marca o inicia de medição.
  void Dispara() {
    tempo_parada_.reset();
    tempo_disparo_ = std::chrono::system_clock::now();
  }
  void Para() {
    tempo_parada_ = std::chrono::system_clock::now();
  }

  // Retorna se cronometro esta parado (e o intervalo sera do disparo a parada).
  bool Parado() const { return tempo_parada_.has_value(); }

  // Intervalo de tempo desde o ultimo disparo em ms. Se parou, da o intervalo ate a parada.
  uint64_t IntervaloMs() const {
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        tempo_parada_.value_or(std::chrono::system_clock::now()) - tempo_disparo_).count());
  }

 private:
#if ANDROID || __APPLE__
  std::chrono::time_point<std::chrono::system_clock> tempo_disparo_;
  std::optional<std::chrono::time_point<std::chrono::system_clock>> tempo_parada_;
#else
  std::chrono::time_point<std::chrono::high_resolution_clock> tempo_disparo_;
  std::optional<std::chrono::time_point<std::chrono::high_resolution_clock>> tempo_parada_;
#endif
};

}  // namespace net

#endif
