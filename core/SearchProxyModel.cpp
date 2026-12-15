#include "SearchProxyModel.h"

SearchProxyModel::SearchProxyModel(QObject *parent) :
    QSortFilterProxyModel(parent)
{
  setSortCaseSensitivity(Qt::CaseInsensitive);
}

SearchProxyModel::~SearchProxyModel(void)
{
}

void SearchProxyModel::setSearchText(const QString &sText)
{
  beginFilterChange();
  m_sSearchText = sText.trimmed();
  endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

void SearchProxyModel::setIgnoredColumns(const QList<int> &lstColumns)
{
  beginFilterChange();
  m_lstIgnoredColumns = lstColumns;
  endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

bool SearchProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
  if (m_sSearchText.isEmpty())
  {
    return true;
  }

  for (int column = 0; column < sourceModel()->columnCount(sourceParent); column++)
  {
    if (m_lstIgnoredColumns.contains(column))
    {
      continue;
    }

    QString sValue = sourceModel()->index(sourceRow, column, sourceParent).data().toString();
    if (sValue.contains(m_sSearchText, Qt::CaseInsensitive))
    {
      return true;
    }
  }

  return false;
}
