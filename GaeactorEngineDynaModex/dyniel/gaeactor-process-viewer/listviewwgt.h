#ifndef LISTVIEWWGT_H
#define LISTVIEWWGT_H

#include <QListView>
#include <QStyledItemDelegate>
#include <head_define.h>

#include <QReadWriteLock>
#include "GaeaComm.h"

struct tagItemInfo
{
    std::vector<QString> m_vals;
};

class MyTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit MyTableModel(int _column_count,QObject *parent = nullptr);

    // 实现 QAbstractTableModel 的纯虚函数
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    void clear();
    void add(tagItemInfo && mapitem);
    void update(UINT32 index, tagItemInfo && mapitem);
    // 设置表头文字内容
    void setHeaderLabels(const QStringList &labels);
    bool isContainsHeaderLabels(const QString & label);
    void appendHeaderLabels(const QString & label);
    QString getInfo(int row,int col);
    int getCount();

    const std::vector<tagItemInfo> &get_data() const;
private:

    std::vector<tagItemInfo> m_data;

    QStringList m_headerLabels; // 存储表头文字
    int m_column_count;
};


class DataSrcItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit DataSrcItemDelegate(MyTableModel *model, QObject *parent = nullptr);
    ~DataSrcItemDelegate() override;
signals:
    void select_row_sig(const QModelIndex &index);
protected:
    bool editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option, const QModelIndex &index) override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
private:

    MyTableModel* m_model;
};


#endif // MAINWINDOW_H
