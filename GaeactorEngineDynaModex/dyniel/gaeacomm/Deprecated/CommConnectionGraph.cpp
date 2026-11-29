#include "CommConnectionGraph.h"

namespace gaeacomm {

CommConnectionGraph::CommConnectionGraph(QObject *parent)
    : QObject(parent)
    , gaeacomm_commstorage_(makeCommStorage())
{
}

CommConnectionGraph::~CommConnectionGraph()
{
}

CommConnection::CommConnection()
{

}

CommConnection::CommConnection(const std::string &aid,
                               const std::string &bid,
                               const std::string modsig,
                               double frqmean,
                               double frqvarn,
                               int frqdist,
                               double wavescale,
                               uint8_t frqusage,
                               uint8_t sndrcvtype)
    : id_(0)
    , commsndaid_(aid)
    , commrcvbid_(bid)
    , modsig_(modsig)
    , frqmean_(frqmean)
    , frqvarn_(frqvarn)
    , frqdist_(frqdist)
    , wavescale_(wavescale)
    , frqusage_(frqusage)
    , sndrcvtype_(sndrcvtype)
{

}




}

