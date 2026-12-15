#include "WInstructors.h"
#include "ui_WInstructors.h"

#include <QtSql>
#include <QtWidgets>

#include "Database.h"
#include "DirtyProxyModel.h"
#include "SearchProxyModel.h"

WInstructors::WInstructors(QWidget *parent) :
    WBase(parent),
    m_ui(new Ui::WInstructors)
{
  m_ui->setupUi(this);
  setupToolBar();
  setupModels();
  setupHandlers();
  clearForm();
}

WInstructors::~WInstructors(void)
{
  if (m_ui)
  {
    delete m_ui;
  }
}

void WInstructors::setupHandlers(void)
{
  connect(actionNew(), &QAction::triggered, this, &WInstructors::add);
  connect(actionSave(), &QAction::triggered, this, &WInstructors::save);
  connect(actionDelete(), &QAction::triggered, this, &WInstructors::remove);
  connect(this, &WBase::searchChanged, this, &WInstructors::search);

  // Only active while focus is inside this view, so other tabs don't compete for the key
  QShortcut *scRevert = new QShortcut(QKeySequence(Qt::Key_Escape), this);
  scRevert->setContext(Qt::WidgetWithChildrenShortcut);
  connect(scRevert, &QShortcut::activated, this, &WInstructors::revert);

  connect(m_ui->txtName, &QLineEdit::textEdited, [&]() { setDirty(true); });
  connect(m_ui->txtSurname, &QLineEdit::textEdited, [&]() { setDirty(true); });
  connect(m_ui->cbLicenceType, &QComboBox::activated, [&]() { setDirty(true); });
  connect(m_ui->txtLicenceNumber, &QLineEdit::textEdited, [&]() { setDirty(true); });

  connect(
      m_ui->tblInstructors->selectionModel(), &QItemSelectionModel::currentChanged, this,
      [&](const QModelIndex &current, const QModelIndex &previous)
      {
        if (isDirty() && current != previous)
        {
          if (!confirmDiscard())
          {
            QSignalBlocker blocker(m_ui->tblInstructors->selectionModel());
            m_ui->tblInstructors->selectionModel()->setCurrentIndex(previous, QItemSelectionModel::NoUpdate);
            m_ui->tblInstructors->selectRow(previous.row());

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

void WInstructors::setupModels(void)
{
  m_model = new QSqlTableModel(this, getDatabase());

  m_model->setTable("instructors");
  m_model->setHeaderData(m_model->record().indexOf("id"), Qt::Horizontal, tr("ID"));
  m_model->setHeaderData(m_model->record().indexOf("name"), Qt::Horizontal, tr("Name"));
  m_model->setHeaderData(m_model->record().indexOf("surname"), Qt::Horizontal, tr("Surname"));
  m_model->setHeaderData(m_model->record().indexOf("licenceType"), Qt::Horizontal, tr("Licence Type"));
  m_model->setHeaderData(m_model->record().indexOf("licenceNumber"), Qt::Horizontal, tr("Licence Number"));
  m_model->select();

  m_proxy = new DirtyProxyModel(this);
  m_proxy->setSourceModel(m_model);

  // Sorting and searching sit above the dirty indicator, so the indicator stays on model rows
  m_search = new SearchProxyModel(this);
  m_search->setSourceModel(m_proxy);
  m_search->setIgnoredColumns({0, m_model->record().indexOf("id") + 1});

  m_ui->tblInstructors->setModel(m_search);
  m_ui->tblInstructors->setColumnWidth(0, 25);
  m_ui->tblInstructors->setColumnWidth(m_model->record().indexOf("licenceNumber") + 1, 200);
  m_ui->tblInstructors->setColumnHidden(m_model->record().indexOf("id") + 1, true);
  m_ui->tblInstructors->setSortingEnabled(true);
  m_ui->tblInstructors->sortByColumn(m_model->record().indexOf("surname") + 1, Qt::AscendingOrder);
}

bool WInstructors::validate(void)
{
  QStringList lstErrors;
  QWidget *wFocus = nullptr;

  if (m_ui->txtName->text().trimmed().isEmpty())
  {
    lstErrors << tr("Name is required.");
    wFocus = m_ui->txtName;
  }

  if (m_ui->txtSurname->text().trimmed().isEmpty())
  {
    lstErrors << tr("Surname is required.");
    wFocus = wFocus ? wFocus : m_ui->txtSurname;
  }

  if (lstErrors.isEmpty())
  {
    return true;
  }

  QMessageBox::warning(this, tr("Cannot Save Instructor"), lstErrors.join("\n"));
  wFocus->setFocus();
  return false;
}

void WInstructors::save(void)
{
  if (!isDirty() || !validate())
  {
    return;
  }

  bool bIsNew = m_sSelectedId == "";
  QString sId = m_sSelectedId;
  QString sName = m_ui->txtName->text().trimmed();
  QString sSurname = m_ui->txtSurname->text().trimmed();
  QString sFullName = sName + " " + sSurname;

  QSqlQuery query(getDatabase());
  QString sql;

  if (bIsNew)
  {
    sql = "INSERT INTO instructors ("
          "  id,"
          "  name,"
          "  surname,"
          "  licenceType,"
          "  licenceNumber"
          ") VALUES ("
          "  :id,"
          "  :name,"
          "  :surname,"
          "  :licenceType,"
          "  :licenceNumber"
          ")";
    sId = generateId();
  }
  else
  {
    sql = "UPDATE instructors SET"
          "  id=:id,"
          "  name=:name,"
          "  surname=:surname,"
          "  licenceType=:licenceType,"
          "  licenceNumber=:licenceNumber "
          "WHERE id=:id";
  }

  query.prepare(sql);
  query.bindValue(":id", sId);
  query.bindValue(":name", sName);
  query.bindValue(":surname", sSurname);
  query.bindValue(":licenceType", m_ui->cbLicenceType->currentText());
  query.bindValue(":licenceNumber", m_ui->txtLicenceNumber->text().trimmed());

  if (!query.exec())
  {
    qDebug() << "Error while saving instructor: " << query.lastError();
    QMessageBox::warning(this, tr("Error"),
                         tr("Error while saving instructor %1!\n\n%2").arg(sFullName, query.lastError().text()));
    return;
  }

  m_sSelectedId = sId;

  m_model->select();
  setDirty(false);

  // Find the saved record by id, so a newly added one gets selected too
  int row = toViewRow(findModelRow(sId));
  if (row >= 0)
  {
    m_ui->tblInstructors->selectRow(row);
  }

  emit statusMessage(tr("Instructor %1 saved").arg(sFullName));
}

void WInstructors::add(void)
{
  if (!confirmDiscard())
  {
    return;
  }

  m_model->select();
  clearForm();
  setDirty(false);
}

void WInstructors::remove(void)
{
  if (m_sSelectedId == "")
  {
    return;
  }

  QString sFullName = m_ui->txtName->text() + " " + m_ui->txtSurname->text();

  if (QMessageBox::warning(this, tr("Delete Instructor"),
                           tr("Are you sure you want to delete instructor %1?").arg(sFullName),
                           QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
  {
    return;
  }

  QSqlQuery query;
  QString sql = "DELETE FROM instructors WHERE id=:id";

  query.prepare(sql);
  query.bindValue(":id", m_sSelectedId);
  if (!query.exec())
  {
    qDebug() << "Error while removing instructor: " << query.lastError();
    QMessageBox::warning(this, tr("Error"),
                         tr("Error while removing instructor %1!\n\n%2").arg(sFullName, query.lastError().text()));
    return;
  }

  // The record is gone, so there is nothing left to discard
  setDirty(false);
  add();

  emit statusMessage(tr("Instructor %1 deleted").arg(sFullName));
}

void WInstructors::revert(void)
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

void WInstructors::search(const QString &sText)
{
  QItemSelectionModel *selection = m_ui->tblInstructors->selectionModel();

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

  m_ui->tblInstructors->viewport()->update();
}

int WInstructors::findModelRow(const QString &sId)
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

int WInstructors::toViewRow(int modelRow) const
{
  if (modelRow < 0)
  {
    return -1;
  }

  // The dirty proxy has the same rows as the model; -1 when the row is filtered out
  return m_search->mapFromSource(m_proxy->index(modelRow, 0)).row();
}

void WInstructors::showRecord(int row)
{
  QSqlRecord record = m_model->record(row);
  m_sSelectedId = record.value("id").toString();
  m_ui->txtName->setText(record.value("name").toString());
  m_ui->txtSurname->setText(record.value("surname").toString());
  m_ui->cbLicenceType->setCurrentIndex(m_ui->cbLicenceType->findText(record.value("licenceType").toString()));
  m_ui->txtLicenceNumber->setText(record.value("licenceNumber").toString());
  actionDelete()->setEnabled(true);
  m_ui->lblFormTitle->setText(tr("Edit Instructor"));
}

void WInstructors::clearForm(void)
{
  m_sSelectedId = "";

  actionDelete()->setEnabled(false);
  m_ui->txtName->setText("");
  m_ui->txtSurname->setText("");
  m_ui->cbLicenceType->setCurrentIndex(0);
  m_ui->txtLicenceNumber->setText("");
  m_ui->lblFormTitle->setText(tr("New Instructor"));
}

void WInstructors::setDirty(bool bDirty)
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
