#ifndef DIJKSTRA_H
#define DIJKSTRA_H
#include "gaeactor_utils_global.h"
#include <string>
#include <fstream>
#include <iostream>
#include <vector>
#define GRAPH_MAX_VEX (10000)

using namespace std;
#include "transformdata_define.h"

#ifdef USING_WIGHT_FLOAT
#define eps6 (0.000001)
#define DIJKSTRA_MAX_VALUE std::numeric_limits<float>::max()
#else
#define DIJKSTRA_MAX_VALUE INT_MAX//最大权值
#endif

#include <QReadWriteLock>

//顶点
#pragma pack(1)
struct Node
{
    tagEdgeVertexIndex item;
	vector<Node*> next_Node;//从起点开始到终点所经过的节点，不包括起点
    WIGHT_TYPE value;             //路径权值
    bool visit;            //是否访问过
    Node()
    {
        visit = false;
        value = 0;
		next_Node.clear();
    }
};
#pragma pack()

class GAEACTOR_UTILS_EXPORT Dijkstra
{
public:
    Dijkstra();
    ~Dijkstra();


    void Create_graph(int maxvexnum);
#if 0
	void init_graph(const std::vector<tagEdgeVertexIndex>& vertexs, const std::vector<tagEdge>& edges);
	void Init_graph_vertex(const std::vector<tagEdgeVertexIndex>& vertexs);                    //创建图
	void Init_graph_edge(const std::vector<tagEdge>& edges);                    //创建图
#endif
    bool appendNode(const TYPE_ULID &uildsrc, const LAT_LNG &pos);
    bool removeNode(const TYPE_ULID &uildsrc);

    void updateEdge(const TYPE_ULID & sensoruild, const TYPE_ULID & entityuilddst, WIGHT_TYPE weight);

    tagPathInfo getPath(const TYPE_ULID &uildsrc, const TYPE_ULID &dst);

    tagPathInfo getPathThreadSafe(const TYPE_ULID &uildsrc, const TYPE_ULID &dst);

private:

    void Dijkstra_make(const tagEdgeVertexIndex *from);         //迪斯拉算法求最短路径

    void Dijkstra_make_by_id(const TYPE_ULID&  uildsrc, std::vector<Node> &nodestmp);         //迪斯拉算法求最短路径

    void Dijkstra_make_by_index(const uint32_t &_index, std::vector<Node> &m_nodes);         //迪斯拉算法求最短路径
	
	bool check_edge_value(const tagEdge& edge);
    void Modify_edge(const tagEdge& edge);                        //修改边
    tagEdgeVertexIndex* Add_node(tagEdgeVertexIndex &item);                      //添加顶点
    void Del_node(const tagEdgeVertexIndex *item);                      //删除顶点

		//打印邻接矩阵
	void print_matrix();
	//打印最短路径
    void print_path(const tagEdgeVertexIndex* begin);

	uint32_t getGraphIndex(const TYPE_ULID &uildsrc);
    Node* getGraphNode(const TYPE_ULID &uildsrc,std::vector<Node> &nodestmp);

	std::vector<Node*> getGraphNode();

	void make_dijkstra();

    tagPathInfo getPathval(const TYPE_ULID &uildsrc, const TYPE_ULID &dst,std::vector<Node> &nodestmp);
private:
    WIGHT_TYPE **adjmatrix;                        //邻接矩阵
    //Node *m_nodeptr;                             //记录各个顶点最短路径的信息
    std::vector<Node> m_nodes;
	int m_max_vexnum;

    QReadWriteLock m_nodemutex;
    std::unordered_map<uint64_t, tagEdgeVertexIndex*> m_node;
};

#endif // DIJKSTRA_H

