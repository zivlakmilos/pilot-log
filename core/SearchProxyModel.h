#ifndef _SEARCH_PROXY_MODEL_
#define _SEARCH_PROXY_MODEL_

#include <QList>
#include <QSortFilterProxyModel>

// Sorts, and filters rows by text found in any column except the ignored ones (ids, indicators)
class SearchProxyModel : public QSortFilterProxyModel
{
  Q_OBJECT

public:
  SearchProxyModel(QObject *parent);
  virtual ~SearchProxyModel(void);

  void setSearchText(const QString &sText);
  void setIgnoredColumns(const QList<int> &lstColumns);

protected:
  bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
  QString m_sSearchText;
  QList<int> m_lstIgnoredColumns;
};

#endif //_SEARCH_PROXY_MODEL_
