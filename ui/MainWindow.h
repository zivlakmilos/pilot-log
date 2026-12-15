#ifndef _MAIN_WINDOW_H_
#define _MAIN_WINDOW_H_

#include <QMap>
#include <QString>

#include <SARibbon.h>

#include "WBase.h"

class QAction;
class QCloseEvent;
class QTabWidget;

class MainWindow : public SARibbonMainWindow
{
  Q_OBJECT

public:
  MainWindow(QWidget *parent = nullptr);
  virtual ~MainWindow(void);

protected:
  void closeEvent(QCloseEvent *event) override;

private:
  struct Tab
  {
    int index;
    WBase *widget;
  };

  void setupActions(void);
  void setupRibbon(void);
  void setupUi(void);
  void setupHandlers(void);
  void readSettings(void);
  void writeSettings(void);

  template <typename T>
  void showTab(QString sKey, QString sTitle)
  {
    if (m_tabs.contains(sKey))
    {
      m_twCentralWidget->setCurrentIndex(m_tabs[sKey].index);
      return;
    }

    T *frm = new T(this);
    int idx = m_twCentralWidget->addTab(frm, sTitle);
    m_twCentralWidget->setCurrentIndex(idx);
    m_tabs[sKey] = {idx, frm};

    connect(frm, &WBase::dirtyChanged,
            [this, sKey, sTitle](bool bDirty)
            {
              if (!m_tabs.contains(sKey))
              {
                return;
              }

              int idx = m_tabs[sKey].index;
              if (bDirty)
              {
                m_twCentralWidget->setTabText(idx, sTitle + "*");
              }
              else
              {
                m_twCentralWidget->setTabText(idx, sTitle);
              }
            });

    connect(frm, &WBase::statusMessage, this, &MainWindow::showStatusMessage);
  }

  void showStatusMessage(const QString &sMessage);

  QAction *m_actLog;
  QAction *m_actPilot;
  QAction *m_actInstructors;
  QAction *m_actAirplanes;
  QAction *m_actQuit;

  QTabWidget *m_twCentralWidget;

  QMap<QString, Tab> m_tabs;
};

#endif // _MAIN_WINDOW_H_
