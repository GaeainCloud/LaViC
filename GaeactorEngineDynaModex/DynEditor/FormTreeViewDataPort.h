#ifndef FORMTREEVIEWDATAPORT_H
#define FORMTREEVIEWDATAPORT_H

#include "builtin_typeid_types.h"
#include <QWidget>
#include <QTreeWidget>
#include "DynielCoreGlobals.h"

namespace Ui {
class FormTreeViewDataPort;
}

namespace dync {
class DynielCore;
}


enum VariableValueOffSet {

    VVOFF_ROOT_FLAG = 0, // root flag
    VVOFF_INDEX = 1,  // variable index
    VVOFF_NAME  = 2,  // variable name
    VVOFF_VTYPE = 3,  // variable name
    VVOFF_PATH  = 4,  // variable path
    VVOFF_ITYPE = 5   // variable index type, e.g. Root Input

};

class FormTreeViewDataPort : public QWidget
{
    Q_OBJECT

public:
    explicit FormTreeViewDataPort(QWidget *parent = nullptr);
    ~FormTreeViewDataPort();

    void init(dync::DynielCore * dync);

    void reset();

signals:

    void sig_item_selected(dyne::DynCoreIndexType dcidxtype,
                           BuiltInDTypeId bitype,
                           int index,
                           QString name,
                           QString path);

private slots:
    void on_treeWidgetDataPort_itemDoubleClicked(QTreeWidgetItem *item, int column);

private:
    Ui::FormTreeViewDataPort *ui;
};

#endif // FORMTREEVIEWDATAPORT_H
