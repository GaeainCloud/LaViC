#ifndef ROUTEGRAPH_H
#define ROUTEGRAPH_H

#include <QObject>
#include "base_define.h"
//#include "gaeactor_comm_interface.h"

#include <QReadWriteLock>

#include <algorithm>
#include <CXXGraph/CXXGraph.hpp>
#include <unordered_map>
#include "instagent_export_globals.h"
#include "GaeaComm.h"


namespace stdutils
{
class OriThread;
};



typedef UINT64 NODE_ID_TYPE;


namespace iagnt {
class INSTAGENT_EXPORT RouteGraph : public QObject
{
    Q_OBJECT
public:
    struct tagEdge
    {
        double snr;
        double sinr;
        UINT64 n1;
        UINT64 n2;
        bool positive;
        tagEdge()
            {

            };


        tagEdge(const UINT64& _n1,
                const UINT64& _n2,
                const double& _snr,
                const double& _sinr,
                bool _positive)
            :
            snr(_snr),
            sinr(_sinr),
            n1(_n1),
            n2(_n2),
            positive(_positive)
            {

            };
    };

    struct tagEdgeSum
    {
        double _snr;
        double _sinr;
        std::unordered_map<UINT64,gaeacomm::EdgeInformation> _edges;
    };

    enum E_NODE_TYPE
    {
        E_NODE_TYPE_EDGE_SRC = 0x01,
        E_NODE_TYPE_EDGE_DST = 0x02,
        E_NODE_TYPE_EDGE_BOTH = E_NODE_TYPE_EDGE_SRC |\
                                E_NODE_TYPE_EDGE_DST,
    };

    static RouteGraph & getInstance();
    ~RouteGraph();

    void printfEdges();
    void printfNodes();

    QJsonArray getNodes();
    QJsonArray getEdges();
    QJsonObject getNodeEdges();

    std::vector<CXXGraph::DijkstraResult> generate_graph_paths(const std::vector<QPair<UINT64, UINT64> > &pairnodes);
    void add_generate_graph(const tagEdge& _tagEdge_positive);
    void remove_generate_graph(const UINT64 &aid, const UINT64 &bid);

    void clear_invalided_edge();
    void reset_edge_status();
    void update_edge_info(gaeacomm::EdgeInformation &&_edgeinfo);

    void refresh_edge_info();
    tagEdgeSum get_edge_info(const UINT64 &aid, const UINT64 &bid);

    std::unordered_set<QString> get_node_neighbors(const UINT64 &agentid, const E_NODE_TYPE& e_node_type = E_NODE_TYPE_EDGE_SRC);

    std::optional<std::vector< CXXGraph::Node<NODE_ID_TYPE>>> depth_first_search(const UINT64 &agentid);
    std::optional<std::vector< CXXGraph::Node<NODE_ID_TYPE>>> breadth_first_search(const UINT64 &agentid);
private:
    explicit RouteGraph(QObject *parent = nullptr);
public:
    QReadWriteLock m_graph_mutex;
    CXXGraph::Graph<NODE_ID_TYPE> m_graph;

    typedef QPair<UINT64, UINT64> EDGE_KEY;
    void * m_aids_edges_concurrent;

    QReadWriteLock m_aids_edges_mutex;
    std::unordered_map<QPair<UINT64, UINT64>,tagEdgeSum> m_aids_edges;


    QReadWriteLock m_aids_edges_nodeCanRelay_mutex;
    std::unordered_map<UINT64, bool> m_aids_edges_nodeCanRelay;
};

}



#endif // COMMPHYSICALLAYERSERVICEMANAGER_H
