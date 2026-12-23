#include <algorithm>
#include <cmath>
#include <memory>
#include "ent/constantes.h"
#include "ent/entidade.h"
#include "ent/util.h"
#include "gltab/gl.h"
#include "log/log.h"
#include "m3d/m3d.h"


namespace ent {

void Entidade::InicializaForma(const ent::EntidadeProto& proto, VariaveisDerivadas* vd) {
}

void Entidade::AtualizaProtoForma(
    const ent::EntidadeProto& proto_original, const ent::EntidadeProto& proto_novo, VariaveisDerivadas* vd) {
#if 0
  if (proto_novo.sub_tipo() == TF_LIVRE) {
    if (!vd->vbos.empty()) {
      // Extrai o VBO da forma livre.
      try {
        vd->vbos = ExtraiVboForma(proto_novo, *vd, &ParametrosDesenho::default_instance());
        CorrigeVboRaiz(proto_novo, vd);
      } catch (...) {
        LOG(WARNING) << "Falha atualizando VBO de forma LIVRE, renderizacao sera custosa.";
        // sem VBO, vai desenhar na marra.
      }
    }
  }
#endif
}

gl::VbosNaoGravados Entidade::ExtraiVboForma(const ent::EntidadeProto& proto, const VariaveisDerivadas& vd, const ParametrosDesenho* pd, bool respeita_texturas, bool mundo) {
  gl::VbosNaoGravados vbos;
  switch (proto.sub_tipo()) {
    case TF_CIRCULO: {
      vbos.Concatena(gl::VboDisco(0.5f, 12));
    }
    break;
    case TF_CILINDRO: {
      vbos.Concatena(gl::VboCilindroSolido(0.5f  /*raio*/, 1.0f  /*altura*/, 12  /*fatias*/, 6  /*tocos*/));
      {
        gl::VboNaoGravado vbo_disco = gl::VboDisco(0.5f  /*raio*/, 12  /*fatias*/);
        vbo_disco.Escala(-1.0f, 1.0f, -1.0f);
        vbos.Concatena(vbo_disco);
      }
      gl::VboNaoGravado vbo_disco = gl::VboDisco(0.5f  /*raio*/, 12  /*fatias*/);
      vbo_disco.Translada(0.0f, 0.0f, 1.0f);
      vbos.Concatena(vbo_disco);
    }
    break;
    case TF_CONE: {
      vbos.Concatena(gl::VboConeSolido(0.5f/*raio*/, 1.0f  /*altura*/, 12  /*fatias*/, 6  /*tocos*/));
      {
        gl::VboNaoGravado vbo_disco = gl::VboDisco(0.5f  /*raio*/, 12  /*fatias*/);
        vbo_disco.Escala(-1.0f, 1.0f, -1.0f);
        vbos.Concatena(vbo_disco);
      }
    }
    break;
    case TF_CUBO: {
      vbos.Concatena(gl::VboCuboSolido(1.0f));
    }
    break;
    case TF_PIRAMIDE: {
      vbos.Concatena(gl::VboPiramideSolida(1.0f, 1.0f));
      {
        gl::VboNaoGravado vbo_base = gl::VboRetangulo(1.0f);
        vbo_base.Escala(-1.0f, 1.0f, -1.0f);
        vbos.Concatena(vbo_base);
      }
    }
    break;
    case TF_RETANGULO: {
      vbos.Concatena(gl::VboRetangulo(1.0f));
    }
    break;
    case TF_TRIANGULO: {
      vbos.Concatena(gl::VboTriangulo(1.0f));
    }
    break;
    case TF_ESFERA: {
      vbos.Concatena(gl::VboEsferaSolida(0.5f, 24, 12));
    }
    break;
    case TF_HEMISFERIO: {
      auto vbo = gl::VboHemisferioSolido(0.5f, 24, 12);
      vbo.Escala(1.0f, 1.0f, 2.0f);
      vbos.Concatena(vbo);
    }
    break;
    case TF_LIVRE: {
      // Livre eh um pouco diferente por causa da escala. Isso vai dar problema de se concatenar com
      // outros tipos de objeto. Por enquanto, fica assim.
      std::vector<std::pair<float, float>> v;
      for (const auto& p : proto.ponto()) {
        v.push_back(std::make_pair(p.x(), p.y()));
      }
      vbos.Concatena(gl::VboLivre(v, TAMANHO_LADO_QUADRADO * proto.escala().z()));
    }
    break;
    case TF_MODELO: {
      if (vd.m3d == nullptr) {
        LOG(ERROR) << "vd.m3d invalido";
        break;
      }
      const m3d::Modelo3d* m = vd.m3d->Modelo(proto.modelo_3d().id());
      if (m == nullptr) {
        LOG(ERROR) << "modelo invalido para: " << proto.modelo_3d().id();
        break;
      }
      vbos.Concatena(m->vbos_nao_gravados);
    }
    break;
    default:
      LOG(ERROR) << "Forma de desenho invalida";
      throw std::logic_error("Forma de desenho invalida");
  }
  if (proto.has_cor() || proto.sub_tipo() != TF_MODELO) {
    const auto& c = proto.cor();
    vbos.AtribuiCor(c.r(), c.g(), c.b(), c.a());
  }
  if (respeita_texturas && !proto.has_info_textura()) {
    vbos.AtribuiSemTextura();
  }
  if (mundo) {
    vbos.Multiplica(MontaMatrizModelagemForma(true, true, proto, vd, pd, true));
  }
  return vbos;
}

bool TipoForma2d(TipoForma tipo) {
  switch (tipo) {
    case TF_LIVRE:
    case TF_RETANGULO:
    case TF_CIRCULO:
    case TF_TRIANGULO:
      return true;
    default:
      return false;
  }
}

// static
Matrix4 Entidade::MontaMatrizModelagemForma(
    bool queda,
    bool transladar_z,  // nao usado, sempre true.
    const EntidadeProto& proto,
    const VariaveisDerivadas& vd,
    const ParametrosDesenho* pd,
    bool posicao_mundo) {
  Matrix4 matrix;
  if (proto.tipo() == TE_FORMA) {
    switch (proto.sub_tipo()) {
      case TF_CIRCULO:
        matrix.scale(proto.escala().x(), proto.escala().y(), 1.0f);
      break;
      case TF_CILINDRO: {
        // Aqui ignoro as transformacoes para os circulos que fecham o cilindro.
        matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
      }
      break;
      case TF_CONE: {
        // Mesma coisa que cilindro.
        matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
      }
      break;
      case TF_CUBO: {
        matrix.translate(0.0f, 0.0f, 0.5f);
        matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
      }
      break;
      case TF_PIRAMIDE: {
        matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
      }
      break;
      case TF_RETANGULO: {
        matrix.scale(proto.escala().x(), proto.escala().y(), 1.0f);
      }
      break;
      case TF_TRIANGULO: {
        matrix.scale(proto.escala().x(), proto.escala().y(), 1.0f);
        matrix.translate(0.0f, -proto.escala().y() / 2.0f, 0.0f);
      }
      break;
      case TF_ESFERA: {
        matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
      }
      break;
      case TF_HEMISFERIO: {
        matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
      }
      break;
      case TF_LIVRE:
        // nao faz nada, pois nao possui escala.
      break;
      case TF_MODELO: {
        // Mesma coisa que cilindro.
        matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
      }
      break;
      default:
        LOG(ERROR) << "Forma de desenho invalida";
    }
  } else {
    // Compostos.
    matrix.scale(proto.escala().x(), proto.escala().y(), proto.escala().z());
  }

  if (pd != nullptr && pd->has_translacao_efeito()) {
    const auto& te = pd->translacao_efeito();
    matrix.translate(te.x(), te.y(), te.z());
  }
  if (pd != nullptr && pd->has_rotacao_efeito()) {
    const auto& re = pd->rotacao_efeito();
    if (re.has_x()) {
      matrix.rotateX(re.x());
    } else if (re.has_y()) {
      matrix.rotateY(re.y());
    } else if (re.has_z()) {
      matrix.rotateZ(re.z());
    }
  }

  bool computar_queda = queda && (vd.angulo_disco_queda_graus > 0);
  if (computar_queda) {
    // Roda sobre o eixo X negativo para cair com a face para cima.
    matrix.rotateX(- vd.angulo_disco_queda_graus);
    // Roda pra direcao de queda.
    const auto& dq = proto.direcao_queda();
    if (dq.x() != 0.0f || dq.y() != 0) {
      // Como a queda é sobre o eixo X, subtrai 90 para a direcao ficar certa.
      float direcao_queda_graus = VetorParaRotacaoGraus(dq) - 90.0f;
      matrix.rotateZ(direcao_queda_graus);
    }
  }

  if (posicao_mundo) {
    if (pd != nullptr && pd->has_escala_efeito()) {
      const auto& ee = pd->escala_efeito();
      matrix.scale(ee.x(), ee.y(), ee.z());
    }

    if (!computar_queda) {
      matrix.rotateX(proto.rotacao_x_graus());
      matrix.rotateY(proto.rotacao_y_graus());
      matrix.rotateZ(proto.rotacao_z_graus());
    }
    if (proto.elasticidade_vento() > 0.0f) {
      Matrix4 shear(1.0f, 0.0f, 0.0f, 0.0f,
                    0.0f, 1.0f, 0.0f, 0.0f,
                    vd.vetor_vento.x, vd.vetor_vento.y, 1.0f, 0.0f,
                    0.0f, 0.0f, 0.0f, 1.0f);
      matrix = shear * matrix;
    }
    const auto& pos = proto.pos();
    matrix.translate(pos.x(), pos.y(), pos.z());
  }
  return matrix;
}

void Entidade::DesenhaObjetoFormaProto(const EntidadeProto& proto,
                                       const VariaveisDerivadas& vd,
                                       ParametrosDesenho* pd) {
  AjustaCor(proto, pd, AplicaAlfaTranslucidos::NAO_APLICAR_SE_TRANSLUCIDO);
  bool usar_textura = pd->desenha_texturas() && !proto.info_textura().id().empty() &&
                      (proto.sub_tipo() == TF_CUBO || proto.sub_tipo() == TF_CIRCULO || proto.sub_tipo() == TF_PIRAMIDE ||
                       proto.sub_tipo() == TF_RETANGULO || proto.sub_tipo() == TF_TRIANGULO || proto.sub_tipo() == TF_ESFERA ||
                       proto.sub_tipo() == TF_CILINDRO || proto.sub_tipo() == TF_CONE || proto.sub_tipo() == TF_HEMISFERIO || proto.sub_tipo() == TF_LIVRE);
  GLuint id_textura = usar_textura ? vd.texturas->Textura(proto.info_textura().id()) : GL_INVALID_VALUE;

  if (id_textura != GL_INVALID_VALUE) {
    gl::TexturaBump(proto.info_textura().textura_bump() != 0);
    if (proto.info_textura().textura_bump() != 0) {
      gl::UnidadeTextura(gl::UNITEX_BUMP);
      gl::Habilita(GL_TEXTURE_2D);
      gl::LigacaoComTextura(GL_TEXTURE_2D, id_textura);
      GLuint id_albedo = vd.texturas->Textura(TexturaAlbedo(proto.info_textura().id()));
      if (id_albedo == GL_INVALID_VALUE) {
        id_albedo = vd.texturas->Textura("white.png");
      }
      float periodo_s = static_cast<float>(proto.info_textura().periodo_s());
      GLint param = GL_REPEAT;
      if (proto.info_textura().has_modo_textura() || periodo_s > 0) {
        param = periodo_s > 0.0 ? GL_REPEAT : proto.info_textura().modo_textura();
        gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
        if (vd.matriz_deslocamento_textura != Matrix4()) {
          gl::MultiplicaMatriz(vd.matriz_deslocamento_textura.get());
        } else {
          gl::CarregaIdentidade();
        }
        gl::AtualizaMatrizes();
      } else {
        gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
        gl::CarregaIdentidade();
        gl::AtualizaMatrizes();
      }
      // Parametros sao acoplados a unidade de textura, entao deve ser setado as duas.
      gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, param);
      gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, param);

      gl::UnidadeTextura(gl::UNITEX_TEX);
      gl::Habilita(GL_TEXTURE_2D);
      gl::LigacaoComTextura(GL_TEXTURE_2D, id_albedo);
      // Aqui seta na segunda tb.
      gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, param);
      gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, param);
    } else {
      gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
      gl::CarregaIdentidade();
      gl::AtualizaMatrizes();
      gl::UnidadeTextura(gl::UNITEX_TEX);
      gl::Habilita(GL_TEXTURE_2D);
      gl::LigacaoComTextura(GL_TEXTURE_2D, id_textura);
      if (proto.info_textura().modo_textura() == GL_REPEAT) {
        GLint param = GL_REPEAT;
        gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
        if (vd.matriz_deslocamento_textura != Matrix4()) {
          gl::MultiplicaMatriz(vd.matriz_deslocamento_textura.get());
        } else {
          gl::CarregaIdentidade();
        }
        gl::AtualizaMatrizes();
        gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, param);
        gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, param);
      } else {
        gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
        gl::CarregaIdentidade();
        gl::AtualizaMatrizes();
      }
    }
  }

  gl::MatrizEscopo salva_matriz(gl::MATRIZ_MODELAGEM);
  gl::MultiplicaMatriz(vd.matriz_modelagem.get());

  switch (proto.sub_tipo()) {
    case TF_CILINDRO: {
      gl::HabilitaEscopo habilita_normalizacao(GL_NORMALIZE);
      gl::DesenhaVboGravado(g_vbos[VBO_CILINDRO_FECHADO]);
    }
    break;
    case TF_CONE: {
      gl::HabilitaEscopo habilita_normalizacao(GL_NORMALIZE);
      gl::DesenhaVboGravado(g_vbos[VBO_CONE_FECHADO]);
    }
    break;
    case TF_CUBO: {
      gl::HabilitaEscopo habilita_normalizacao(GL_NORMALIZE);
      gl::DesenhaVboGravado(g_vbos[VBO_CUBO]);
    }
    break;
    case TF_CIRCULO: {
      gl::DesenhaVboGravado(g_vbos[VBO_DISCO]);
    }
    break;
    case TF_PIRAMIDE: {
      gl::HabilitaEscopo habilita_normalizacao(GL_NORMALIZE);
      gl::DesenhaVboGravado(g_vbos[VBO_PIRAMIDE_FECHADA]);
    }
    break;
    case TF_RETANGULO: {
      gl::DesenhaVboGravado(g_vbos[VBO_RETANGULO]);
    }
    break;
    case TF_TRIANGULO: {
      gl::DesenhaVboGravado(g_vbos[VBO_TRIANGULO]);
    }
    break;
    case TF_ESFERA: {
      gl::HabilitaEscopo habilita_normalizacao(GL_NORMALIZE);
      gl::DesenhaVboGravado(g_vbos[VBO_ESFERA]);
    }
    break;
    case TF_HEMISFERIO: {
      gl::HabilitaEscopo habilita_normalizacao(GL_NORMALIZE);
      gl::DesenhaVboGravado(g_vbos[VBO_HEMISFERIO]);
    }
    break;
    case TF_LIVRE: {
      // Usar stencil nos dois casos (transparente ou solido) para que a cor do AjustaCor funcione.
      // caso contrario, ao atualizar a cor do desenho livre, o VBO tera que ser regerado.
      // Para picking, deve-se ignorar o stencil tb.
      bool usar_stencil = !pd->desenha_mapa_sombras() && !pd->desenha_mapa_oclusao() && !pd->has_picking_x();
      if (usar_stencil) {
        LigaStencil();
      }
      //vd.vbos_nao_gravados.Desenha();
      vd.vbos_gravados.Desenha();
      if (usar_stencil) {
        float xi, yi, xs, ys;
        LimitesLinha3d(proto.ponto(), TAMANHO_LADO_QUADRADO * proto.escala().z(), &xi, &yi, &xs, &ys);
        //LOG_EVERY_N(INFO, 100) << "Limites: xi: " << xi << ", yi: " << yi << ", xs: " << xs << ", ys: " << ys;
        DesenhaStencil3d(xi, yi, xs, ys);
      }
    }
    break;
    case TF_MODELO: {
      const auto* modelo = vd.m3d->Modelo(proto.modelo_3d().id());
      if (modelo != nullptr) {
        modelo->vbos_gravados.Desenha();
      }
    }
    break;
    default: ;
  }
  if (id_textura != GL_INVALID_VALUE) {
    if (proto.info_textura().has_modo_textura()) {
      gl::MatrizEscopo salva_matriz_textura(gl::MATRIZ_AJUSTE_TEXTURA);
      gl::AtualizaMatrizes();
      gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      gl::ParametroTextura(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    gl::LigacaoComTextura(GL_TEXTURE_2D, id_textura);
    gl::Desabilita(GL_TEXTURE_2D);
  }

  gl::TexturaBump(false);
  gl::UnidadeTextura(gl::UNITEX_BUMP);
  gl::Desabilita(GL_TEXTURE_2D);
  gl::UnidadeTextura(gl::UNITEX_TEX);
  gl::Desabilita(GL_TEXTURE_2D);
}

// static
bool Entidade::EhForma3d(const EntidadeProto& forma) {
  switch (forma.sub_tipo()) {
    case TF_CILINDRO:
    case TF_CONE:
    case TF_CUBO:
    case TF_ESFERA:
    case TF_PIRAMIDE:
    case TF_HEMISFERIO:
    case TF_MODELO:
      return true;
    case TF_CIRCULO:
    case TF_RETANGULO:
    case TF_TRIANGULO:
    case TF_LIVRE:
      return false;
    case TipoForma_INT_MIN_SENTINEL_DO_NOT_USE_:
      ABSL_FALLTHROUGH_INTENDED;
    case TipoForma_INT_MAX_SENTINEL_DO_NOT_USE_:
      ABSL_FALLTHROUGH_INTENDED;
    default:
      LOG(ERROR) << "Compilador feliz: nao deveria chegar aqui Entidade::EhForma3d: " << forma.sub_tipo();
      return false;
  }
}

// static
Entidade::MatrizesDesenho Entidade::GeraMatrizesDesenhoForma(const EntidadeProto& proto, const VariaveisDerivadas& vd, const ParametrosDesenho* pd) {
  MatrizesDesenho md;
  Matrix4 matriz_modelagem_geral = MontaMatrizModelagem(true, true, true, proto, vd, pd);
  md.modelagem = matriz_modelagem_geral * Matrix4().rotateZ(vd.angulo_rotacao_textura_graus);

  Matrix4 m;
  if (proto.info_textura().direcao_circular()) {
    m.translate(-0.5f, -0.5f, 0.0f);
    // Usa a direcao para indicar sentido de rotacao.
    m.rotateZ((proto.info_textura().direcao_graus() >= 0.0f ? -1.0f : 1.0f) * vd.angulo_textura_rad * RAD_PARA_GRAUS);
    m.scale(proto.escala().x() / proto.info_textura().escala_x(), proto.escala().y() / proto.info_textura().escala_y(), 1.0f);
    m.translate(0.5f, 0.5f, 0.0f);
  } else {
    m.rotateZ(static_cast<float>(-proto.info_textura().direcao_graus()));
    m.translate(proto.info_textura().translacao_x(), proto.info_textura().translacao_y() + vd.deslocamento_textura, 0.0f);
    // Como temos 3 dimensoes, mas a textura é mapeada em duas, vamos assumir os dois maiores lados como os principais para fazer a escala.
    if (EhForma3d(proto)) {
      enum class Eixo {
        X, Y, Z
      };
      Eixo maior_eixo = Eixo::X, segundo_maior_eixo = Eixo::X;
      float maior = proto.escala().x(), segundo_maior = proto.escala().x();
      float maior_escala = std::max(proto.info_textura().escala_x(), proto.info_textura().escala_y());
      float menor_escala = std::min(proto.info_textura().escala_x(), proto.info_textura().escala_y());
      if (proto.escala().y() > maior) {
        maior = proto.escala().y();
        maior_eixo = Eixo::Y;
      }
      else {
        segundo_maior = proto.escala().y();
        segundo_maior_eixo = Eixo::Y;
      }
      if (proto.escala().z() > maior) {
        segundo_maior = maior;
        maior = proto.escala().z();
        segundo_maior_eixo = maior_eixo;
        maior_eixo = Eixo::Z;
      }
      else if (proto.escala().z() > segundo_maior) {
        segundo_maior = proto.escala().z();
        segundo_maior_eixo = Eixo::Z;
      }

      if (maior_eixo == Eixo::X && segundo_maior_eixo == Eixo::Y) {
        m.scale(maior / maior_escala, segundo_maior / menor_escala, 1.0f);
      }
      else if (maior_eixo == Eixo::X && segundo_maior_eixo == Eixo::Z) {
        m.scale(maior / maior_escala, segundo_maior / menor_escala, 1.0f);
      }
      else if (maior_eixo == Eixo::Y && segundo_maior_eixo == Eixo::X) {
        m.scale(segundo_maior / menor_escala, maior / maior_escala, 1.0f);
      }
      else if (maior_eixo == Eixo::Y && segundo_maior_eixo == Eixo::Z) {
        m.scale(maior / maior_escala, segundo_maior / menor_escala, 1.0f);
      }
      else if (maior_eixo == Eixo::Z && segundo_maior_eixo == Eixo::X) {
        m.scale(segundo_maior / menor_escala, maior / maior_escala, 1.0f);
      }
      else if (maior_eixo == Eixo::Z && segundo_maior_eixo == Eixo::Y) {
        m.scale(segundo_maior / menor_escala, maior / maior_escala, 1.0f);
      }
    }
    else {
      m.scale(proto.escala().x() / proto.info_textura().escala_x(), proto.escala().y() / proto.info_textura().escala_y(), 1.0f);
    }
  }
  md.deslocamento_textura = m;
  return md;
}

}  // namespace ent
