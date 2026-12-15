#ifndef _WAIRPLANES_H_
#define _WAIRPLANES_H_

#include "WBase.h"

class QSqlTableModel;

class DirtyProxyModel;

namespace Ui
{
class WAirplanes;
}

class WAirplanes : public WBase
{
public:
  WAirplanes(QWidget *parent = nullptr);
  ~WAirplanes(void);

private:
  void setupHandlers(void);
  void setupModels(void);
  bool validate(void);
  void save(void);
  void add(void);
  void remove(void);
  void revert(void);
  void showRecord(int row);
  void clearForm(void);
  void setDirty(bool bDirty) override;

  Ui::WAirplanes *m_ui;
  QSqlTableModel *m_model;
  DirtyProxyModel *m_proxy;

  QString m_sSelectedId;
};

#endif // _WAIRPLANES_H_
