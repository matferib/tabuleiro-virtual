/** @file main.cpp o inicio de tudo. Responsavel por instanciar a interface grafica principal. */

#if ANDROID
#include <android_native_app_glue.h>
#endif

#include <iostream>
#include <memory>
#include <stdexcept>

#include <QtCore/QDir>
#include <QtCore/QLocale>
#include <QtCore/Qt>
#include <QtGui/QSurfaceFormat>
#include <QtWidgets/QApplication>
#include <boost/asio.hpp>
#include <boost/dll.hpp>
#include <boost/filesystem.hpp>

#include "absl/flags/flag.h"
#include "absl/strings/match.h"
#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"
#include "arq/arquivo.h"
#include "ent/tabelas.h"
#include "ent/tabuleiro.h"
#include "ent/tabuleiro_interface.h"
#include "ent/util.h"
#include "ifg/qt/principal.h"
#include "ifg/tecladomouse.h"
#include "ifg/qt/qt_interface.h"
#include "m3d/m3d.h"
#include "net/cliente.h"
#include "net/servidor.h"
#include "ntf/notificacao.h"
#include "log/log.h"
#include "som/som.h"
#include "tex/texturas.h"

ABSL_FLAG(bool, debug_opengl, false, "Se verdadeiro, cria o debugger de OpenGL. Necessario para renderdoc.");

using namespace std;

#if 0
// Para capturar excecoes do QT.
class MyApp : public QApplication {
 public:
  MyApp(int& argc, char** argv) : QApplication(argc, argv) {}
  bool notify(QObject* receiver, QEvent* event) {
    try {
      return QApplication::notify(receiver, event);
    } catch (const std::exception& e) {
      receiver->dumpObjectInfo();
      LOG(INFO) << "exception: " << e.what();
    }
    return false;
  }
};
#endif

namespace {
void CarregaConfiguracoes(ent::OpcoesProto* proto) {
  try {
    arq::LeArquivoAsciiProto(arq::TIPO_CONFIGURACOES, "configuracoes.asciiproto", proto);
    LOG(INFO) << "Carregando opcoes de arquivo: ";
  } catch (...) {
    proto->CopyFrom(ent::OpcoesProto::default_instance());
    LOG(INFO) << "Carregando opcoes padroes.";
  }
  if (!proto->has_iluminacao_por_pixel()) {
    proto->set_iluminacao_por_pixel(true);
  }
  LOG(INFO) << "Opcoes iniciais: " << proto->ShortDebugString();
}

QSurfaceFormat Formato(int amostras) {
  QSurfaceFormat formato;
  formato.setVersion(2, 1);
  // Caso contrario, o skip falha e o resize da biziu.
  formato.setSwapBehavior(QSurfaceFormat::SingleBuffer);
  formato.setSwapInterval(0);  // vsync off
  formato.setRedBufferSize(8);
  formato.setGreenBufferSize(8);
  formato.setBlueBufferSize(8);
  // Nao faca isso! Isso aqui deixara a janela transparente, quebrando a transparencia.
  //formato.setAlphaBufferSize(8);
  //formato.setDepthBufferSize(24);
  //formato.setStencilBufferSize(1);
  formato.setRenderableType(QSurfaceFormat::OpenGL);
  formato.setSamples(amostras);
  if (absl::GetFlag(FLAGS_debug_opengl)) {
    formato.setOption(QSurfaceFormat::DebugContext); // Essencial!
  }
  formato.setProfile(QSurfaceFormat::NoProfile);
  return formato;
}

class SomEscopo {
 public:
  SomEscopo(const ent::OpcoesProto& opcoes) { som::Inicia(opcoes); }
  ~SomEscopo() { som::Finaliza(); }
};

}  // namespace

#if ANDROID
extern "C" {
void android_main(struct android_app* state) {
  int argc = 0;
  char* argv[] = {};
#else
int main(int argc, char** argv) {
#endif

#if USAR_GLOG
  meulog::Inicializa(argc, argv);
#endif
  LOG(INFO) << "Iniciando programa: LOG LIGADO";

  // Arq::Inicializa tem que vir antes, porque os outros leem varias coisas de arquivos.
#if ANDROID
  arq::Inicializa(state->activity->env, state->activity->assetManager, state->activity->internalDataPath);
#else
  // Nao podemos usar o dir do QT, pq ele o surface depende das opções do usuário.
  boost::filesystem::path exe_path = boost::dll::program_location();
  boost::filesystem::path app_dir = exe_path.parent_path();
  LOG(INFO) << "Diretório da aplicação: " << app_dir.string();
  arq::Inicializa(app_dir.string());
#endif

  // Com arquivo inicializado, podemos ler as opções.
  ent::OpcoesProto opcoes;
  CarregaConfiguracoes(&opcoes);

  QSurfaceFormat::setDefaultFormat(Formato(opcoes.amostras_anti_aliasing()));
  QApplication q_app(argc, argv);
  QDir dir(QCoreApplication::applicationDirPath());
#if WIN32
  q_app.setStyle("Fusion");
#endif


  if (opcoes.desabilitar_retina()) {
    QCoreApplication::setAttribute(Qt::AA_DisableHighDpiScaling);
  }

  boost::asio::io_service servico_io;
  net::Sincronizador sincronizador(&servico_io);
  ntf::CentralNotificacoes central;
  ent::Tabelas tabelas(&central);
  net::Servidor servidor(&sincronizador, &central);
  net::Cliente cliente(&sincronizador, &central);
  tex::Texturas texturas(&central);
  m3d::Modelos3d modelos3d(&central);
  ent::Tabuleiro tabuleiro(opcoes, tabelas, &texturas, &modelos3d, &central);
  ifg::TratadorTecladoMouse teclado_mouse(&central, &tabuleiro);
  //ent::InterfaceGraficaOpengl guiopengl(tabelas, &teclado_mouse, &tabuleiro, &central);
  //tabuleiro.AtivaInterfaceOpengl(&guiopengl);

  std::unique_ptr<ifg::qt::Principal> p(
      ifg::qt::Principal::Cria(&q_app, tabelas, &tabuleiro, &modelos3d, &texturas, &teclado_mouse, &central));
  // Deve ser iniciado apos o QT.
  SomEscopo som(tabuleiro.Opcoes());
  ifg::qt::InterfaceGraficaQt igqt(tabelas, p.get(), &teclado_mouse, &tabuleiro, &central);
  bool tentou_carregar = false;
  for (int i = 1; i < argc; ++i) {
    if (argv[i][0] == '-') continue;
    // Carrega o tabuleiro.
    auto n = ntf::NovaNotificacao(ntf::TN_DESERIALIZAR_TABULEIRO);
    std::string nome(argv[i]);
    if (!absl::StrContains(nome, "://")) {
      // Tabuleiros estaticos devem começar com estatico://. Por padrão, carregamos dinamicos.
      nome = absl::StrCat("dinamico://", nome);
    }
    n->set_endereco(nome);
    central.AdicionaNotificacao(n.release());
    LOG(INFO) << "Carregando: " << nome;
    tentou_carregar = true;
    break;
  }
  if (!tentou_carregar) {
    LOG(INFO) << "Iniciando sem tabuleiro carregado, argc: " << argc;
  }
  // As vezes o carregamento falha por diretorios errados. Conferir se tabela carregou (pois nao da erro apos construcao).
  if (tabelas.todas().tabela_classes().info_classes().empty()) {
    central.AdicionaNotificacao(ntf::NovaNotificacaoErro(
          absl::StrFormat(
            "%s: %s", "Erro carregando tabelas, caminho: ", dir.absolutePath().toStdString().c_str())));
  }

  try {
    p->Executa();
  }
  catch (exception& e) {
    std::cerr << e.what() << std::endl;
#if ANDROID
    return;
#else
    return 1;
#endif
  }
#if ANDROID
  return;
#else
  ent::ImprimeDadosRolados();
  return 0;
#endif
}

#if ANDROID
}  // extern C
#endif
