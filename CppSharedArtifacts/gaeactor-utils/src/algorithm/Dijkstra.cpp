#pragma execution_character_set("utf-8")
#include "Dijkstra.h"

Dijkstra::Dijkstra()
    :adjmatrix(nullptr)
{

}

//析构函数
Dijkstra::~Dijkstra()
{
    for (int i = 0; i < m_max_vexnum; i++)//释放二维数组adjmatrix内存
    {
        delete this->adjmatrix[i];
    }
    delete adjmatrix;
}

//创建图
void Dijkstra::Create_graph(int maxvexnum)
{
    m_max_vexnum = maxvexnum;
    m_nodes.reserve(m_max_vexnum);
    //m_nodeptr = m_nodes.data();              //保留顶点信息，其中共有MAX_VERNUM条边
    //std::cout<<"Dijkstra   size:"<<sizeof(Node)*m_max_vexnum<<std::endl;
    adjmatrix = new WIGHT_TYPE*[m_max_vexnum];         //数组一维长度为MAX_VERNUM
	for (int i = 0; i < m_max_vexnum; i++)
	{
        adjmatrix[i] = new WIGHT_TYPE[m_max_vexnum];   //数组二维长度也为MAX_VERNUM
		for (int k = 0; k < m_max_vexnum; k++)
		{
            adjmatrix[i][k] = DIJKSTRA_MAX_VALUE;      //邻接矩阵初始化为无穷大
		}
	}
}
#if 0
void Dijkstra::init_graph(const std::vector<tagEdgeVertexIndex>& vertexs, const std::vector<tagEdge>& edges)
{
	m_usingvernum = vertexs.size();                    //初始化顶点数和边数
	m_usingedge = edges.size();
	Init_graph_vertex(vertexs);
	Init_graph_edge(edges);
}

void Dijkstra::Init_graph_vertex(const std::vector<tagEdgeVertexIndex>& vertexs)
{
	for (auto item : vertexs)
	{
        node[item.m_index].item.m_id = item.m_id;
        node[item.m_index].item.m_index = item.m_index;
		node[item.m_index].m_node_name = "v" + to_string(item.m_index) + "_" + to_string(item.m_id);
        node[item.m_index].item.m_pos = item.m_pos;
	}
}

void Dijkstra::Init_graph_edge(const std::vector<tagEdge>& edges)
{
	for (int index = 0; index < edges.size(); index++)
	{
		const tagEdge &edge = edges.at(index);
		//对邻接矩阵对应上的点赋值
		adjmatrix[edge.m_startVertex.m_index][edge.m_endVertex.m_index] = edge.weight;		
		//无向图添加上这行代码
		//adjmatrix[edge.m_endVertex.m_index][edge.m_startVertex.m_index] = edge.weight;
	}
}

#endif

//算法主体
void Dijkstra::Dijkstra_make(const tagEdgeVertexIndex*  begin)
{
    Dijkstra_make_by_id(begin->m_id,m_nodes);
}


void Dijkstra::Dijkstra_make_by_id(const TYPE_ULID& uildsrc,std::vector<Node>& nodestmp)
{
    Node *begin = getGraphNode(uildsrc,nodestmp);
	if (begin)
	{
        Dijkstra_make_by_index(begin->item.m_index,nodestmp);
	}
}

void Dijkstra::Dijkstra_make_by_index(const uint32_t &_index,std::vector<Node>& nodestmp)
{    
	int i;
    for (i = 0; i < nodestmp.size(); i++)//初始化node数组
    {
        nodestmp[i].next_Node.clear();
        nodestmp[i].next_Node.push_back(&nodestmp[i]);
        nodestmp[i].value = adjmatrix[_index][i];
        nodestmp[i].visit = false;
    }
    nodestmp[_index].value = 0;                //设置起点到起点的路径为0
    nodestmp[_index].visit = true;

	int count = 1;
	//计算剩余的顶点的最短路径（剩余this->vexnum-1个顶点）
    while (count != nodestmp.size())//计算剩余的顶点的最短路径
	{
		int temp = 0;                 //temp用于保存当前node数组中最小的那个下标
		WIGHT_TYPE min = DIJKSTRA_MAX_VALUE;          //min记录的当前的最小值
        for (i = 0; i < nodestmp.size(); i++)
        {
            if (!nodestmp[i].visit && nodestmp[i].value < min)
            {
                min = nodestmp[i].value;
				temp = i;
			}
        }
        nodestmp[temp].visit = true;      //把temp对应的顶点加入到已经找到的最短路径的集合中
		++count;
        for (i = 0; i < nodestmp.size(); i++)
        {
            //起点到T的最短路径 + T到T的邻接顶点P的权值  < 当前记录起点到P的最短路径
#ifdef USING_WIGHT_FLOAT
            if (!nodestmp[i].visit && fabs(adjmatrix[temp][i] - DIJKSTRA_MAX_VALUE) > eps6   && (nodestmp[temp].value + adjmatrix[temp][i]) < nodestmp[i].value)
#else
            if (!node[i].visit && adjmatrix[temp][i] != DIJKSTRA_MAX_VALUE && (node[temp].value + adjmatrix[temp][i]) < node[i].value)
#endif
            {
                nodestmp[i].next_Node = nodestmp[temp].next_Node;
                nodestmp[i].next_Node.push_back(&nodestmp[i]);
                nodestmp[i].value = nodestmp[temp].value + adjmatrix[temp][i];
			}
		}
	}

}

//输出路由表
void Dijkstra::print_path(const tagEdgeVertexIndex* begin)
{
    int i;
    bool flag = false;
    for (i = 0; i < this->m_nodes.size(); i++)
	{
        if (begin->m_index == i && begin->m_id == m_nodes[i].item.m_id)
		{
			flag = true;
		}
	}
	if (flag == false)
	{
		std::cout<<"can not found node\n"<<std::endl;
	}
	else
    {
        std::cout << "start:"<< "v" + to_string(begin->m_index) << std::endl;
        for (i = 0; i < this->m_nodes.size(); i++)
        {
            std::string nametmp = "v" + to_string(m_nodes[i].item.m_index) + "_" + to_string(m_nodes[i].item.m_id);
            std::cout << "dest:" << nametmp<<" ptah:";
            for (auto nextitem : m_nodes[i].next_Node)
            {
                std::string nextnametmp = "v" + to_string(nextitem->item.m_index) + "_" + to_string(nextitem->item.m_id);
                std::cout<< "-->" << nextnametmp;
			}
			std::cout << " value ";
#ifdef USING_WIGHT_FLOAT
            if (fabs(m_nodes[i].value - DIJKSTRA_MAX_VALUE) < eps6  || m_nodes[i].value < 0)
#else
            if (node[i].value == DIJKSTRA_MAX_VALUE || node[i].value < 0)
#endif
			{
				cout << "oo" << " "<<std::endl;
			}
			else
            {
                cout << m_nodes[i].value << " " << std::endl;
			}
        }
    }
    cout << endl;
}

bool Dijkstra::appendNode(const TYPE_ULID &uildsrc, const LAT_LNG &pos)
{
    QWriteLocker locker(&m_nodemutex);
	if (m_node.find(uildsrc) == m_node.end())
	{
		tagEdgeVertexIndex val;
		val.m_id = uildsrc;
		val.m_index = m_node.size();
        val.m_pos = pos;
        tagEdgeVertexIndex *ptrval = this->Add_node(val);
        m_node.insert(std::make_pair(uildsrc, ptrval));
		return true;
    }
    return false;
}

bool Dijkstra::removeNode(const TYPE_ULID &uildsrc)
{
    QWriteLocker locker(&m_nodemutex);
    auto itor = m_node.find(uildsrc);
    if (itor != m_node.end())
    {
        this->Del_node(itor->second);
        m_node.erase(itor);
        return true;
    }
    return false;
}

uint32_t Dijkstra::getGraphIndex(const TYPE_ULID &uildsrc)
{
    QReadLocker locker(&m_nodemutex);
	uint32_t _index = 0;
	auto itor = m_node.find(uildsrc);
	if (itor != m_node.end())
    {
        _index = itor->second->m_index;
	}
	return _index;
}

void Dijkstra::updateEdge(const TYPE_ULID & sensoruild,	const TYPE_ULID & entityuilddst, WIGHT_TYPE weight)
{
    QReadLocker locker(&m_nodemutex);
	auto sensoruild_itor = m_node.find(sensoruild);
	auto entityuilddst_itor = m_node.find(entityuilddst);
	if (sensoruild_itor != m_node.end() && entityuilddst_itor != m_node.end())
	{
		tagEdge edge;
        edge.m_startVertex = *sensoruild_itor->second;
        edge.m_endVertex = *entityuilddst_itor->second;
		edge.weight = weight;
		this->Modify_edge(edge);
	}
}

tagPathInfo Dijkstra::getPath(const TYPE_ULID &uildsrc, const TYPE_ULID &dst)
{
    return getPathval(uildsrc, dst, m_nodes);
}

tagPathInfo Dijkstra::getPathThreadSafe(const TYPE_ULID &uildsrc, const TYPE_ULID &dst)
{
    std::vector<Node> nodestmp;
    nodestmp.resize(m_nodes.size());
    for(int i =0; i < m_nodes.size();i++)
    {
        nodestmp[i] = m_nodes[i];
    }
    return getPathval(uildsrc, dst, nodestmp);
}

std::vector<Node*> Dijkstra::getGraphNode()
{
	std::vector<Node*> ret;
    ret.resize( this->m_nodes.size());
    for (int f = 0; f < this->m_nodes.size(); f++)    //找到起点对应的数组坐标
	{
        ret[f] = (&m_nodes[f]);
	}
	return ret;
}

Node* Dijkstra::getGraphNode(const TYPE_ULID &uildsrc, std::vector<Node> &nodestmp)
{
	Node *begin = nullptr;
    for (int i = 0; i < nodestmp.size(); i++)
    {
        if (uildsrc == nodestmp[i].item.m_id)
        {
            begin = &nodestmp[i];
			break;
		}
	}

	return begin;
}

void Dijkstra::make_dijkstra()
{
    QReadLocker locker(&m_nodemutex);
    auto itor = m_node.begin();
	while (itor != m_node.end())
	{
		this->Dijkstra_make(itor->second);
        this->print_path(itor->second);
        itor++;
    }
}

tagPathInfo Dijkstra::getPathval(const TYPE_ULID &uildsrc, const TYPE_ULID &dst, std::vector<Node> &nodestmp)
{
    tagPathInfo _ret;
    Node *begin = getGraphNode(uildsrc, nodestmp);

    Node *end = getGraphNode(dst,nodestmp);

    Dijkstra_make_by_id(uildsrc,nodestmp);
    if (nullptr == begin || nullptr == end)
    {
        std::cout << "can not found node\n" << std::endl;
    }
    else
    {
        int targetIndex = end->item.m_index;
        tagEdgeVertexIndex pathitem{ begin->item.m_index, begin->item.m_id, begin->item.m_pos};
        _ret.m_path.emplace_back(pathitem);

        tagEdgeVertexIndex endpathitem{ end->item.m_index, end->item.m_id, end->item.m_pos};
        _ret.end = std::move(endpathitem);

        for (auto nextitem : end->next_Node)
        {
            tagEdgeVertexIndex pathitem{ nextitem->item.m_index, nextitem->item.m_id, nextitem->item.m_pos};
            _ret.m_path.emplace_back(pathitem);
        }
#ifdef USING_WIGHT_FLOAT
        if (fabs(end->value - DIJKSTRA_MAX_VALUE)<eps6 || end->value < 0)
#else
        if (end->value == DIJKSTRA_MAX_VALUE || end->value < 0)
#endif
        {
            _ret.m_bValid = false;
        }
        else
        {
            _ret.m_bValid = true;
        }
        _ret.value = end->value;
    }
    return _ret;
}

bool Dijkstra::check_edge_value(const tagEdge& edge)
{
    if (edge.m_startVertex.m_index < 0 || edge.m_endVertex.m_index < 0 || edge.m_startVertex.m_index > m_nodes.size() || edge.m_endVertex.m_index > m_nodes.size() || edge.weight < 0)
	{
		return false;
	}
	return true;
}

//添加边
void Dijkstra::Modify_edge(const tagEdge& edge)
{
//    int f, t;
//	for (f = 0; f < this->m_usingvernum; f++)    //找到起点对应的数组坐标
//	{
//		if (edge.m_startVertex.m_index == f && edge.m_startVertex.m_id == node[f].item.m_id)
//		{
//			break;
//		}
//	}
//	for (t = 0; t < this->m_usingvernum; t++)    //找到终点对应的数组坐标
//	{
//		if (edge.m_endVertex.m_index == t && edge.m_endVertex.m_id == node[t].item.m_id)
//		{
//			break;
//		}
//	}
    if(edge.m_startVertex.m_index < this->m_nodes.size() && edge.m_endVertex.m_index < this->m_nodes.size())
    {
        adjmatrix[edge.m_startVertex.m_index][edge.m_endVertex.m_index] = edge.weight;              //对邻接矩阵对应上的点赋值
        //无向图添加上这行代码
        adjmatrix[edge.m_endVertex.m_index][edge.m_startVertex.m_index] = edge.weight;
    }

}

//添加顶点
tagEdgeVertexIndex *Dijkstra::Add_node(tagEdgeVertexIndex& item)
{
    Node node;
    node.item = std::move(item);
    m_nodes.emplace_back(std::move(node));
    return &m_nodes[item.m_index].item;
}

//删除顶点
void Dijkstra::Del_node(const tagEdgeVertexIndex* item)
{
    int r2, i, j, count = 0;
    for (r2 = 0; r2 < this->m_nodes.size(); r2++)
    {
        if (item->m_index == r2 && item->m_id == m_nodes[r2].item.m_id)
		{
			break;
		}
    }
    for (i = 0; i < this->m_nodes.size(); i++)  //统计与删除的顶点相关的边数
    {


#ifdef USING_WIGHT_FLOAT
        if (fabs(adjmatrix[r2][i] - DIJKSTRA_MAX_VALUE) > eps6)
#else
        if (adjmatrix[r2][i]  != DIJKSTRA_MAX_VALUE)
#endif
		{
			count++;
		}
    }

    for(i = 0;i < this->m_nodes.size(); i++)    //调整邻接矩阵
    {
        for(j = 0;j < this->m_nodes.size(); j++)//将邻接矩阵向内紧缩
        {
            if(i > r2 && j > r2)        //调整右下角部分
                adjmatrix[i-1][j-1] = adjmatrix[i][j];
            else if(i > r2)             //调整右上角部分
                adjmatrix[i-1][j] = adjmatrix[i][j];
            else if(j > r2)             //调整左下角部分
                adjmatrix[i][j-1] = adjmatrix[i][j];
        }
    }
    for(i = 0;i < this->m_nodes.size(); i++)
    {
        adjmatrix[this->m_nodes.size()][i] = DIJKSTRA_MAX_VALUE;
        adjmatrix[i][this->m_nodes.size()] = DIJKSTRA_MAX_VALUE;
    }

    int index = 0;
    auto itor  = m_nodes.begin();
    while(itor != m_nodes.end())
    {
        if(index == r2)
        {
            itor = m_nodes.erase(itor);
            break;
        }
        itor++;
    }
}



void Dijkstra::print_matrix() {
	cout << "matrix:" << endl;
	int count_row = 0; //打印行的标签
	int count_col = 0; //打印列的标签
	//开始打印
    while (count_row != this->m_nodes.size())
	{
		count_col = 0;
        while (count_col != this->m_nodes.size())
		{
#ifdef USING_WIGHT_FLOAT
            if (fabs(adjmatrix[count_row][count_col] - DIJKSTRA_MAX_VALUE) < eps6)
#else
            if (adjmatrix[count_row][count_col] == DIJKSTRA_MAX_VALUE)
#endif
			{
				cout << "oo" << " ";
			}
			else
			{
				cout << adjmatrix[count_row][count_col] << " ";
			}
			++count_col;
		}
		cout << endl;
		++count_row;
	}
}
