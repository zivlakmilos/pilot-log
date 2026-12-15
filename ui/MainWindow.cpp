#include "MainWindow.h"

#include <QtWidgets>

#include "WAirplanes.h"
#include "WInstructors.h"

MainWindow::MainWindow(QWidget *parent) :
    SARibbonMainWindow(parent,
                       SARibbonMainWindowStyleFlag::UseRibbonMenuBar | SARibbonMainWindowStyleFlag::UseRibbonFrame)
{
  setupActions();
  setupRibbon();
  setupUi();
  setupHandlers();
  readSettings();
}

MainWindow::~MainWindow(void)
{
}

void MainWindow::closeEvent(QCloseEvent *event)
{
  for (const Tab &tab : m_tabs)
  {
    if (!tab.widget->isDirty())
    {
      continue;
    }

    // Show the tab so the user knows which changes the question is about
    m_twCentralWidget->setCurrentIndex(tab.index);
    if (!tab.widget->confirmDiscard())
    {
      event->ignore();
      return;
    }
  }

  writeSettings();
  SARibbonMainWindow::closeEvent(event);
}

void MainWindow::readSettings(void)
{
  // Explicit names so the file is ~/.config/pilot-log/pilot-log.conf; setting an organization
  // name on the application instead would also move the data directory
  QSettings settings(QCoreApplication::applicationName(), QCoreApplication::applicationName());

  QByteArray geometry = settings.value("mainWindow/geometry").toByteArray();
  if (geometry.isEmpty() || !restoreGeometry(geometry))
  {
    // First start: a comfortable size that still fits small screens, centered
    QRect available = screen()->availableGeometry();
    resize(QSize(1280, 800).boundedTo(available.size() * 0.9));
    move(available.center() - rect().center());
  }

  ribbonBar()->setMinimumMode(settings.value("mainWindow/ribbonMinimized", false).toBool());
}

void MainWindow::writeSettings(void)
{
  QSettings settings(QCoreApplication::applicationName(), QCoreApplication::applicationName());
  settings.setValue("mainWindow/geometry", saveGeometry());
  settings.setValue("mainWindow/ribbonMinimized", ribbonBar()->isMinimumMode());
}

void MainWindow::setupActions(void)
{
  m_actLog = new QAction(QIcon(":/icons/log.svg"), tr("Log"), this);
  m_actLog->setStatusTip(tr("Open flight log"));
  m_actLog->setEnabled(false);

  m_actPilot = new QAction(QIcon(":/icons/pilot.svg"), tr("Pilot"), this);
  m_actPilot->setStatusTip(tr("Edit pilot details"));
  m_actPilot->setEnabled(false);

  m_actInstructors = new QAction(QIcon(":/icons/instructors.svg"), tr("Instructors"), this);
  m_actInstructors->setStatusTip(tr("Manage instructors"));

  m_actAirplanes = new QAction(QIcon(":/icons/airplanes.svg"), tr("Airplanes"), this);
  m_actAirplanes->setStatusTip(tr("Manage airplanes"));

  m_actQuit = new QAction(QIcon::fromTheme(QIcon::ThemeIcon::ApplicationExit), tr("Quit"), this);
  m_actQuit->setShortcut(QKeySequence::Quit);
  m_actQuit->setStatusTip(tr("Quit application"));
  // Make the shortcut work even though the action only lives in a popup menu
  addAction(m_actQuit);
}

void MainWindow::setupRibbon(void)
{
  SARibbonBar *ribbon = ribbonBar();

  QAbstractButton *btnApp = ribbon->applicationButton();
  btnApp->setText(tr("File"));
  if (QToolButton *btnAppTool = qobject_cast<QToolButton *>(btnApp))
  {
    QMenu *mnuFile = new QMenu(btnAppTool);
    mnuFile->addAction(m_actQuit);
    btnAppTool->setMenu(mnuFile);
    btnAppTool->setPopupMode(QToolButton::InstantPopup);
  }

  SARibbonCategory *catHome = ribbon->addCategoryPage(tr("Home"));

  SARibbonPanel *pnlLog = catHome->addPanel(tr("Log"));
  pnlLog->addLargeAction(m_actLog);

  SARibbonPanel *pnlData = catHome->addPanel(tr("Data"));
  pnlData->addLargeAction(m_actPilot);
  pnlData->addLargeAction(m_actInstructors);
  pnlData->addLargeAction(m_actAirplanes);

  ribbon->addCategoryPage(tr("Reports"));
  ribbon->addCategoryPage(tr("Settings"));
}

void MainWindow::setupUi(void)
{
  m_twCentralWidget = new QTabWidget(this);
  m_twCentralWidget->setTabsClosable(true);
  setCentralWidget(m_twCentralWidget);

  // Create the status bar up front so the layout doesn't jump on the first message
  statusBar();
}

void MainWindow::showStatusMessage(const QString &sMessage)
{
  statusBar()->showMessage(sMessage, 5000);
}

void MainWindow::setupHandlers(void)
{
  connect(m_twCentralWidget, &QTabWidget::tabCloseRequested,
          [&](int index)
          {
            QWidget *widget = m_twCentralWidget->widget(index);
            WBase *frm = qobject_cast<WBase *>(widget);
            if (frm && !frm->confirmDiscard())
            {
              return;
            }

            m_twCentralWidget->removeTab(index);
            // removeTab() only hides the page, it doesn't delete it
            widget->deleteLater();

            for (auto it = m_tabs.begin(); it != m_tabs.end(); it++)
            {
              if (it->index == index)
              {
                m_tabs.remove(it.key());
                break;
              }
            }

            for (auto it = m_tabs.begin(); it != m_tabs.end(); it++)
            {
              if (it->index > index)
              {
                it->index--;
              }
            }
          });

  // Go through close() so closeEvent() can ask about unsaved changes
  connect(m_actQuit, &QAction::triggered, this, &QWidget::close);

  connect(m_actAirplanes, &QAction::triggered, this, [&]() { showTab<WAirplanes>("airplanes", tr("Airplanes")); });
  connect(m_actInstructors, &QAction::triggered, this,
          [&]() { showTab<WInstructors>("instructors", tr("Instructors")); });
}
