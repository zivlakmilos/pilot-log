#ifndef _WBASE_H_
#define _WBASE_H_

#include <QWidget>

class QAction;
class QLineEdit;
class QToolBar;

class WBase : public QWidget
{
  Q_OBJECT;

public:
  WBase(QWidget *parent = nullptr);
  virtual ~WBase(void);

  bool isDirty(void) const;
  bool confirmDiscard(void);

protected:
  virtual void setDirty(bool bDirty);

  // Puts the record toolbar at the top of the view; call after setupUi()
  void setupToolBar(void);

  QToolBar *toolBar(void) const;
  QAction *actionNew(void) const;
  QAction *actionSave(void) const;
  QAction *actionDelete(void) const;

private:
  bool m_bDirty;

  QToolBar *m_tbRecord;
  QAction *m_actNew;
  QAction *m_actSave;
  QAction *m_actDelete;
  QAction *m_actFind;
  QLineEdit *m_txtSearch;

signals:
  void dirtyChanged(bool bDirty);
  void statusMessage(const QString &sMessage);
  void searchChanged(const QString &sText);
};

#endif // _WBASE_H_
