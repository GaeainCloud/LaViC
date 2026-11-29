#include "DynielCore.h"
#include "FormTreeViewDataPort.h"
#include "ui_FormTreeViewDataPort.h"

FormTreeViewDataPort::FormTreeViewDataPort(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormTreeViewDataPort)
{
    ui->setupUi(this);
}

FormTreeViewDataPort::~FormTreeViewDataPort()
{
    delete ui;
}

void FormTreeViewDataPort::init(dync::DynielCore *dync)
{
    auto add_content = [](
                           QTreeWidgetItem* root,
                           int index,
                           BuiltInDTypeId bitype,
                           const std::string& name,
                           const std::string& path,
                           dyne::DynCoreIndexType idxtype
                           ){
        auto item_content = new QTreeWidgetItem(QStringList()
                                                << QString::number(index)
                                                << QString::fromStdString(name)
                                                << QString::fromStdString(path));

        item_content->setData(0, Qt::UserRole + VVOFF_ROOT_FLAG, true);
        item_content->setData(0, Qt::UserRole + VVOFF_INDEX, index);
        item_content->setData(0, Qt::UserRole + VVOFF_VTYPE, bitype);
        item_content->setData(0, Qt::UserRole + VVOFF_NAME, QString::fromStdString(name));
        item_content->setData(0, Qt::UserRole + VVOFF_PATH, QString::fromStdString(path));
        item_content->setData(0, Qt::UserRole + VVOFF_ITYPE, static_cast<int>(idxtype));
        root->addChild(item_content);
    };

    ui->treeWidgetDataPort->setHeaderLabels(QStringList() << tr("Index") << tr("Name") << tr("Path"));

    // root node of input signal
    auto root_input_signal = new QTreeWidgetItem(QStringList() << tr("Root Input Signals") << tr("") << tr(""));
    root_input_signal->setData(0, Qt::UserRole + VVOFF_ROOT_FLAG, false);

    for (int index = 0, size = dync->getRootInputSignalsNum(); index < size; ++index) {
        auto name = dync->getRootInputSignalName(index);
        auto path = dync->getRootInputSignalBlockPath(index);
        auto type = dync->getRootInputSignalDataType(index);
        auto vtype = static_cast<BuiltInDTypeId>(type);
        add_content(root_input_signal, index, vtype, name, path, dyne::DynCoreIndexType::RootInput);
    }

    // root node of output signal
    auto root_output_signal = new QTreeWidgetItem(QStringList() << tr("Root Output Signals") << tr("") << tr(""));
    root_output_signal->setData(0, Qt::UserRole + VVOFF_ROOT_FLAG, false);

    for (int index = 0, size = dync->getRootOutputSignalsNum(); index < size; ++index) {
        auto name = dync->getRootOutputSignalName(index);
        auto path = dync->getRootOutputSignalBlockPath(index);
        auto type = dync->getRootOutputSignalDataType(index);
        auto vtype = static_cast<BuiltInDTypeId>(type);
        add_content(root_output_signal, index, vtype, name, path, dyne::DynCoreIndexType::RootOutput);
    }

    // root node of block parameter
    auto root_blk_param = new QTreeWidgetItem(QStringList() << tr("Block Parameters") << tr("") << tr(""));
    root_blk_param->setData(0, Qt::UserRole + VVOFF_ROOT_FLAG, false);

    for (int index = 0, size = dync->getBlockParametersNum(); index < size; ++index) {
        auto name = dync->getBlockParameterName(index);
        auto type = dync->getBlockParameterDataType(index);
        auto vtype = static_cast<BuiltInDTypeId>(type);
        add_content(root_blk_param, index, vtype, name, "", dyne::DynCoreIndexType::Block);
    }

    // root node of model parameter
    auto root_mdl_param = new QTreeWidgetItem(QStringList() << tr("Model Parameters") << tr("") << tr(""));
    root_mdl_param->setData(0, Qt::UserRole + VVOFF_ROOT_FLAG, false);

    for (int index = 0, size = dync->getModelParametersNum(); index < size; ++index) {
        auto name = dync->getModelParameterName(index);
        auto type = dync->getModelParameterDataType(index);
        auto vtype = static_cast<BuiltInDTypeId>(type);
        add_content(root_mdl_param, index, vtype, name, "", dyne::DynCoreIndexType::Model);
    }

    // root node of signal
    auto root_signal = new QTreeWidgetItem(QStringList() << tr("Signals") << tr("") << tr(""));
    root_signal->setData(0, Qt::UserRole + VVOFF_ROOT_FLAG, false);

    for (int index = 0, size = dync->getSignalsNum(); index < size; ++index) {
        auto name = dync->getSignalName(index);
        auto path = dync->getSignalBlockPath(index);
        auto type = dync->getSignalDataType(index);
        auto vtype = static_cast<BuiltInDTypeId>(type);
        add_content(root_signal, index, vtype, name, path, dyne::DynCoreIndexType::Signal);
    }

    // root node of state
    auto root_state = new QTreeWidgetItem(QStringList() << tr("States") << tr("") << tr(""));
    root_state->setData(0, Qt::UserRole + VVOFF_ROOT_FLAG, false);

    for (int index = 0, size = dync->getStatesNum(); index < size; ++index) {
        auto name = dync->getStateName(index);
        auto type = dync->getStateDataType(index);
        auto vtype = static_cast<BuiltInDTypeId>(type);
        add_content(root_state, index, vtype, name, "", dyne::DynCoreIndexType::State);
    }

    ui->treeWidgetDataPort->addTopLevelItem(root_input_signal);
    ui->treeWidgetDataPort->addTopLevelItem(root_output_signal);
    ui->treeWidgetDataPort->addTopLevelItem(root_blk_param);
    ui->treeWidgetDataPort->addTopLevelItem(root_mdl_param);
    ui->treeWidgetDataPort->addTopLevelItem(root_signal);
    ui->treeWidgetDataPort->addTopLevelItem(root_state);

    ui->treeWidgetDataPort->expandAll();
    ui->treeWidgetDataPort->resizeColumnToContents(0);
    ui->treeWidgetDataPort->resizeColumnToContents(1);
}

void FormTreeViewDataPort::reset()
{
    ui->treeWidgetDataPort->clear();
    ui->treeWidgetDataPort->setHeaderLabels(QStringList()
                                            << tr("Index")
                                            << tr("Name")
                                            << tr("Path")
                                            );
}

void FormTreeViewDataPort::on_treeWidgetDataPort_itemDoubleClicked(QTreeWidgetItem *item, int column)
{
    // item selected
    auto is_root_flag = item->data(0, Qt::UserRole + VVOFF_ROOT_FLAG).toBool();
    if (!is_root_flag) {
        return;
    }
    auto index = item->data(0, Qt::UserRole + VVOFF_INDEX).toInt();
    auto vtype = static_cast<BuiltInDTypeId>(item->data(0, Qt::UserRole + VVOFF_VTYPE).toInt());
    auto name = item->data(0, Qt::UserRole + VVOFF_NAME).toString();
    auto path = item->data(0, Qt::UserRole + VVOFF_PATH).toString();
    auto idxtype = static_cast<dyne::DynCoreIndexType>(item->data(0, Qt::UserRole + VVOFF_ITYPE).toInt());

    emit sig_item_selected(idxtype, vtype, index, name, path);

}

