#include "DynielCoreContainer.h"

DynielCoreContainer::DynielCoreContainer(QObject *parent)
    : QObject{parent}
    , dynielCore_(nullptr)
{

}

bool DynielCoreContainer::reloadModel(const QString &modelFullPath)
{
    if (dynielCore_ == nullptr) {
        dynielCore_ = new dync::DynielCore(modelFullPath.toStdString(), dync::INIT_BY_MODEL_PATH);
        if (!dynielCore_->isModelLoaded()) {
            std::cout << QString("Model `%1` Load Failed!").arg(modelFullPath).toStdString() << std::endl;
            delete dynielCore_;
            dynielCore_ = nullptr;
            return false;
        } else {
            std::cout << QString("Model `%1` Loaded!").arg(modelFullPath).toStdString() << std::endl;
            return true;
        }
    } else {
        delete dynielCore_;
        dynielCore_ = nullptr;
        return reloadModel(modelFullPath);
    }
}

void DynielCoreContainer::unloadModel()
{
    if (this->dynielCore()) {
        this->dynielCore()->terminate();
        delete this->dynielCore_;
        this->dynielCore_ = nullptr;
    }
}

dync::DynielCore *DynielCoreContainer::dynielCore() const
{
    return dynielCore_;
}
