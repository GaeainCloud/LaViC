
#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "RouteGraph.h"

#include "ConnectionGraph.h"

#include "redismanager.h"
#include <QJsonArray>
#include <QJsonObject>

#include "src/OriginalDateTime.h"
#include "src/OriginalThread.h"
#include "AosKernelCommon.h"

#include "GengineCommon.h"
#include "gaeactor_comm_interface.h"
#include "easy/profiler.h"
#include "loghelper.h"
#include <CXXGraph/CXXGraph.hpp>
#include "CommClusterCommon.h"
#include "InstFieldMediaGlobals.h"

#include <memory>

using std::make_shared;

#define USING_CONCURRENT_HASHMAP

namespace iagnt {

RouteGraph::RouteGraph(QObject *parent)
    : QObject{parent}
{
    m_aids_edges_concurrent = new tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>();
}

RouteGraph &RouteGraph::getInstance()
{
    static RouteGraph routeGraph;
    return routeGraph;
}

RouteGraph::~RouteGraph()
{
    tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
    if(pdst)
    {
        delete pdst;
    }
}


void RouteGraph::add_generate_graph(const tagEdge& _tagEdge_)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    QWriteLocker _graphlocker(&m_graph_mutex);
    auto appendNode=[&](const UINT64& nodeid){
        std::string nodeidstr = QString::number(nodeid).toStdString();
        auto _nodeptr = m_graph.getNode(nodeidstr);
        if(!_nodeptr.has_value())
        {
            auto node = std::make_shared<CXXGraph::Node<NODE_ID_TYPE>>(nodeidstr, nodeid);
            m_graph.addNode(node);
        }
    };


    auto getNode_ptr =[&](const UINT64& nodeid)->std::optional<std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>>{
        std::string nodeidstr = QString::number(nodeid).toStdString();
        return m_graph.getNode(nodeidstr);
    };

    auto appendEdge=[&](const std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>& nodeid1,
                          const std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>& nodeid2,
                          const tagEdge& _tagEdge_,
                          std::shared_ptr<CXXGraph::DirectedWeightedEdge<NODE_ID_TYPE>>& edge)
    {
        double dweight = _tagEdge_.snr;
        if(dweight < 0 || fabs(dweight-0.0) < EPSILON_7)
        {
            dweight = std::numeric_limits<float>::max();
        }
        //        else if(fabs(dweight-0.0) < EPSILON_7)
        //        {
        //            dweight = 1000.0f;
        //        }
        else
        {
            dweight = 1.0f / dweight;
        }
        CXXGraph::id_t edge_id = 0;
        auto bool_edge = m_graph.findEdge(nodeid1.get(), nodeid2.get(),edge_id);
        if(bool_edge)
        {
            std::optional<std::shared_ptr<const CXXGraph::Edge<NODE_ID_TYPE>>> edgetmp = m_graph.getEdge(edge_id);
            if(edgetmp.has_value())
            {
                auto c_e = std::const_pointer_cast<CXXGraph::Edge<NODE_ID_TYPE>>(edgetmp.value());
                edge = std::dynamic_pointer_cast<CXXGraph::DirectedWeightedEdge<NODE_ID_TYPE>>(c_e);

                double oldWeight = edge->getWeight();
//                if(dweight < oldWeight)
                {
                    edge->setWeight(dweight);
                }
            }
        }
        else
        {
            const CXXGraph::Node<NODE_ID_TYPE> & node1 = *nodeid1.get();
            const CXXGraph::Node<NODE_ID_TYPE> & node2 = *nodeid2.get();
            edge = std::make_shared<CXXGraph::DirectedWeightedEdge<NODE_ID_TYPE>>(m_graph.getEdgeSet().size() + 1, node1, node2, dweight);
            //            std::cout << "add_generate_graph ++++++++++++++++++++++++++++++++++ "<<node1.getUserId()<<" "<<node2.getUserId()<<"\n";
            m_graph.addEdge(edge);
        }
    };
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// 新填节点
    appendNode(_tagEdge_.n1);
    appendNode(_tagEdge_.n2);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////

    /// 新填边
    auto node1_itor =  getNode_ptr(_tagEdge_.n1);
    auto node2_itor =  getNode_ptr(_tagEdge_.n2);

    std::shared_ptr<CXXGraph::DirectedWeightedEdge<NODE_ID_TYPE>> edge1;
    if(node1_itor.has_value() &&
        node2_itor.has_value())
    {
        appendEdge(node1_itor.value(), node2_itor.value(),_tagEdge_, edge1);
    }
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////
}

void RouteGraph::remove_generate_graph(const UINT64 &aid, const UINT64 &bid)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    QWriteLocker _graphlocker(&m_graph_mutex);
    auto getNode_ptr =[&](const UINT64& nodeid)->std::optional<std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>>{
        std::string nodeidstr = QString::number(nodeid).toStdString();
        return m_graph.getNode(nodeidstr);
    };

    auto removeEdge=[&](const std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>& nodeid1,
                          const std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>& nodeid2)
    {
        CXXGraph::id_t edge_id = 0;
        auto bool_edge = m_graph.findEdge(nodeid1.get(), nodeid2.get(),edge_id);
        if(bool_edge)
        {
            //            std::cout << "remove_generate_graph -------------------------- "<<aid<<" "<<bid<<"\n";
            m_graph.removeEdge(edge_id);
        }
    };

    auto node1_itor =  getNode_ptr(aid);
    auto node2_itor =  getNode_ptr(bid);
    if(node1_itor.has_value() &&
        node2_itor.has_value())
    {
        removeEdge(node1_itor.value(), node2_itor.value());
    }
}

void iagnt::RouteGraph::clear_invalided_edge()
{

#ifdef USING_CONCURRENT_HASHMAP
    tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
    if(pdst)
    {
        std::vector<EDGE_KEY> keys;
        keys.reserve(pdst->size());
        tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::const_iterator _exist_events_map_itor = pdst->begin();
        while (_exist_events_map_itor != pdst->end())
        {
            keys.push_back(_exist_events_map_itor->first);
            _exist_events_map_itor++;
        }

        for(int i = 0; i < keys.size(); i++)
        {
            tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::accessor _aids_edges_accessor;
            if(pdst->find(_aids_edges_accessor, keys[i]))
            {
                const QPair<UINT64, UINT64> & edge_pair = _aids_edges_accessor->first;
                const tagEdgeSum &_tagEdgeSum = _aids_edges_accessor->second;
                if(_tagEdgeSum._edges.empty())
                {
                    tagEdge _tagEdge_positive(edge_pair.first, edge_pair.second, _tagEdgeSum._snr, _tagEdgeSum._sinr, true);
                    tagEdge _tagEdge_negative(edge_pair.second, edge_pair.first, _tagEdgeSum._snr, _tagEdgeSum._sinr, false);

                    remove_generate_graph(edge_pair.first, edge_pair.second);
                    remove_generate_graph(edge_pair.second, edge_pair.first);
                    pdst->erase(_aids_edges_accessor);
                }
            }
        }
    }


#else
    QWriteLocker locker(&m_aids_edges_mutex);
    auto itor = m_aids_edges.begin();
    while(itor != m_aids_edges.end())
    {
        const QPair<UINT64, UINT64> & edge_pair = itor->first;
        const tagEdgeSum &_tagEdgeSum = itor->second;
        if(_tagEdgeSum._edges.empty())
        {
            tagEdge _tagEdge_positive(edge_pair.first, edge_pair.second, _tagEdgeSum._snr, _tagEdgeSum._sinr, true);
            tagEdge _tagEdge_negative(edge_pair.second, edge_pair.first, _tagEdgeSum._snr, _tagEdgeSum._sinr, false);

            remove_generate_graph(edge_pair.first, edge_pair.second);
            remove_generate_graph(edge_pair.second, edge_pair.first);
            itor = m_aids_edges.erase(itor);
            continue;
        }
        itor++;
    }
#endif

}

void iagnt::RouteGraph::reset_edge_status()
{
#ifdef USING_CONCURRENT_HASHMAP
    tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
    if(pdst)
    {
        std::vector<EDGE_KEY> keys;
        keys.reserve(pdst->size());
        tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::const_iterator _exist_events_map_itor = pdst->begin();
        while (_exist_events_map_itor != pdst->end())
        {
            keys.push_back(_exist_events_map_itor->first);
            _exist_events_map_itor++;
        }

        for(int i = 0; i < keys.size(); i++)
        {
            tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::accessor _aids_edges_accessor;
            if(pdst->find(_aids_edges_accessor, keys[i]))
            {
                _aids_edges_accessor->second._edges = std::unordered_map<UINT64,gaeacomm::EdgeInformation>();
            }
        }
    }
#else
    QWriteLocker locker(&m_aids_edges_mutex);
    auto itor = m_aids_edges.begin();
    while(itor != m_aids_edges.end())
    {
        itor->second._edges = std::unordered_map<UINT64,gaeacomm::EdgeInformation>();
        itor++;
    }
#endif
}

void iagnt::RouteGraph::update_edge_info(gaeacomm::EdgeInformation &&_edgeinfo)
{
    const UINT64 &aid = _edgeinfo.n1;
    const UINT64 &bid = _edgeinfo.n2;
    const UINT64 &modsig = _edgeinfo.modsig_id;
    const UINT64 &frqusage = _edgeinfo.frqusage;
    double _snr = _edgeinfo.snr;
    double _sinr = _edgeinfo.sinr;
    if(_edgeinfo.bvalid)
    {
        bool _nodeCanRelay = false;
        if(frqusage == ifldmd::WAVE_PTY_USAGE___COMM___)
        {
            _nodeCanRelay = true;
        }
        QWriteLocker locker(&m_aids_edges_nodeCanRelay_mutex);

        auto itor = m_aids_edges_nodeCanRelay.find(aid);
        if(itor == m_aids_edges_nodeCanRelay.end())
        {
            m_aids_edges_nodeCanRelay.insert(std::make_pair(aid, _nodeCanRelay));
        }
        else
        {
            itor->second = _nodeCanRelay;
        }

        itor = m_aids_edges_nodeCanRelay.find(bid);
        if(itor == m_aids_edges_nodeCanRelay.end())
        {
            m_aids_edges_nodeCanRelay.insert(std::make_pair(bid, false));
        }
    }
#ifdef USING_CONCURRENT_HASHMAP
    QPair<UINT64, UINT64> edge_pair = qMakePair(aid, bid);
    tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
    if(pdst)
    {
        tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::accessor _aids_edges_accessor;
        if(pdst->find(_aids_edges_accessor, edge_pair))
        {
            tagEdgeSum &_tagEdgeSum = _aids_edges_accessor->second;
            std::unordered_map<UINT64,gaeacomm::EdgeInformation> &modsig_edge_infos = _tagEdgeSum._edges;
            if(_edgeinfo.bvalid)
            {
                auto modsig_edge_infos_itor = modsig_edge_infos.find(modsig);
                if(modsig_edge_infos_itor == modsig_edge_infos.end())
                {
                    modsig_edge_infos.insert(std::make_pair(modsig, std::move(_edgeinfo)));
                }
                else
                {
                    modsig_edge_infos_itor->second = std::move(_edgeinfo);
                }
            }
            else
            {
                auto modsig_edge_infos_itor = modsig_edge_infos.find(modsig);
                if(modsig_edge_infos_itor != modsig_edge_infos.end())
                {
                    modsig_edge_infos.erase(modsig_edge_infos_itor);
                }
            }

            //if(_edgeinfo.bvalid)
            {
                std::vector<double> snrs;
                std::vector<double> sinrs;

                snrs.reserve(modsig_edge_infos.size());
                sinrs.reserve(modsig_edge_infos.size());
                auto modsig_edge_infos_itor2 = modsig_edge_infos.begin();
                while (modsig_edge_infos_itor2 != modsig_edge_infos.end())
                {
                    snrs.push_back(modsig_edge_infos_itor2->second.snr);
                    sinrs.push_back(modsig_edge_infos_itor2->second.sinr);
                    modsig_edge_infos_itor2++;
                }

                _tagEdgeSum._snr = cmmstk::CommClusterCommon::sum_snrs(snrs);
                _tagEdgeSum._sinr = cmmstk::CommClusterCommon::sum_snrs(sinrs);
            }
            ///////////////////////////////////////////////////////////////////////////////////////////////
        }
        else
        {
            if(_edgeinfo.bvalid)
            {
                std::unordered_map<UINT64,gaeacomm::EdgeInformation> modsig_edge_infos;
                modsig_edge_infos.insert(std::make_pair(modsig,std::move(_edgeinfo)));
                tagEdgeSum _tagEdgeSum{_snr,_sinr,std::move(modsig_edge_infos)};
                pdst->insert(_aids_edges_accessor, edge_pair);
                _aids_edges_accessor->second = std::move(_tagEdgeSum);
            }
        }
    }
#else
    QPair<UINT64, UINT64> edge_pair = qMakePair(aid, bid);
    QWriteLocker locker(&m_aids_edges_mutex);
    auto itor = m_aids_edges.find(edge_pair);
    if(itor != m_aids_edges.end())
    {        
        tagEdgeSum &_tagEdgeSum = itor->second;
        std::unordered_map<UINT64,gaeacomm::EdgeInformation> &modsig_edge_infos = _tagEdgeSum._edges;
        if(_edgeinfo.bvalid)
        {
            auto modsig_edge_infos_itor = modsig_edge_infos.find(modsig);
            if(modsig_edge_infos_itor == modsig_edge_infos.end())
            {
                modsig_edge_infos.insert(std::make_pair(modsig,std::move(_edgeinfo)));
            }
            else
            {
                modsig_edge_infos_itor->second = std::move(_edgeinfo);
            }
        }
        else
        {
            auto modsig_edge_infos_itor = modsig_edge_infos.find(modsig);
            if(modsig_edge_infos_itor != modsig_edge_infos.end())
            {
                modsig_edge_infos.erase(modsig_edge_infos_itor);
            }
        }
        //        if(_edgeinfo.bvalid)
        {
            std::vector<double> snrs;
            std::vector<double> sinrs;
            snrs.reserve(modsig_edge_infos.size());
            sinrs.reserve(modsig_edge_infos.size());
            auto modsig_edge_infos_itor2 = modsig_edge_infos.begin();
            while (modsig_edge_infos_itor2 != modsig_edge_infos.end())
            {
                snrs.push_back(modsig_edge_infos_itor2->second.snr);
                sinrs.push_back(modsig_edge_infos_itor2->second.sinr);
                modsig_edge_infos_itor2++;
            }

            _tagEdgeSum._snr = cmmstk::CommClusterCommon::sum_snrs(snrs);
            _tagEdgeSum._sinr = cmmstk::CommClusterCommon::sum_snrs(sinrs);
        }

        ///////////////////////////////////////////////////////////////////////////////////////////////
    }
    else
    {
        if(_edgeinfo.bvalid)
        {
            std::unordered_map<UINT64,gaeacomm::EdgeInformation> modsig_edge_infos;
            modsig_edge_infos.insert(std::make_pair(modsig, std::move(_edgeinfo)));
            tagEdgeSum _tagEdgeSum{_snr,_sinr,std::move(modsig_edge_infos)};
            m_aids_edges.insert(std::make_pair(edge_pair, std::move(_tagEdgeSum)));
        }
    }
#endif
}

void RouteGraph::refresh_edge_info()
{
#ifdef USING_CONCURRENT_HASHMAP
    tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
    if(pdst)
    {
        std::vector<EDGE_KEY> keys;
        keys.reserve(pdst->size());
        tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::const_iterator _exist_events_map_itor = pdst->begin();
        while (_exist_events_map_itor != pdst->end())
        {
            keys.push_back(_exist_events_map_itor->first);
            _exist_events_map_itor++;
        }

        for(int i = 0; i < keys.size(); i++)
        {
            tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::accessor _aids_edges_accessor;
            if(pdst->find(_aids_edges_accessor, keys[i]))
            {
                const QPair<UINT64, UINT64> & edge_pair = _aids_edges_accessor->first;
                tagEdgeSum &_tagEdgeSum = _aids_edges_accessor->second;
                bool bValid = false;
                auto _edges_itor = std::find_if(_tagEdgeSum._edges.begin(),
                                                _tagEdgeSum._edges.end(),[](const std::unordered_map<UINT64,gaeacomm::EdgeInformation>::value_type &vt){
                                                    return vt.second.bvalid;
                                                });
                if(_edges_itor != _tagEdgeSum._edges.end())
                {
                    bValid = true;
                }

                if(_tagEdgeSum._edges.empty() || !bValid)
                {
                    remove_generate_graph(edge_pair.first, edge_pair.second);
                    remove_generate_graph(edge_pair.second, edge_pair.first);
                    pdst->erase(_aids_edges_accessor);
                }
                else
                {
                    tagEdge _tagEdge_positive(edge_pair.first, edge_pair.second, _tagEdgeSum._snr, _tagEdgeSum._sinr, true);
                    tagEdge _tagEdge_negative(edge_pair.second, edge_pair.first, _tagEdgeSum._snr, _tagEdgeSum._sinr, false);
                    add_generate_graph(_tagEdge_positive);
                    add_generate_graph(_tagEdge_negative);
                }
            }
        }
    }
#else
    QWriteLocker locker(&m_aids_edges_mutex);
    auto itor = m_aids_edges.begin();
    while(itor != m_aids_edges.end())
    {
        const QPair<UINT64, UINT64> & edge_pair = itor->first;
        tagEdgeSum &_tagEdgeSum = itor->second;

        bool bValid = false;
        auto _edges_itor = std::find_if(_tagEdgeSum._edges.begin(),
                                        _tagEdgeSum._edges.end(),[](const std::unordered_map<UINT64,gaeacomm::EdgeInformation>::value_type &vt){
                                            return vt.second.bvalid;
                                        });
        if(_edges_itor != _tagEdgeSum._edges.end())
        {
            bValid = true;
        }
        if(_tagEdgeSum._edges.empty() || !bValid)
        {
            remove_generate_graph(edge_pair.first, edge_pair.second);
            remove_generate_graph(edge_pair.second, edge_pair.first);
            itor = m_aids_edges.erase(itor);
            continue;
        }
        else
        {
            tagEdge _tagEdge_positive(edge_pair.first, edge_pair.second, _tagEdgeSum._snr, _tagEdgeSum._sinr, true);
            tagEdge _tagEdge_negative(edge_pair.second, edge_pair.first, _tagEdgeSum._snr, _tagEdgeSum._sinr, false);
            add_generate_graph(_tagEdge_positive,_tagEdge_negative);
        }
        itor++;
    }
#endif
}

RouteGraph::tagEdgeSum RouteGraph::get_edge_info(const UINT64 &aid, const UINT64 &bid)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    QPair<UINT64, UINT64> edge_pair = qMakePair(aid, bid);
#ifdef USING_CONCURRENT_HASHMAP
    tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
    if(pdst)
    {
        tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::const_accessor _aids_edges_accessor;
        if(pdst->find(_aids_edges_accessor, edge_pair))
        {
            return _aids_edges_accessor->second;
        }
    }
#else

    QReadLocker locker(&m_aids_edges_mutex);
    auto itor = m_aids_edges.find(edge_pair);
    if(itor != m_aids_edges.end())
    {
        return itor->second;
    }
#endif
    return RouteGraph::tagEdgeSum{0.0, 0.0, std::unordered_map<UINT64,gaeacomm::EdgeInformation>()};
}

std::unordered_set<QString> RouteGraph::get_node_neighbors(const UINT64 &agentid, const E_NODE_TYPE& e_node_type /*= E_NODE_TYPE_EDGE_SRC*/)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    std::unordered_set<QString> ret;
    auto getNode_ptr =[&](const UINT64& nodeid)->std::optional<std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>>{
        QReadLocker _graphlocker(&m_graph_mutex);
        std::string nodeidstr = QString::number(nodeid).toStdString();
        return m_graph.getNode(nodeidstr);
    };
    std::vector<QString> ret_neighboritem;
    auto node1_itor =  getNode_ptr(agentid);
    if(node1_itor.has_value())
    {
        QReadLocker _graphlocker(&m_graph_mutex);
        auto neighbors = m_graph.outNeighbors(node1_itor.value());
        ret_neighboritem.reserve(neighbors.size());
        for(auto item:neighbors)
        {
            QString neighboritem =  QString::fromStdString(item->getUserId());
            ret_neighboritem.push_back(neighboritem);
        }
    }
    for(auto neighboritem:ret_neighboritem)
    {
        bool bappend = false;
        switch(e_node_type)
        {
        case E_NODE_TYPE_EDGE_SRC:
        {
            QPair<UINT64, UINT64> edge_pair = qMakePair(agentid,neighboritem.toULongLong());

#ifdef USING_CONCURRENT_HASHMAP
            tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
            if(pdst)
            {
                tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::accessor _aids_edges_accessor;
                if(pdst->find(_aids_edges_accessor, edge_pair))
                {
                    bappend = true;
                }
            }
#else
            {
                QReadLocker locker(&m_aids_edges_mutex);
                auto itor = m_aids_edges.find(edge_pair);
                if(itor != m_aids_edges.end())
                {
                    bappend = true;
                }
            }
#endif
        }break;
        case E_NODE_TYPE_EDGE_DST:
        {
            QPair<UINT64, UINT64> edge_pair = qMakePair(neighboritem.toULongLong(), agentid);
#ifdef USING_CONCURRENT_HASHMAP
            tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
            if(pdst)
            {
                tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::accessor _aids_edges_accessor;
                if(pdst->find(_aids_edges_accessor, edge_pair))
                {
                    bappend = true;
                }
            }
#else
            {
                QReadLocker locker(&m_aids_edges_mutex);
                auto itor = m_aids_edges.find(edge_pair);
                if(itor != m_aids_edges.end())
                {
                    bappend = true;
                }
            }
#endif
        }break;
        case E_NODE_TYPE_EDGE_BOTH:
        {
            bappend = true;
        }break;
        }

        if(bappend)
        {
            ret.insert(neighboritem);
        }
    }
    return ret;
}

std::optional<std::vector<CXXGraph::Node<NODE_ID_TYPE>>> RouteGraph::depth_first_search(const UINT64 &agentid)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    std::unordered_set<QString> ret;
    auto getNode_ptr =[&](const UINT64& nodeid)->std::optional<std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>>{
        QReadLocker _graphlocker(&m_graph_mutex);
        std::string nodeidstr = QString::number(nodeid).toStdString();
        return m_graph.getNode(nodeidstr);
    };
    auto node1_itor =  getNode_ptr(agentid);

    if(node1_itor.has_value())
    {
        QReadLocker _graphlocker(&m_graph_mutex);
        return m_graph.depth_first_search(*node1_itor.value());
    }
    return std::nullopt;
}

std::optional<std::vector<CXXGraph::Node<NODE_ID_TYPE>>> RouteGraph::breadth_first_search(const UINT64 &agentid)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    std::unordered_set<QString> ret;
    auto getNode_ptr =[&](const UINT64& nodeid)->std::optional<std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>>{
        QReadLocker _graphlocker(&m_graph_mutex);
        std::string nodeidstr = QString::number(nodeid).toStdString();
        return m_graph.getNode(nodeidstr);
    };
    auto node1_itor =  getNode_ptr(agentid);

    if(node1_itor.has_value())
    {
        QReadLocker _graphlocker(&m_graph_mutex);
        return m_graph.breadth_first_search(*node1_itor.value());
    }
    return std::nullopt;
}


void RouteGraph::printfEdges()
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    QReadLocker _graphlocker(&m_graph_mutex);
    auto edgeset = m_graph.getEdgeSet();
    auto it = edgeset.begin();
    while(it != edgeset.end())
    {        
        auto edge = dynamic_cast<CXXGraph::DirectedWeightedEdge<NODE_ID_TYPE>*>(const_cast<CXXGraph::Edge<NODE_ID_TYPE>*>(it->get()));
        auto pair_node = edge->getNodePair();
        std::cout <<"{["<<pair_node.first->getId()<<" , "<<pair_node.first->getUserId()<<" , "<<pair_node.first->getData()<<"] , ["<<pair_node.second->getId()<<" , "<<pair_node.second->getUserId()<<" , "<<pair_node.second->getData()<<"]} : "<< *edge << "\n";
        it++;
    }
}

void RouteGraph::printfNodes()
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    QReadLocker _graphlocker(&m_graph_mutex);
    auto nodeset = m_graph.getNodeSet();
    auto it = nodeset.begin();
    while(it != nodeset.end())
    {
        auto _node = it->get();
        std::cout <<"["<<_node->getId()<<" , "<<_node->getUserId()<<" , "<<_node->getData()<<"]\n";
        it++;
    }
}

QJsonArray RouteGraph::getNodes()
{
    QJsonArray nodes;
    EASY_FUNCTION(profiler::colors::SkyBlue)
    std::vector<UINT64> _nodes;
    {
        QReadLocker _graphlocker(&m_graph_mutex);
        auto nodeset = m_graph.getNodeSet();
        _nodes.reserve(nodeset.size());
        auto it = nodeset.begin();
        while(it != nodeset.end())
        {
            auto _node = it->get();
            _nodes.push_back(_node->getData());
            it++;
        }
    }

    for (int i = 0; i < _nodes.size(); ++i)
    {
        const UINT64& node_agent_id = _nodes.at(i);
        QJsonObject nodejo;
        nodejo.insert("nodeSig", QString::number(node_agent_id));

        bool nodeCanRelay = false;
        {
            QReadLocker locker(&m_aids_edges_nodeCanRelay_mutex);

            auto itor = m_aids_edges_nodeCanRelay.find(node_agent_id);
            if(itor != m_aids_edges_nodeCanRelay.end())
            {
                nodeCanRelay = itor->second;
            }
        }
        nodejo.insert("nodeCanRelay", nodeCanRelay);
        nodes.append(nodejo);
    }

    return nodes;
}

QJsonArray RouteGraph::getEdges()
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    std::unordered_map<QPair<UINT64,UINT64>,std::tuple<bool ,bool>> edges_key;
    {
        QReadLocker _graphlocker(&m_graph_mutex);
        auto edgeset = m_graph.getEdgeSet();
        auto it = edgeset.begin();
        while(it != edgeset.end())
        {
            auto edge = dynamic_cast<CXXGraph::DirectedWeightedEdge<NODE_ID_TYPE>*>(const_cast<CXXGraph::Edge<NODE_ID_TYPE>*>(it->get()));
            auto pair_node = edge->getNodePair();
            QPair<UINT64,UINT64> edge_positive_key = qMakePair(pair_node.first->getData(), pair_node.second->getData());
            QPair<UINT64,UINT64> edge_negative_key = qMakePair(pair_node.second->getData(), pair_node.first->getData());

            //检查是否是存在项的negative
            auto edge_negative_itor = edges_key.find(edge_negative_key);
            if(edge_negative_itor != edges_key.end())
            {
                std::get<1>(edge_negative_itor->second) = true;
            }
            else
            {
                auto edge_positive_itor = edges_key.find(edge_positive_key);
                if(edge_positive_itor == edges_key.end())
                {
                    edges_key.insert(std::make_pair(std::move(edge_positive_key), std::make_tuple(true, false)));
                }
            }
            it++;
        }

    }

    auto get_edge_info=[&](QJsonObject& jo,const QPair<UINT64, UINT64>& edge_pair)
    {
#ifdef USING_CONCURRENT_HASHMAP
        tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>* pdst = reinterpret_cast<tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>*>(m_aids_edges_concurrent);
        if(pdst)
        {
            tbb::concurrent_hash_map<EDGE_KEY,tagEdgeSum>::accessor _aids_edges_accessor;
            if(pdst->find(_aids_edges_accessor, edge_pair))
            {
                tagEdgeSum &_tagEdgeSum = _aids_edges_accessor->second;
                std::unordered_map<UINT64,gaeacomm::EdgeInformation> &modsig_edge_infos = _tagEdgeSum._edges;

                QJsonArray modsig;
                QJsonArray snr;
                QJsonArray sinr;
                QJsonArray bandwidth;
                QJsonArray vardefs;
                QJsonArray varpools;

                auto modsig_edge_infos_itor = modsig_edge_infos.begin();
                while(modsig_edge_infos_itor != modsig_edge_infos.end())
                {
                    modsig.push_back(QString::number(modsig_edge_infos_itor->first));
                    snr.push_back(modsig_edge_infos_itor->second.snr);
                    sinr.push_back(modsig_edge_infos_itor->second.sinr);
                    bandwidth.push_back(modsig_edge_infos_itor->second.bandwidth);
                    auto vardefsitem = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(modsig_edge_infos_itor->second.vardefs));
                    vardefs.push_back(vardefsitem.value("vardefs"));
                    auto varpoolsitem = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(modsig_edge_infos_itor->second.varpools));
                    varpools.push_back(varpoolsitem.value("varpools"));

                    modsig_edge_infos_itor++;
                }

                jo.insert("modsig",modsig);
                jo.insert("snr",snr);
                jo.insert("sinr",sinr);
                jo.insert("bandwidth",bandwidth);
                jo.insert("vardefs",vardefs);
                jo.insert("varpools",varpools);
            }
        }
#else
        {
            QReadLocker locker(&m_aids_edges_mutex);
            auto itor = m_aids_edges.find(edge_pair);
            if(itor != m_aids_edges.end())
            {
                tagEdgeSum &_tagEdgeSum = itor->second;
                std::unordered_map<UINT64,gaeacomm::EdgeInformation> &modsig_edge_infos = _tagEdgeSum._edges;
                QJsonArray modsig;
                QJsonArray snr;
                QJsonArray sinr;
                QJsonArray bandwidth;
                QJsonArray vardefs;
                QJsonArray varpools;

                auto modsig_edge_infos_itor = modsig_edge_infos.begin();
                while(modsig_edge_infos_itor != modsig_edge_infos.end())
                {
                    modsig.push_back(QString::number(modsig_edge_infos_itor->first));
                    snr.push_back(modsig_edge_infos_itor->second.snr);
                    sinr.push_back(modsig_edge_infos_itor->second.sinr);
                    bandwidth.push_back(modsig_edge_infos_itor->second.bandwidth);
                    auto vardefsitem = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(modsig_edge_infos_itor->second.vardefs));
                    vardefs.push_back(vardefsitem.value("vardefs"));
                    auto varpoolsitem = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(modsig_edge_infos_itor->second.varpools));
                    varpools.push_back(varpoolsitem.value("varpools"));

                    modsig_edge_infos_itor++;
                }

                jo.insert("modsig",modsig);
                jo.insert("snr",snr);
                jo.insert("sinr",sinr);
                jo.insert("bandwidth",bandwidth);
                jo.insert("vardefs",vardefs);
                jo.insert("varpools",varpools);
            }
        }
#endif
    };

    QJsonArray edges;
    auto edges_id_itor = edges_key.begin();
    while(edges_id_itor != edges_key.end())
    {
        const QPair<UINT64,UINT64>& edge_positive_key = edges_id_itor->first;
        QPair<UINT64,UINT64> edge_negative_key = qMakePair(edges_id_itor->first.second, edges_id_itor->first.first);
        QJsonObject edgejo;
        edgejo.insert("n1", QString::number(edge_positive_key.first));
        edgejo.insert("n2", QString::number(edge_positive_key.second));
        int32_t linkStatus = 0;
        edgejo.insert("linkStatus", linkStatus);
        std::tuple<bool ,bool> edge_exist_status = edges_id_itor->second;
        if(std::get<0>(edge_exist_status))
        {
            QJsonObject positive;
            get_edge_info(positive, edge_positive_key);
            edgejo.insert("positive",positive);
        }
        if(std::get<1>(edge_exist_status))
        {
            QJsonObject negative;
            get_edge_info(negative, edge_negative_key);
            edgejo.insert("negative",negative);
        }
        edges.push_back(edgejo);
        edges_id_itor++;
    }
    return edges;
}

QJsonObject RouteGraph::getNodeEdges()
{
    QJsonObject ret;
    ret.insert("nodes",getNodes());
    ret.insert("edges",getEdges());
    return ret;
}

std::vector<CXXGraph::DijkstraResult> RouteGraph::generate_graph_paths(const std::vector<QPair<UINT64, UINT64>>& pairnodes)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    std::vector<CXXGraph::DijkstraResult> rets;
    rets.reserve(pairnodes.size());
    QReadLocker _graphlocker(&m_graph_mutex);

    auto getNode_ptr =[&](const UINT64& nodeid)->std::optional<std::shared_ptr<const CXXGraph::Node<NODE_ID_TYPE>>>
    {
        std::string nodeidstr = QString::number(nodeid).toStdString();
        return m_graph.getNode(nodeidstr);
    };

    for(int index = 0; index < pairnodes.size(); index++)
    {
        auto pairnode_ = pairnodes.at(index);
        auto node1_itor =  getNode_ptr(pairnode_.first);
        auto node2_itor =  getNode_ptr(pairnode_.second);

        if(node1_itor.has_value() &&
            node2_itor.has_value())
        {
            auto res = m_graph.dijkstra(*node1_itor.value(), *node2_itor.value());
            rets.push_back(res);
        }
    }
    return rets;
}

}


