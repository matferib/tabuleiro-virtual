/** Implementacao dos varios tipos de desenho da classe Entidade. */

#include <algorithm>
#include <cmath>
#include <memory>
#include "ent/constantes.h"
#include "ent/controle_virtual.pb.h"
#include "ent/entidade.h"
#include "ent/tabelas.h"
#include "ent/util.h"
#include "gltab/gl.h"
#include "log/log.h"
#include "m3d/m3d.h"

namespace gl {
bool ImprimeSeErro(const char*);
}  // namespace gl

namespace ent {

namespace {
// Tamanho da barra de vida.
const float TAMANHO_BARRA_VIDA = TAMANHO_LADO_QUADRADO_2;
const float TAMANHO_BARRA_VIDA_2 = TAMANHO_BARRA_VIDA / 2.0f;

bool MortaInconscienteIncapaz(const EntidadeProto& proto) {
  return proto.morta() || proto.inconsciente() || proto.incapacitada() || proto.nocauteada();
}

}  // namespace

void AjustaCor(const EntidadeProto& proto, const ParametrosDesenho* pd, AplicaAlfaTranslucidos aplicar_alfa_translucidos) {
  const auto& cp = proto.cor();
  float cor[4] = { cp.r(), cp.g(), cp.b(), 1.0f };
  if (pd->has_alfa_translucidos()) {
    cor[3] = cp.a();
    if (aplicar_alfa_translucidos == AplicaAlfaTranslucidos::DEFAULT_APLICAR || (aplicar_alfa_translucidos == AplicaAlfaTranslucidos::NAO_APLICAR_SE_TRANSLUCIDO && cp.a() == 1.0f)) {
      cor[3] *= pd->alfa_translucidos();
    }
  }
  if (pd->entidade_selecionada()) {
    RealcaCor(cor);
  }
  if (MortaInconscienteIncapaz(proto)) {
    EscureceCor(cor);
  }
  MudaCorAlfa(cor);
}

void Entidade::Desenha(ParametrosDesenho* pd) {
  if (vd_.nao_desenhar && !pd->has_picking_x()) {
    return;
  }
  if (!proto_.visivel() || proto_.cor().a() < 1.0f) {
    // Sera desenhado translucido.
    return;
  }
  DesenhaObjetoComDecoracoes(pd);
  DesenhaEfeitos(pd);
}

void Entidade::DesenhaTranslucido(ParametrosDesenho* pd) {
  if (vd_.nao_desenhar && !pd->has_picking_x()) {
    return;
  }
  bool desenhar_objeto = true;
  if (proto_.visivel()) {
    // Visivel so eh desenhado aqui se a cor for transparente e mesmo assim,
    // nos casos de picking para os jogadores, so se a unidade for selecionavel.
    // Exceto se ela tiver transicao de cenario, porque ai, mesmo sendo translucida, precisa de clicar.
    if (proto_.cor().a() == 1.0f ||
        (pd->has_picking_x() && !pd->modo_mestre() && !proto_.selecionavel_para_jogador() && proto_.tipo_transicao() == EntidadeProto::TRANS_NENHUMA)) {
      desenhar_objeto = false;
    }
  } else {
    bool ve_invisivel = pd->observador_ve_invisivel() && PossuiEvento(EFEITO_INVISIBILIDADE, proto_);
    // Invisivel, so desenha para o mestre, independente da cor (sera translucido).
    // Para jogador desenha se for selecionavel, ou se o objeto estiver invisivel e o observador puder enxerga-lo.
    if (!ve_invisivel && !pd->modo_mestre() && !proto_.selecionavel_para_jogador()) {
      desenhar_objeto = false;
    }
  }
  // Os efeitos translucidos devem ser desenhados independente do objeto ter cor solida.
  if (desenhar_objeto || (proto_.visivel() && proto_.cor().a() == 1.0f)) {
    DesenhaEfeitos(pd);
  }
  // Arco de alcance.
  if (pd->desenha_alcance_acao()) {
    const float alcance_m = std::max(MultiplicadorTamanho() * TAMANHO_LADO_QUADRADO, AlcanceAtaqueMetros() * 2.0f);
    gl::MatrizEscopo salva_matriz;
    MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
    gl::MudaCor(COR_AMARELA[0], COR_AMARELA[1], COR_AMARELA[2], 0.2f);
    const auto posicao_acao = PosicaoAcaoSemTransformacoes();
    gl::Translada(0.0f, 0.0f, posicao_acao.z());
    gl::Escala(alcance_m, alcance_m, alcance_m);
    gl::DiscoUnitario();
  }

  if (desenhar_objeto) {
    DesenhaObjetoComDecoracoes(pd);
  }
}

void Entidade::DesenhaObjeto(ParametrosDesenho* pd) {
  DesenhaObjetoProto(proto_, vd_, pd);
}

void Entidade::DesenhaObjetoComDecoracoes(ParametrosDesenho* pd) {
  try {
    gl::CarregaNome(Id());
  } catch (...) {
    return;
  }
  // Tem que normalizar por causa das operacoes de escala, que afetam as normais.
  gl::Habilita(GL_NORMALIZE);
  gl::Especularidade(proto_.especular());
  DesenhaObjeto(pd);
  gl::Especularidade(false);
  DesenhaDecoracoes(pd);
  gl::Desabilita(GL_NORMALIZE);
}

void Entidade::DesenhaObjetoProto(const EntidadeProto& proto, ParametrosDesenho* pd) {
  DesenhaObjetoProto(proto, VariaveisDerivadas(), pd);
}

void Entidade::DesenhaObjetoProto(const EntidadeProto& proto, const VariaveisDerivadas& vd, ParametrosDesenho* pd) {
  std::unique_ptr<gl::DesabilitaEscopo> ignora_luz(proto.ignora_luz() ? new gl::DesabilitaEscopo(GL_LIGHTING) : nullptr);
  std::unique_ptr<gl::DesabilitaEscopo> ignora_face_nula(proto.dois_lados() ? new gl::DesabilitaEscopo(GL_CULL_FACE) : nullptr);
  switch (proto.tipo()) {
    case TE_ENTIDADE:
      DesenhaObjetoEntidadeProto(proto, vd, pd);
      return;
    case TE_FORMA:
      DesenhaObjetoFormaProto(proto, vd, pd);
      return;
    case TE_COMPOSTA: {
      DesenhaObjetoCompostoProto(proto, vd, pd);
      return;
    }
    case TipoEntidade_INT_MIN_SENTINEL_DO_NOT_USE_:
    case TipoEntidade_INT_MAX_SENTINEL_DO_NOT_USE_:
      LOG(ERROR) << "Compilador feliz Entidade::DesenhaObjetoProto: " << proto.tipo();
    return;
  }
}

// static
void Entidade::DesenhaObjetoEntidadeProtoComMatrizes(
    const EntidadeProto& proto, const VariaveisDerivadas& vd, ParametrosDesenho* pd,
    const Matrix4& modelagem, const Matrix4& tijolo_base, const Matrix4& tijolo_tela, const Matrix4& tela_textura, const Matrix4& deslocamento_textura) {

  bool achatar = Achatar(proto, pd);
  std::unique_ptr<MisturaPreNevoaEscopo> blend_escopo;
  if (proto.has_modelo_3d()) {
    if (proto.cor().has_r() || proto.cor().a() < 1.0f || pd->has_alfa_translucidos() || pd->entidade_selecionada()) {
      blend_escopo.reset(new MisturaPreNevoaEscopo(pd->entidade_selecionada() ? CorRealcada(proto.cor()) : proto.cor(), pd));
    }
  } else {
    AjustaCor(proto, pd);
  }
  if (!achatar) {
    gl::MatrizEscopo salva_matriz(gl::MATRIZ_MODELAGEM);
    if (proto.has_modelo_3d()) {
      const auto* modelo = vd.m3d->Modelo(proto.modelo_3d().id());
      if (modelo != nullptr) {
        GLuint id_textura = pd->desenha_texturas() && !proto.info_textura().id().empty() ?
          vd.texturas->Textura(proto.info_textura().id()) : GL_INVALID_VALUE;
        if (id_textura != GL_INVALID_VALUE) {
          gl::Habilita(GL_TEXTURE_2D);
          gl::LigacaoComTextura(GL_TEXTURE_2D, id_textura);
        }
        gl::MultiplicaMatriz(modelagem.get());
        modelo->vbos_gravados.Desenha();
        gl::Desabilita(GL_TEXTURE_2D);
      }
    } else if (!proto.info_textura().id().empty()) {
      gl::MultiplicaMatriz(tijolo_tela.get());
      gl::DesenhaVboGravado(g_vbos[VBO_MOLDURA_PECA]);
    } else {
      gl::MultiplicaMatriz(modelagem.get());
      gl::DesenhaVboGravado(g_vbos[VBO_PEAO]);
    }
  }

  // No caso de VBO com modelagem, o tijolo da base ja esta no modelo.
  // tijolo da base (altura TAMANHO_LADO_QUADRADO_10).
  if (DesenhaBase(proto)) {
    if (proto.has_modelo_3d()) {
      AjustaCor(proto, pd);
    }
    gl::MatrizEscopo salva_matriz(gl::MATRIZ_MODELAGEM);
    gl::MultiplicaMatriz(tijolo_base.get());
    gl::DesenhaVboGravado(g_vbos[VBO_BASE_PECA]);
  }

  if (proto.has_modelo_3d() || proto.info_textura().id().empty()) {
    return;
  }

  // Tela da textura.
  gl::MinimoCosLuz(pd->min_cos_textura_entidade());
  gl::MatrizEscopo salva_matriz(gl::MATRIZ_MODELAGEM);
  gl::MultiplicaMatriz(tela_textura.get());

  GLuint id_textura = pd->desenha_texturas() && !proto.info_textura().id().empty() ?
    vd.texturas->Textura(proto.info_textura().id()) : GL_INVALID_VALUE;
  if (id_textura != GL_INVALID_VALUE) {
    // Deslocamento da textura.
    bool ajustar_textura = (deslocamento_textura != Matrix4());
    if (ajustar_textura) {
      gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
      gl::MultiplicaMatriz(deslocamento_textura.get());
      gl::AtualizaMatrizes();
    } else {
      gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
      gl::CarregaIdentidade();
      gl::AtualizaMatrizes();
    }

    gl::Habilita(GL_TEXTURE_2D);
    gl::LigacaoComTextura(GL_TEXTURE_2D, id_textura);
    Cor c;
    c.set_r(1.0f);
    c.set_g(1.0f);
    c.set_b(1.0f);
    c.set_a(pd->has_alfa_translucidos() ? pd->alfa_translucidos() : 1.0f);
    MudaCor(MortaInconscienteIncapaz(proto) ? EscureceCor(c) : c);
    gl::DesenhaVboGravado(g_vbos[VBO_TELA_TEXTURA]);
    gl::Desabilita(GL_TEXTURE_2D);

    // restaura.
    if (ajustar_textura) {
      gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
      gl::AtualizaMatrizes();
    }
  }
  gl::MinimoCosLuz(0.0f);
}


void Entidade::DesenhaObjetoEntidadeProto(
    const EntidadeProto& proto, const VariaveisDerivadas& vd, ParametrosDesenho* pd) {
  DesenhaObjetoEntidadeProtoComMatrizes(
      proto, vd, pd,
      vd.matriz_modelagem, vd.matriz_modelagem_tijolo_base, vd.matriz_modelagem_tijolo_tela, vd.matriz_modelagem_tela_textura, vd.matriz_deslocamento_textura);
}

void Entidade::DesenhaArma(
    const DadosAtaque& da, const Posicao& posicao_acao, const Matrix4& matriz_acao, const ParametrosDesenho* pd) const {
  const auto& arma_tabelada = tabelas_.Arma(da.id_arma());
  const auto* modelo = vd_.m3d->Modelo(arma_tabelada.info_modelo_3d().id());
  if (modelo == nullptr) return;
  const auto& escala = arma_tabelada.info_modelo_3d().escala();
  const auto& translacao = arma_tabelada.info_modelo_3d().translacao();

  VLOG(3) << "desenhando " << da.id_arma();
  gl::MatrizEscopo salva_matriz;
  MontaMatriz(/*queda=*/true, /*acrobacia=*/true, /*transladar_z=*/true, proto_, vd_, pd);
  gl::Translada(posicao_acao.x() + translacao.x(), posicao_acao.y() + translacao.y(), posicao_acao.z() + translacao.z());
  gl::Escala(escala.x(), escala.y(), escala.z());
  gl::MultiplicaMatriz(matriz_acao.get());
  modelo->vbos_gravados.Desenha();
}

void Entidade::DesenhaArmas(ParametrosDesenho* pd) const {
  const DadosAtaque* dac = DadoCorrente(/*ignora_ataques_na_rodada=*/true);
  if (dac == nullptr) return;

  ParametrosDesenho pd_sem_texturas_de_frente = pd == nullptr ? ParametrosDesenho::default_instance() : *pd;
  pd_sem_texturas_de_frente.set_texturas_sempre_de_frente(false);
  if (dac->has_id_arma()) {
    DesenhaArma(*dac, PosicaoAcaoSemTransformacoes(), vd_.matriz_acao_principal, &pd_sem_texturas_de_frente);
    // Neste caso, sera a mesma arma dos dois lados.
    if (PossuiCategoria(CAT_ARMA_DUPLA, tabelas_.Arma(dac->id_arma()))) return;
  }
  const DadosAtaque* das = DadoCorrenteSecundario();
  // O da se refere ao primeiro ataque, caso a empunhadura seja MAO_BOA, implica 2 armas, desenha a secundaria tb.
  if (das != nullptr && das->has_id_arma()) {
    DesenhaArma(*das, PosicaoAcaoSecundariaSemTransformacoes(), vd_.matriz_acao_secundaria, &pd_sem_texturas_de_frente);
    return;
  }
  if (dac->empunhadura() == EA_ARMA_ESCUDO && !proto_.dados_defesa().id_escudo().empty()) {
    const auto* modelo = vd_.m3d->Modelo("shield");
    if (modelo != nullptr) {
      gl::Habilita(GL_TEXTURE_2D);
      if (proto_.dados_defesa().id_escudo().find("madeira") != std::string::npos) {
        gl::LigacaoComTextura(GL_TEXTURE_2D, vd_.texturas->Textura("wood.png"));
      } else {
        gl::LigacaoComTextura(GL_TEXTURE_2D, vd_.texturas->Textura("metal.png"));
      }
      const auto posicao = PosicaoAcaoSecundariaSemTransformacoes();
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(/*queda=*/true, /*acrobacia=*/true, /*transladar_z=*/true, proto_, vd_, &pd_sem_texturas_de_frente);
      gl::Translada(posicao.x(), posicao.y(), posicao.z());
      modelo->vbos_gravados.Desenha();
      gl::Desabilita(GL_TEXTURE_2D);
    }
  }
}

void Entidade::DesenhaDecoracoes(ParametrosDesenho* pd) {
  if ((pd->desenha_rotulo() && !proto_.rotulo().empty()) ||
    (pd->desenha_rotulo_especial() && !proto_.rotulo_especial().empty())) {
    gl::DesabilitaEscopo salva_luz(GL_LIGHTING);
    gl::MatrizEscopo salva_matriz;
    MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
    gl::Translada(0.0f, 0.0f, ALTURA * 1.5f + TAMANHO_BARRA_VIDA);
    bool desenhou_rotulo = false;
    if (pd->desenha_rotulo() && !proto_.rotulo().empty()) {
      gl::DesabilitaEscopo salva_nevoa(GL_FOG);
      gl::DesabilitaEscopo salva_oclusao(gl::OclusaoLigada, gl::Oclusao);
      if (gl::PosicaoRaster(0.0f, 0.0f, 0.0f)) {
        MudaCorAplicandoNevoa(COR_AMARELA, pd);
        gl::DesenhaString(StringSemUtf8(proto_.rotulo()));
        desenhou_rotulo = true;
      }
    }
    if (pd->desenha_rotulo_especial() && !proto_.rotulo_especial().empty()) {
      gl::DesabilitaEscopo salva_nevoa(GL_FOG);
      gl::DesabilitaEscopo salva_oclusao(gl::OclusaoLigada, gl::Oclusao);
      MudaCorAplicandoNevoa(COR_AMARELA, pd);
      if (gl::PosicaoRaster(0.0f, 0.0f, 0.0f)) {
        std::string rotulo(desenhou_rotulo ? std::string("\n") : std::string(""));
        for (const std::string& rotulo_especial : proto_.rotulo_especial()) {
          rotulo += rotulo_especial + "\n";
        }
        if (proto_.proxima_salvacao() != RS_FALHOU) {
          rotulo += "\nprox. salv.: ";
          switch (proto_.proxima_salvacao()) {
          case RS_MEIO:
            rotulo += "1/2";
            break;
          case RS_QUARTO:
            rotulo += "1/4";
            break;
          case RS_ANULOU:
            rotulo += "ANULA";
            break;
          default:
            rotulo += "VALOR INVALIDO";
          }
        }
        gl::DesenhaString(StringSemUtf8(rotulo));
      }
    }
  }

  if (proto_.tipo() != TE_ENTIDADE) {
    // Apenas entidades tem o resto das decorações.
    return;
  }
  DesenhaArmas(pd);
  // Disco da entidade.
  if (proto_.modelo_3d().id().empty() && proto_.info_textura().id().empty() && pd->entidade_selecionada()) {
    // Volta pro chao.
    gl::MatrizEscopo salva_matriz;
    MudaCor(proto_.cor());
    Matrix4 matriz_disco;
    matriz_disco.rotateZ(vd_.angulo_disco_selecao_graus);
    matriz_disco = vd_.matriz_modelagem_tijolo_base * matriz_disco;
    gl::MultiplicaMatriz(matriz_disco.get());
    gl::Escala(TAMANHO_LADO_QUADRADO, TAMANHO_LADO_QUADRADO, 1.0f);
    gl::HexagonoUnitario();
  }

  // Desenha a barra de vida.
  if (pd->desenha_barra_vida() && proto_.max_pontos_vida() > 0) {
    gl::MatrizEscopo salva_matriz;
    MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
    gl::Translada(0.0f, 0.0f, ALTURA * (proto_.achatado() ? 0.5f : 1.5f));
    // Total.
    {
      gl::MatrizEscopo salva_matriz;
      gl::Escala(0.2f, 0.2f, 1.0f);
      MudaCor(COR_VERMELHA);
      gl::CuboSolido(TAMANHO_BARRA_VIDA);
    }
    const int pontos_vida_corrente = PontosVida();
    const int pontos_vida_temporarios = PontosVidaTemporarios();
    const int pontos_vida_sem_temporarios = pontos_vida_corrente - pontos_vida_temporarios;
    // Corrente.
    float tamanho_barra_sem_temporarios = 0.0;
    if (pontos_vida_sem_temporarios > 0) {
      gl::MatrizEscopo salva_matriz;
      const float porcentagem = static_cast<float>(pontos_vida_sem_temporarios) / MaximoPontosVida();
      tamanho_barra_sem_temporarios = TAMANHO_BARRA_VIDA * porcentagem;
      const float delta = -TAMANHO_BARRA_VIDA_2 + (tamanho_barra_sem_temporarios / 2.0f);
      gl::Translada(0, 0, delta);
      gl::Escala(0.3f, 0.3f, porcentagem);
      gl::HabilitaEscopo habilita_offset(GL_POLYGON_OFFSET_FILL);
      gl::DesvioProfundidade(0, -25.0);
      MudaCor(COR_VERDE);
      gl::CuboSolido(TAMANHO_BARRA_VIDA);
    }
    // Temporarios.
    const int pontos_vida_temporarios_para_display = std::max(0, std::min(pontos_vida_corrente, pontos_vida_temporarios));
    if (pontos_vida_temporarios_para_display > 0) {
      gl::MatrizEscopo salva_matriz;
      // Se a entidade estiver negativa, os pontos temporarios nao podem ser maior que o corrente.
      float porcentagem = static_cast<float>(pontos_vida_temporarios_para_display) / MaximoPontosVida();
      float tamanho_barra = TAMANHO_BARRA_VIDA * porcentagem;
      float delta = -TAMANHO_BARRA_VIDA_2 + (tamanho_barra / 2.0f) + tamanho_barra_sem_temporarios;
      gl::Translada(0, 0, delta);
      gl::Escala(0.3f, 0.3f, porcentagem);
      gl::HabilitaEscopo habilita_offset(GL_POLYGON_OFFSET_FILL);
      gl::DesvioProfundidade(0, -25.0);
      MudaCor(COR_BRANCA);
      gl::CuboSolido(TAMANHO_BARRA_VIDA);
    }
  }

  // Eventos.
  if (pd->desenha_eventos_entidades()) {
    bool ha_evento = false;
    std::string descricao;
    for (auto& e : *proto_.mutable_evento()) {
      if (e.rodadas() == 0) {
        ha_evento = true;
        if (!e.descricao().empty()) {
          descricao += e.descricao() + "\n";
        } else {
          descricao += StringEfeito(e.id_efeito()) + "\n";
        }
      }
    }
    if (ha_evento) {
      // Eventos na quinta posicao da pilha (ja tem tabuleiro e entidades aqui).
      gl::TipoEscopo nomes_eventos(OBJ_EVENTO_ENTIDADE, OBJ_ENTIDADE);
      gl::CarregaNome(Id());
      gl::DesabilitaEscopo de(GL_LIGHTING);
      MudaCor(COR_AMARELA);
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
      gl::Translada(pd->desenha_barra_vida() && proto_.max_pontos_vida() > 0 ? 0.5f : 0.0f, 0.0f, ALTURA * 1.5f);
      gl::EsferaSolida(0.2f, 4, 2);
      gl::Translada(0.0f, 0.0f, 0.3f);
      gl::TroncoConeSolido(0, 0.2f, TAMANHO_BARRA_VIDA, 4, 1);
      gl::Translada(0.0f, 0.0f, TAMANHO_BARRA_VIDA);
      gl::EsferaSolida(0.2f, 4, 2);
      // Descricao (so quando nao for picking).
      if (!pd->has_picking_x() && !descricao.empty()) {
        gl::DesabilitaEscopo salva_nevoa(GL_FOG);
        gl::DesabilitaEscopo salva_oclusao(gl::OclusaoLigada, gl::Oclusao);
        gl::Translada(0.0f, 0.0f, 0.4f);
        if (gl::PosicaoRaster(0.0f, 0.0f, 0.0f)) {
          MudaCorAplicandoNevoa(COR_AMARELA, pd);
          gl::DesenhaString(StringSemUtf8(descricao), true  /*inverte vertical*/);
        }
      }
    }
    if (pd->iniciativa_corrente()) {
      gl::TipoEscopo nomes_eventos(OBJ_CONTROLE_VIRTUAL, OBJ_ENTIDADE);
      // Iniciativa.
      gl::CarregaNome(CONTROLE_PROXIMA_INICIATIVA);
      gl::DesabilitaEscopo de(GL_LIGHTING);
      MudaCor(pd->iniciativa_corrente_eh_efeito() ? COR_LARANJA : COR_BRANCA);
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
      float escala = 1.0f + sinf(vd_.angulo_disco_iniciativa_rad) * 0.05f;
      gl::Escala(escala, escala, escala);
      gl::Translada(0.0f, 0.0f, pd->desenha_barra_vida() ? ALTURA * 1.5f + TAMANHO_BARRA_VIDA * 1.2f: ALTURA * 1.5f);
      gl::TroncoConeSolido(0, 0.2f, TAMANHO_BARRA_VIDA, 4, 1);
      gl::Translada(0.0f, 0.0f, TAMANHO_BARRA_VIDA / 1.5f);
      gl::TroncoConeSolido(0, 0.2f, TAMANHO_BARRA_VIDA, 4, 1);
    }
  }
}

void Entidade::DesenhaEfeitos(ParametrosDesenho* pd) {
  if (!pd->desenha_efeitos_entidades()) {
    return;
  }
  for (const auto& efeito : proto_.evento()) {
    if (!efeito.has_id_efeito() || efeito.id_efeito() == EFEITO_INVALIDO) {
      continue;
    }
    DesenhaEfeito(pd, efeito, vd_.complementos_efeitos[efeito.id_efeito()]);
  }
  // Fumaca nao eh bem um efeito, mas eh chamado para translucido e nao translucido, sendo perfeito
  // para este caso. As decoracoes sao desenhadas junto com o objeto, e no caso solido, havera problema de ordem.
  // Aqui a chamada eh feita apos os solidos.
  if (!vd_.fumaca.emissoes.empty() && pd->has_alfa_translucidos()) {
    gl::Habilita(GL_TEXTURE_2D);
    gl::LigacaoComTextura(GL_TEXTURE_2D, (Tipo() == TE_FORMA && proto_.has_cor())? vd_.texturas->Textura("smoke_white.png") : vd_.texturas->Textura("smoke.png"));
    vd_.fumaca.vbo.Desenha();
    gl::Desabilita(GL_TEXTURE_2D);
  }
  if (!vd_.fogo.emissoes.empty() && pd->has_alfa_translucidos()) {
    gl::DesabilitaEscopo luz_escopo(GL_LIGHTING);
    gl::HabilitaEscopo textura_escopo(GL_TEXTURE_2D);
    gl::LigacaoComTextura(GL_TEXTURE_2D, vd_.texturas->Textura("fire_trans.png"));
    vd_.fogo.vbo.Desenha();
  }

  if (!vd_.bolhas.emissoes.empty() && pd->has_alfa_translucidos()) {
    vd_.bolhas.vbo.Desenha();
  }
}

void Entidade::DesenhaEfeito(ParametrosDesenho* pd, const EntidadeProto::Evento& efeito_proto, const ComplementoEfeito& complemento) {
  TipoEfeito efeito = static_cast<TipoEfeito>(efeito_proto.id_efeito());
  if (efeito == EFEITO_INVALIDO) {
    return;
  }
  switch (efeito) {
    case EFEITO_ESCUDO_ENTROPICO: {
      if (pd->has_alfa_translucidos()) return;
      const auto* modelo = vd_.m3d->Modelo("shield");
      gl::Habilita(GL_TEXTURE_2D);
      gl::LigacaoComTextura(GL_TEXTURE_2D, vd_.texturas->Textura("rainbow.png"));
      const auto posicao = PosicaoAcaoSecundariaSemTransformacoes();
      gl::MatrizEscopo salva_matriz;
      ParametrosDesenho pd_sem_texturas_de_frente;
      pd_sem_texturas_de_frente.set_texturas_sempre_de_frente(false);
      MontaMatriz(/*queda=*/true, /*acrobacia=*/true, /*transladar_z=*/true, proto_, vd_, &pd_sem_texturas_de_frente);
      gl::Translada(posicao.x(), posicao.y(), posicao.z());
      modelo->vbos_gravados.Desenha();
      gl::Desabilita(GL_TEXTURE_2D);
    }
    break;
    case EFEITO_FORMA_GASOSA: {
      if (!pd->has_alfa_translucidos()) return;
      // Este evento ocupa boa parte do personagem, fazer nao clicavel.
      const auto* nuvem = vd_.m3d->Modelo("cloud");
      if (nuvem == nullptr) return;
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
      gl::Translada(0, 0, TAMANHO_LADO_QUADRADO_2);
      gl::Escala(0.8f, 0.8f, 0.8f);
      Cor cor;
      cor.set_a(0.4f);
      MisturaPreNevoaEscopo blend_escopo(cor, pd);
      nuvem->vbos_gravados.Desenha();
    }
    break;
    case EFEITO_ENREDADO: {
      if (pd->has_alfa_translucidos()) return;
      // Este evento ocupa boa parte do personagem, fazer nao clicavel.
      const auto* rede = vd_.m3d->Modelo("builtin:piramide");
      if (rede == nullptr) return;
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
      gl::Escala(1.5f, 1.5f, 1.0f);
      rede->vbos_gravados.Desenha();
    }
    break;
    case EFEITO_SANTUARIO: {
      if (pd->has_alfa_translucidos()) return;
      const auto* aureola = vd_.m3d->Modelo("halo");
      if (aureola == nullptr) return;
      // Eventos na quinta posicao da pilha (ja tem tabuleiro e entidades aqui).
      gl::TipoEscopo nomes_eventos(OBJ_EVENTO_ENTIDADE, OBJ_ENTIDADE);
      gl::CarregaNome(Id());
      gl::DesabilitaEscopo de(GL_LIGHTING);
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
      // Hack para ajustar a aureola. O centro de gravidade dela eh um pouco desviado.
      gl::Translada(-0.1f, 0.0f, ALTURA * 1.5f);
      aureola->vbos_gravados.Desenha();
    }
    break;
    case EFEITO_FASCINADO: {
      if (pd->has_alfa_translucidos()) return;
      const auto* bola = vd_.m3d->Modelo("builtin:esfera");
      if (bola == nullptr) return;
      GLuint id_textura = pd->desenha_texturas() ?
          vd_.texturas->Textura("rainbow.png") : GL_INVALID_VALUE;
      gl::HabilitaEscopo textura_escopo(GL_TEXTURE_2D);
      if (id_textura != GL_INVALID_VALUE) {
        gl::LigacaoComTextura(GL_TEXTURE_2D, id_textura);
      }
      // Eventos na quinta posicao da pilha (ja tem tabuleiro e entidades aqui).
      gl::TipoEscopo nomes_eventos(OBJ_EVENTO_ENTIDADE, OBJ_ENTIDADE);
      gl::CarregaNome(Id());
      gl::DesabilitaEscopo de(GL_LIGHTING);
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
      gl::Roda(vd_.angulo_efeito_graus_1, 0.0f, 0.0f, 1.0f);
      gl::Translada(-0.2f, 0.0f, ALTURA * 1.2f);
      gl::Escala(0.2f, 0.2f, 0.2f);
      gl::Roda(vd_.angulo_efeito_graus_3, 1.0f, 0.0f, 0.0f);
      bola->vbos_gravados.Desenha();
    }
    break;
    case EFEITO_ENFEITICADO:
    case EFEITO_DOMINAR_PESSOA:
    case EFEITO_DOMINAR_ANIMAL:
    case EFEITO_CONFUSAO: {
      if (PossuiUmDosEventos({EFEITO_PROTECAO_CONTRA_MAL, EFEITO_PROTECAO_CONTRA_BEM, EFEITO_PROTECAO_CONTRA_CAOS, EFEITO_PROTECAO_CONTRA_ORDEM}, proto_)) return;
      if (pd->has_alfa_translucidos()) return;
      const auto* coracao = vd_.m3d->Modelo("heart");
      if (coracao == nullptr) return;
      // Eventos na quinta posicao da pilha (ja tem tabuleiro e entidades aqui).
      gl::TipoEscopo nomes_eventos(OBJ_EVENTO_ENTIDADE, OBJ_ENTIDADE);
      gl::CarregaNome(Id());
      gl::DesabilitaEscopo de(GL_LIGHTING);
      gl::MatrizEscopo salva_matriz;
      MontaMatriz(false  /*queda*/, /*acrobacia=*/false, true  /*z*/, proto_, vd_, pd);
      gl::Translada(0.0f, 0.0f, ALTURA * 1.5f);
      MisturaPreNevoaEscopo blend_escopo(CorParaProto(COR_VERMELHA), pd);
      coracao->vbos_gravados.Desenha();
    }
    break;
    case EFEITO_NUBLAR: {
      if (!pd->has_alfa_translucidos() || PossuiEvento(EFEITO_FOGO_DAS_FADAS, proto_)) {
        return;
      }
      // Desenha a entidade maior e translucida.
      gl::MatrizEscopo salva_matriz;
      auto* escala_efeito = pd->mutable_escala_efeito();
      escala_efeito->set_x(1.2f);
      escala_efeito->set_y(1.2f);
      escala_efeito->set_z(1.2f);
      MatrizesDesenho md = GeraMatrizesDesenho(proto_, vd_, pd);
      DesenhaObjetoEntidadeProtoComMatrizes(proto_, vd_, pd, md.modelagem, md.tijolo_base, md.tijolo_tela, md.tela_textura, md.deslocamento_textura);
      pd->clear_escala_efeito();
    }
    break;
    case EFEITO_DESLOCAMENTO: {
      if (!pd->has_alfa_translucidos() || PossuiEvento(EFEITO_FOGO_DAS_FADAS, proto_)) {
        return;
      }
      // Desenha a entidade maior e translucida.
      gl::MatrizEscopo salva_matriz;
      auto* escala_efeito = pd->mutable_escala_efeito();
      escala_efeito->set_x(1.5);
      escala_efeito->set_y(1.5);
      escala_efeito->set_z(1.5);
      MatrizesDesenho md = GeraMatrizesDesenho(proto_, vd_, pd);
      DesenhaObjetoEntidadeProtoComMatrizes(proto_, vd_, pd, md.modelagem, md.tijolo_base, md.tijolo_tela, md.tela_textura, md.deslocamento_textura);
      pd->clear_escala_efeito();
    }
    break;
    case EFEITO_REFLEXOS: {
      if (!pd->has_alfa_translucidos()) {
        // So desenha translucido.
        return;
      }
      if (efeito_proto.complementos().empty() || efeito_proto.complementos(0) <= 0) return;
      // Desenha a entidade maior e translucida.
      gl::MatrizEscopo salva_matriz;
      // TODO colocar o numero certo por complemento.
      const int num_imagens = !efeito_proto.complementos().empty() ? efeito_proto.complementos(0) : 3;
      const float inc_angulo_graus = 360.0f / num_imagens;
      for (int i = 0; i < num_imagens; ++i) {
        pd->mutable_rotacao_efeito()->set_z(i * inc_angulo_graus);
        pd->mutable_translacao_efeito()->set_x(1.0f);
        MatrizesDesenho md = GeraMatrizesDesenho(proto_, vd_, pd);
        DesenhaObjetoEntidadeProtoComMatrizes(proto_, vd_, pd, md.modelagem, md.tijolo_base, md.tijolo_tela, md.tela_textura, md.deslocamento_textura);
      }
      pd->clear_rotacao_efeito();
      pd->clear_translacao_efeito();
    }
    break;
    default:
      ;
  }
}

void Entidade::DesenhaLuz(ParametrosDesenho* pd) {
  if (!pd->iluminacao() || (!proto_.has_luz() && vd_.luz_acao.inicio.raio_m() <= 0)) {
    return;
  }
  if (!proto_.visivel() && !proto_.selecionavel_para_jogador() && !pd->modo_mestre()) {
    return;
  }

  gl::MatrizEscopo salva_matriz;
  Posicao pos = PosicaoLuz(pd);
  gl::Translada(pos.x(), pos.y(), pos.z());

  int id_luz = pd->luz_corrente();
  if (id_luz == 0 || id_luz >= pd->max_num_luzes()) {
    LOG_EVERY_N(WARNING, 1000) << "Limite de luzes alcançado: " << id_luz;
  } else {
    // Objeto de luz. O quarto componente indica que a luz é posicional.
    // Se for 0, a luz é direcional e os componentes indicam sua direção.
    GLfloat pos_luz[] = { 0, 0, 0, 1.0f };
    ent::Cor cor;
    if (proto_.luz().has_cor()) {
      cor = proto_.luz().cor();
    } else if (!vd_.luz_acao.inicio.has_raio_m()) {
      // Luz ligada sem cor, usa branco.
      cor.set_r(1.0f);
      cor.set_g(1.0f);
      cor.set_b(1.0f);
      cor.set_a(1.0f);
    } else {
      cor.set_r(0);
      cor.set_g(0);
      cor.set_b(0);
    }

    if (vd_.luz_acao.inicio.has_raio_m()) {
      CombinaCor(vd_.luz_acao.corrente.cor(), &cor);
    }

    // O raio usara o maior raio disponivel. Quando a luz nao tem raio, usa 6.0f como padrao.
    float raio = 0.0f;
    if (proto_.luz().has_raio_m()) {
      raio = proto_.luz().raio_m();
    } else if (vd_.luz_acao.inicio.raio_m() > raio) {
      raio = vd_.luz_acao.inicio.raio_m();
    }
    if (raio == 0.0f) {
      raio = 6.0f;
    }
    raio += sinf(vd_.angulo_disco_luz_rad) * 0.02f;

    float multiplicador_cor = 1.0f;
    if ((pd->tipo_visao() & VISAO_BAIXA_LUMINOSIDADE) != 0) {
      // O raio já é suficiente para aumentar a intensidade da luz pontual.
      raio *= 2.0;
    }
    gl::LuzPontual(id_luz, pos_luz, cor.r() * multiplicador_cor, cor.g() * multiplicador_cor, cor.b() * multiplicador_cor, raio);
    gl::Habilita(GL_LIGHT0 + id_luz);
    pd->set_luz_corrente(id_luz + 1);
  }
}

void Entidade::DesenhaAura(ParametrosDesenho* pd) {
  if (!proto_.visivel() && !pd->modo_mestre()) {
    return;
  }

  if (!pd->desenha_aura() || proto_.aura_m() == 0 ||
      (proto_.aura_mestre_apenas() && !pd->modo_mestre())) {
    return;
  }
  gl::MatrizEscopo salva_matriz;
  gl::Translada(X(), Y(), Z() + DeltaVoo(vd_));
  const auto& cor = proto_.cor();
  gl::MudaCor(cor.r(), cor.g(), cor.b(), cor.a() * 0.2f);
  float raio = std::max(1.0f, MultiplicadorTamanho()) * TAMANHO_LADO_QUADRADO_2;
  // A aura estende alem do tamanho da entidade.
  gl::EsferaSolida(proto_.aura_m() + raio, NUM_FACES, NUM_FACES);
}

}  // namespace ent
