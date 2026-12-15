#ifndef _WBASE_H_
#define _WBASE_H_

#include <QWidget>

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

private:
  bool m_bDirty;

signals:
  void dirtyChanged(bool bDirty);
  void statusMessage(const QString &sMessage);
};

#endif // _WBASE_H_
