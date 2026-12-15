#include "WAirplanes.h"
#include "ui_WAirplanes.h"

#include <QtSql>
#include <QtWidgets>

#include "Database.h"
#include "DirtyProxyModel.h"
#include "SearchProxyModel.h"

WAirplanes::WAirplanes(QWidget *parent) :
    WBase(parent),
    m_ui(new Ui::WAirplanes)
{
  m_ui->setupUi(this);
  setupToolBar();
  setupModels();
  setupHandlers();
  clearForm();
}

WAirplanes::~WAirplanes(void)
{
  if (m_ui)
  {
    delete m_ui;
  }
}

void WAirplanes::setupHandlers(void)
{
  connect(actionNew(), &QAction::triggered, this, &WAirplanes::add);
  connect(actionSave(), &QAction::triggered, this, &WAirplanes::save);
  connect(actionDelete(), &QAction::triggered, this, &WAirplanes::remove);
  connect(this, &WBase::searchChanged, this, &WAirplanes::search);

  // Only active while focus is inside this view, so other tabs don't compete for the key
  QShortcut *scRevert = new QShortcut(QKeySequence(Qt::Key_Escape), this);
  scRevert->setContext(Qt::WidgetWithChildrenShortcut);
  connect(scRevert, &QShortcut::activated, this, &WAirplanes::revert);

  connect(m_ui->txtModel, &QLineEdit::textEdited, [&]() { setDirty(true); });
  // Registrations are letters, digits and dashes, always upper case (9A-DMZ, D-EFGH, N12345)
  m_ui->txtRegistration->setValidator(
      new QRegularExpressionValidator(QRegularExpression("[A-Za-z0-9-]*"), m_ui->txtRegistration));
  connect(m_ui->txtRegistration, &QLineEdit::textEdited,
          [&](const QString &sText)
          {
            int nCursor = m_ui->txtRegistration->cursorPosition();
            m_ui->txtRegistration->setText(sText.toUpper());
            m_ui->txtRegistration->setCursorPosition(nCursor);
            setDirty(true);
          });
  connect(m_ui->cbClass, &QComboBox::activated, [&]() { setDirty(true); });

  connect(
      m_ui->tblAirplanes->selectionModel(), &QItemSelectionModel::currentChanged, this,
      [&](const QModelIndex &current, const QModelIndex &previous)
      {
        if (isDirty() && current != previous)
        {
          if (!confirmDiscard())
          {
            QSignalBlocker blocker(m_ui->tblAirplanes->selectionModel());
            m_ui->tblAirplanes->selectionModel()->setCurrentIndex(previous, QItemSelectionModel::NoUpdate);
            m_ui->tblAirplanes->selectRow(previous.row());

            return;
          }
          setDirty(false);
        }

        // Refreshing the table resets the current row; keep whatever the form shows
        if (!current.isValid())
        {
          return;
        }

        showRecord(m_search->mapToSource(current).row());
      },
      Qt::QueuedConnection);
}

void WAirplanes::setupModels(void)
{
  m_model = new QSqlTableModel(this, getDatabase());

  m_model->setTable("airplanes");
  m_model->setHeaderData(m_model->record().indexOf("id"), Qt::Horizontal, tr("ID"));
  m_model->setHeaderData(m_model->record().indexOf("model"), Qt::Horizontal, tr("Model"));
  m_model->setHeaderData(m_model->record().indexOf("registration"), Qt::Horizontal, tr("Registration"));
  m_model->setHeaderData(m_model->record().indexOf("airplaneClass"), Qt::Horizontal, tr("Class"));
  m_model->select();

  m_proxy = new DirtyProxyModel(this);
  m_proxy->setSourceModel(m_model);

  // Sorting and searching sit above the dirty indicator, so the indicator stays on model rows
  m_search = new SearchProxyModel(this);
  m_search->setSourceModel(m_proxy);
  m_search->setIgnoredColumns({0, m_model->record().indexOf("id") + 1});

  m_ui->tblAirplanes->setModel(m_search);
  m_ui->tblAirplanes->setColumnWidth(0, 25);
  m_ui->tblAirplanes->setColumnHidden(m_model->record().indexOf("id") + 1, true);
  m_ui->tblAirplanes->setSortingEnabled(true);
  m_ui->tblAirplanes->sortByColumn(m_model->record().indexOf("registration") + 1, Qt::AscendingOrder);
}

bool WAirplanes::validate(void)
{
  QString sModel = m_ui->txtModel->text().trimmed();
  QString sReg = m_ui->txtRegistration->text().trimmed();

  QStringList lstErrors;
  QWidget *wFocus = nullptr;

  if (sModel.isEmpty())
  {
    lstErrors << tr("Model is required.");
    wFocus = m_ui->txtModel;
  }

  if (sReg.isEmpty())
  {
    lstErrors << tr("Registration is required.");
    wFocus = wFocus ? wFocus : m_ui->txtRegistration;
  }
  else
  {
    QSqlQuery query(getDatabase());
    query.prepare("SELECT COUNT(*) FROM airplanes WHERE registration = :registration COLLATE NOCASE AND id <> :id");
    query.bindValue(":registration", sReg);
    query.bindValue(":id", m_sSelectedId);
    if (query.exec() && query.next() && query.value(0).toInt() > 0)
    {
      lstErrors << tr("Airplane %1 already exists.").arg(sReg);
      wFocus = wFocus ? wFocus : m_ui->txtRegistration;
    }
  }

  if (lstErrors.isEmpty())
  {
    return true;
  }

  QMessageBox::warning(this, tr("Cannot Save Airplane"), lstErrors.join("\n"));
  wFocus->setFocus();
  return false;
}

void WAirplanes::save(void)
{
  if (!isDirty() || !validate())
  {
    return;
  }

  bool bIsNew = m_sSelectedId == "";
  QString sId = m_sSelectedId;
  QString sReg = m_ui->txtRegistration->text().trimmed();

  QSqlQuery query(getDatabase());
  QString sql;

  if (bIsNew)
  {
    sql = "INSERT INTO airplanes ("
          "  id,"
          "  model,"
          "  registration,"
          "  airplaneClass"
          ") VALUES ("
          "  :id,"
          "  :model,"
          "  :registration,"
          "  :airplaneClass"
          ")";
    sId = generateId();
  }
  else
  {
    sql = "UPDATE airplanes SET"
          "  id=:id,"
          "  model=:model,"
          "  registration=:registration,"
          "  airplaneClass=:airplaneClass "
          "WHERE id=:id";
  }

  query.prepare(sql);
  query.bindValue(":id", sId);
  query.bindValue(":model", m_ui->txtModel->text().trimmed());
  query.bindValue(":registration", sReg);
  query.bindValue(":airplaneClass", m_ui->cbClass->currentText());

  if (!query.exec())
  {
    qDebug() << "Error while saving airplane: " << query.lastError();
    QMessageBox::warning(this, tr("Error"),
                         tr("Error while saving airplane %1!\n\n%2").arg(sReg, query.lastError().text()));
    return;
  }

  m_sSelectedId = sId;

  m_model->select();
  setDirty(false);

  // Find the saved record by id, so a newly added one gets selected too
  int row = toViewRow(findModelRow(sId));
  if (row >= 0)
  {
    m_ui->tblAirplanes->selectRow(row);
  }

  emit statusMessage(tr("Airplane %1 saved").arg(sReg));
}

void WAirplanes::add(void)
{
  if (!confirmDiscard())
  {
    return;
  }

  m_model->select();
  clearForm();
  setDirty(false);
}

void WAirplanes::remove(void)
{
  if (m_sSelectedId == "")
  {
    return;
  }

  QString sReg = m_ui->txtRegistration->text();

  if (QMessageBox::warning(this, tr("Delete Airplane"), tr("Are you sure you want to delete airplane %1?").arg(sReg),
                           QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
  {
    return;
  }

  QSqlQuery query;
  QString sql = "DELETE FROM airplanes WHERE id=:id";

  query.prepare(sql);
  query.bindValue(":id", m_sSelectedId);
  if (!query.exec())
  {
    qDebug() << "Error while removing airplane: " << query.lastError();
    QMessageBox::warning(this, tr("Error"),
                         tr("Error while removing airplane %1!\n\n%2").arg(sReg, query.lastError().text()));
    return;
  }

  // The record is gone, so there is nothing left to discard
  setDirty(false);
  add();

  emit statusMessage(tr("Airplane %1 deleted").arg(sReg));
}

void WAirplanes::revert(void)
{
  if (!isDirty() || !confirmDiscard())
  {
    return;
  }

  if (m_sSelectedId == "")
  {
    clearForm();
  }
  else
  {
    showRecord(findModelRow(m_sSelectedId));
  }

  setDirty(false);
}

void WAirplanes::search(const QString &sText)
{
  QItemSelectionModel *selection = m_ui->tblAirplanes->selectionModel();

  {
    // Searching must never change the record shown in the form, so keep the selection signals quiet
    QSignalBlocker blocker(selection);
    m_search->setSearchText(sText);

    int row = toViewRow(findModelRow(m_sSelectedId));
    if (row >= 0)
    {
      selection->setCurrentIndex(m_search->index(row, 0),
                                 QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }
    else
    {
      selection->clear();
    }
  }

  m_ui->tblAirplanes->viewport()->update();
}

int WAirplanes::findModelRow(const QString &sId)
{
  if (sId.isEmpty())
  {
    return -1;
  }

  while (m_model->canFetchMore())
  {
    m_model->fetchMore();
  }

  for (int row = 0; row < m_model->rowCount(); row++)
  {
    if (m_model->record(row).value("id").toString() == sId)
    {
      return row;
    }
  }

  return -1;
}

int WAirplanes::toViewRow(int modelRow) const
{
  if (modelRow < 0)
  {
    return -1;
  }

  // The dirty proxy has the same rows as the model; -1 when the row is filtered out
  return m_search->mapFromSource(m_proxy->index(modelRow, 0)).row();
}

void WAirplanes::showRecord(int row)
{
  QSqlRecord record = m_model->record(row);
  m_sSelectedId = record.value("id").toString();
  m_ui->txtModel->setText(record.value("model").toString());
  m_ui->txtRegistration->setText(record.value("registration").toString());
  m_ui->cbClass->setCurrentIndex(m_ui->cbClass->findText(record.value("airplaneClass").toString()));
  actionDelete()->setEnabled(true);
  m_ui->lblFormTitle->setText(tr("Edit Airplane"));
}

void WAirplanes::clearForm(void)
{
  m_sSelectedId = "";

  actionDelete()->setEnabled(false);
  m_ui->txtModel->setText("");
  m_ui->txtRegistration->setText("");
  m_ui->cbClass->setCurrentIndex(0);
  m_ui->lblFormTitle->setText(tr("New Airplane"));
}

void WAirplanes::setDirty(bool bDirty)
{
  if (bDirty)
  {
    m_proxy->setDirtyRow(findModelRow(m_sSelectedId));
  }
  else
  {
    m_proxy->setDirtyRow(-1);
  }

  WBase::setDirty(bDirty);
}
