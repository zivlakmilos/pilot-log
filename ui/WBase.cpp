#include "WBase.h"

#include <QMessageBox>

WBase::WBase(QWidget *parent) :
    QWidget(parent),
    m_bDirty(false)
{
}

WBase::~WBase(void)
{
}

bool WBase::isDirty(void) const
{
  return m_bDirty;
}

bool WBase::confirmDiscard(void)
{
  if (!m_bDirty)
  {
    return true;
  }

  return QMessageBox::question(this, tr("Changes not saved"),
                               tr("Changes are not saved and will be discarded. Are you sure you want to continue?")) ==
         QMessageBox::Yes;
}

void WBase::setDirty(bool bDirty)
{
  m_bDirty = bDirty;
  emit dirtyChanged(bDirty);
}
