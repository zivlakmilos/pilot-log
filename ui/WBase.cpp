#include "WBase.h"

#include <QAction>
#include <QBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QToolBar>

static QAction *createAction(const QString &sIcon, const QString &sText, const QKeySequence &shortcut,
                             QWidget *parent)
{
  QAction *action = new QAction(QIcon(sIcon), sText, parent);
  if (!shortcut.isEmpty())
  {
    action->setShortcut(shortcut);
    action->setToolTip(QString("%1 (%2)").arg(sText, shortcut.toString(QKeySequence::NativeText)));
  }

  // Shortcuts only work while focus is inside this view, so open tabs don't compete for them
  action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
  parent->addAction(action);

  return action;
}

WBase::WBase(QWidget *parent) :
    QWidget(parent),
    m_bDirty(false)
{
  m_actNew = createAction(":/icons/new.svg", tr("New"), QKeySequence::New, this);
  m_actSave = createAction(":/icons/save.svg", tr("Save"), QKeySequence::Save, this);
  m_actDelete = createAction(":/icons/delete.svg", tr("Delete"), QKeySequence(), this);

  m_actSave->setEnabled(false);
  m_actDelete->setEnabled(false);

  m_tbRecord = new QToolBar(this);
  m_tbRecord->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  m_tbRecord->setIconSize(QSize(20, 20));
  m_tbRecord->addAction(m_actNew);
  m_tbRecord->addAction(m_actSave);
  m_tbRecord->addSeparator();
  m_tbRecord->addAction(m_actDelete);

  // Search box on the right side of the toolbar
  QWidget *spacer = new QWidget(m_tbRecord);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  m_tbRecord->addWidget(spacer);

  m_txtSearch = new QLineEdit(m_tbRecord);
  m_txtSearch->setPlaceholderText(tr("Search... (%1)").arg(QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText)));
  m_txtSearch->setClearButtonEnabled(true);
  m_txtSearch->setMaximumWidth(250);
  m_tbRecord->addWidget(m_txtSearch);
  connect(m_txtSearch, &QLineEdit::textChanged, this, &WBase::searchChanged);

  // Not on the toolbar, just a shortcut to jump into the search box
  m_actFind = createAction(QString(), tr("Find"), QKeySequence::Find, this);
  connect(m_actFind, &QAction::triggered, this,
          [&]()
          {
            m_txtSearch->setFocus();
            m_txtSearch->selectAll();
          });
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
  m_actSave->setEnabled(bDirty);
  emit dirtyChanged(bDirty);
}

void WBase::setupToolBar(void)
{
  QBoxLayout *layout = qobject_cast<QBoxLayout *>(this->layout());
  Q_ASSERT(layout);
  layout->insertWidget(0, m_tbRecord);
}

QToolBar *WBase::toolBar(void) const
{
  return m_tbRecord;
}

QAction *WBase::actionNew(void) const
{
  return m_actNew;
}

QAction *WBase::actionSave(void) const
{
  return m_actSave;
}

QAction *WBase::actionDelete(void) const
{
  return m_actDelete;
}
