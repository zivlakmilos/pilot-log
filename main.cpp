#include <QApplication>
#include <QCommandLineParser>

#include "Database.h"
#include "MainWindow.h"

int main(int argc, char *argv[])
{
  QApplication app(argc, argv);

  // The application name is used for data directories, so it must not be translated
  QCoreApplication::setApplicationName("pilot-log");
  QGuiApplication::setApplicationDisplayName(QObject::tr("Pilot Log"));
  QCoreApplication::setApplicationVersion(QObject::tr("1.0.0"));

  QCommandLineParser parser;
  parser.setApplicationDescription(QObject::tr("Pilot logbook"));
  parser.addHelpOption();
  parser.addVersionOption();

  QCommandLineOption optDatabase("database", QObject::tr("Use the database file at <path>."), QObject::tr("path"));
  parser.addOption(optDatabase);

  parser.process(app);

  setupDatabase(parser.value(optDatabase));

  MainWindow mainWindow;
  mainWindow.show();

  app.exec();
  return 0;
}
