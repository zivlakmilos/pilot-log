#include "Database.h"

#include <QCoreApplication>
#include <QDir>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>

void runMigrations(void);
void showFatalError(const QString &error);

void setupDatabase(const QString &sPath)
{
  QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");

  QString sDatabasePath = sPath;
  if (sDatabasePath.isEmpty())
  {
#if PRODUCTION
    QString sDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    // Doesn't exist yet on a fresh install
    QDir().mkpath(sDataDir);
    sDatabasePath = sDataDir + "/database.db";
#else  // PRODUCTION
    // Next to the executable, so it is the same file no matter where the app is started from
    sDatabasePath = QCoreApplication::applicationDirPath() + "/database.db";
#endif // PRODUCTION
  }

  qInfo() << "Using database" << sDatabasePath;
  db.setDatabaseName(sDatabasePath);

  if (!db.open())
  {
    QMessageBox::critical(nullptr, QObject::tr("Error"), QObject::tr("Cannot Open Database"));
    qFatal() << "cannot open database";
    qApp->exit();
    showFatalError(QObject::tr("Cannot Open Database"));
  }

  runMigrations();
}

QSqlDatabase getDatabase()
{
  return QSqlDatabase::database();
}

void runMigrations(void)
{
  QSqlDatabase db = QSqlDatabase::database();
  QSqlQuery query(db);
  QString sql;

  sql = "CREATE TABLE IF NOT EXISTS pilots ("
        "  id TEXT PRIMARY KEY,"
        "  name TEXT,"
        "  surname TEXT,"
        "  licenceType TEXT,"
        "  licenceNumber TEXT"
        ")";

  if (!query.exec(sql))
  {
    showFatalError("Creating table 'pilots' failed");
  }

  sql = "CREATE TABLE IF NOT EXISTS instructors ("
        "  id TEXT PRIMARY KEY,"
        "  name TEXT,"
        "  surname TEXT,"
        "  licenceType TEXT,"
        "  licenceNumber TEXT"
        ")";

  if (!query.exec(sql))
  {
    showFatalError("Creating table 'instructors' failed");
  }

  sql = "CREATE TABLE IF NOT EXISTS airplanes ("
        "  id TEXT PRIMARY KEY,"
        "  model TEXT,"
        "  registration TEXT,"
        "  airplaneClass TEXT"
        ")";

  if (!query.exec(sql))
  {
    showFatalError("Creating table 'airplanes' failed");
  }

  // Durations (*Time columns except departure/arrival) are stored as minutes, so totals are a plain SUM()
  sql = "CREATE TABLE IF NOT EXISTS logs ("
        "  id TEXT PRIMARY KEY,"
        "  date TEXT,"
        "  departureAirport TEXT,"
        "  departureTime TEXT,"
        "  arrivalAirport TEXT,"
        "  arrivalTime TEXT,"
        "  airplaneId TEXT,"
        "  sepTime INTEGER,"
        "  mepTime INTEGER,"
        "  multiPilotTime INTEGER,"
        "  totalFlightTime INTEGER,"
        "  picName TEXT,"
        "  landingsDay INTEGER,"
        "  landingsNight INTEGER,"
        "  nightTime INTEGER,"
        "  ifrTime INTEGER,"
        "  picTime INTEGER,"
        "  copilotTime INTEGER,"
        "  dualTime INTEGER,"
        "  instructorTime INTEGER,"
        "  simulatorDate TEXT,"
        "  simulatorType TEXT,"
        "  simulatorSessionTime INTEGER,"
        "  remarks TEXT"
        ")";

  if (!query.exec(sql))
  {
    showFatalError("Creating table 'logs' failed");
  }
}

void showFatalError(const QString &error)
{
  QMessageBox::critical(nullptr, QObject::tr("Error"), error);
  qFatal() << error;
  qApp->exit();
}
