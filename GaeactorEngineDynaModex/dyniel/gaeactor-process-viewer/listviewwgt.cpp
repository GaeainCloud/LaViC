#include "listviewwgt.h"
#include <QAbstractListModel>
#include <QListView>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QEvent>


#include <QStandardItemModel>

#define ROWHEIGHT (128)

MyTableModel::MyTableModel(int _column_count, QObject *parent)
    : QAbstractTableModel(parent),
    m_column_count(_column_count)
{
}

int MyTableModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return m_data.size();
}

int MyTableModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
//    return m_column_count;
    return m_data.empty() ? 1 : m_data.front().m_vals.size()+1;
}

QVariant MyTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    switch (role)
    {
//    case Qt::SizeHintRole:
//        return QSize(240, ROWHEIGHT);
    case Qt::DisplayRole:
    case Qt::EditRole:
    {
        if(index.column() == 0)
        {
            return index.row();
        }
        else
        {

            int row = index.row();
            int col = index.column()-1;
            if(row < m_data.size())
            {
                return m_data[row].m_vals.at(col);
            }
        }
    }
    break;
    default:
        break;
    }

    return QVariant();
}

QVariant MyTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        return m_headerLabels[section];
    }
    return QVariant();
}

void MyTableModel::clear()
{
    m_data.clear();
}

void MyTableModel::add(tagItemInfo && mapitem)
{
    m_data.push_back(std::move(mapitem));
    emit layoutChanged();
}

void MyTableModel::update(UINT32 row, tagItemInfo &&mapitem)
{
    if(row < m_data.size())
    {
        m_data[row] = std::move(mapitem);
    }
    QModelIndex topLeft = index(row, 0);
    QModelIndex bottomRight = index(row, columnCount());
    emit dataChanged(topLeft, bottomRight, {Qt::EditRole});
}

void MyTableModel::setHeaderLabels(const QStringList &labels)
{
    m_headerLabels = labels;
    // 通知视图数据发生了变化，以便更新表头
    emit headerDataChanged(Qt::Horizontal, 0, m_headerLabels.size());

}

bool MyTableModel::isContainsHeaderLabels(const QString &label)
{
    return m_headerLabels.contains(label);
}

void MyTableModel::appendHeaderLabels(const QString &label)
{
    m_headerLabels<<label;

    // 通知视图数据发生了变化，以便更新表头
    emit headerDataChanged(Qt::Horizontal, 0, m_headerLabels.size());
}

QString MyTableModel::getInfo(int row, int col)
{
    if(row < m_data.size() && col<m_data[row].m_vals.size())
    {
        return m_data[row].m_vals.at(col);
    }
    return QString();
}

int MyTableModel::getCount()
{
    return m_data.size();
}

const std::vector<tagItemInfo>& MyTableModel::get_data() const
{
    return m_data;
}



DataSrcItemDelegate::DataSrcItemDelegate(MyTableModel *model, QObject *parent/* = nullptr*/)
    :QStyledItemDelegate(parent)
    , m_model(model)
{
}
DataSrcItemDelegate::~DataSrcItemDelegate()
{
}

bool DataSrcItemDelegate::editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    if (event->type() == QEvent::MouseButtonPress) {
//        emit select_row_sig(index);
    }
    return QStyledItemDelegate::editorEvent(event, model, option, index);
}
void DataSrcItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    int row = index.row();
    int col = index.column();

    //    QStyleOptionViewItem itemOption(option);
    //    initStyleOption(&itemOption, index);
    painter->save();
    QString data = m_model->getInfo(row,col-1);
    if(col == 0)
    {
        data = QString::number(row);
    }
    auto rc = option.rect;;
    painter->drawText(rc,Qt::AlignLeft | Qt::TextWordWrap,data);
    painter->restore();

    //QStyledItemDelegate::paint(painter, option, index);
}

QSize DataSrcItemDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{

    return QSize(240, ROWHEIGHT*2);

}

