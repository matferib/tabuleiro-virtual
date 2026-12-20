#include "ifg/qt/bonus_util.h"

// Este arquivo é apenas para evitar linker errors com Q_OBJECT em .h puros.

namespace ifg {
namespace qt {

ModeloBonus::~ModeloBonus() {}
TipoBonusDelegate::~TipoBonusDelegate() {}

void AbreDialogoBonus(QWidget* pai, ent::Bonus* bonus) {
  ifg::qt::Ui::DialogoBonus gerador;
  std::unique_ptr<QDialog> dialogo(new QDialog(pai));
  gerador.setupUi(dialogo.get());
  std::unique_ptr<QItemSelectionModel> delete_model(gerador.tabela_bonus->selectionModel());
  std::unique_ptr<ModeloBonus> modelo(new ModeloBonus(*bonus, gerador.tabela_bonus));
  gerador.tabela_bonus->setModel(modelo.get());
  gerador.tabela_bonus->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
  gerador.tabela_bonus->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
  gerador.tabela_bonus->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);

  lambda_connect(gerador.botao_adicionar_bonus, SIGNAL(clicked()), [&gerador, &modelo] () {
    const int linha = modelo->rowCount();
    modelo->insertRows(linha, 1, QModelIndex());
    gerador.tabela_bonus->selectRow(linha);
  });
  lambda_connect(gerador.botao_remover_bonus, SIGNAL(clicked()), [&gerador, &modelo] () {
    std::set<int, std::greater<int>> linhas;
    for (const QModelIndex& index : gerador.tabela_bonus->selectionModel()->selectedIndexes()) {
      linhas.insert(index.row());
    }
    for (int linha : linhas) {
      modelo->removeRows(linha, 1, QModelIndex());
    }
  });
  std::unique_ptr<QAbstractItemDelegate> delegado(
      new TipoBonusDelegate(gerador.tabela_bonus, modelo.get(), gerador.tabela_bonus));
  std::unique_ptr<QAbstractItemDelegate> delete_previous(gerador.tabela_bonus->itemDelegateForColumn(0));
  gerador.tabela_bonus->setItemDelegateForColumn(0, delegado.get());

  auto res = dialogo->exec();
  if (res == QDialog::Rejected) {
    return;
  }
  *bonus = modelo->ModeloParaBonus();
}

}  // namespace qt
}  // namespace ifg
