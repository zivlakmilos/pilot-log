#ifndef _WINSTRUCTORS_H_
#define _WINSTRUCTORS_H_

#include "WBase.h"

class QSqlTableModel;

class DirtyProxyModel;
class SearchProxyModel;

namespace Ui
{
class WInstructors;
}

class WInstructors : public WBase
{
public:
  WInstructors(QWidget *parent = nullptr);
  ~WInstructors(void);

private:
  void setupHandlers(void);
  void setupModels(void);
  bool validate(void);
  void save(void);
  void add(void);
  void remove(void);
  void revert(void);
  void search(const QString &sText);
  int findModelRow(const QString &sId);
  int toViewRow(int modelRow) const;
  void showRecord(int row);
  void clearForm(void);
  void setDirty(bool bDirty) override;

  Ui::WInstructors *m_ui;
  QSqlTableModel *m_model;
  DirtyProxyModel *m_proxy;
  SearchProxyModel *m_search;

  QString m_sSelectedId;
};

#endif // _WINSTRUCTORS_H_
