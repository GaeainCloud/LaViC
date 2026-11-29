#include "InstagentChildrenManager.h"
#include "InstagentsRelation.h"

iagnt::InstagentChildrenManager::InstagentChildrenManager(Instagnt* parent_instagent,  QObject *parent)
    : QObject(nullptr)
    , parent_instagent_(parent_instagent)
{

}
