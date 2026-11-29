#include "Hdf5SaveHandle.h"
#include "settingsconfig.h"
#include "src/OriginalDateTime.h"
#ifdef Q_OS_WIN32
#elif defined(Q_OS_LINUX)
int memcpy_s(void *det, size_t detSize, const void * src, size_t srcSize)
{
    uint8_t errorcode = 0;
    if (srcSize > detSize || src == NULL || det == NULL)
    {
        if (srcSize > detSize)
        {
            memcpy(det, src, detSize-1);
        }
        else if (src == NULL || det == NULL)
        {
            errorcode = 2;
        }
        return -1;
    }
    else
    {
        memcpy(det, src, srcSize);
    }
    return 1;
}
#endif

using namespace H5;


namespace geactorprocessmonitor {
HDF5SaveHandle::HDF5SaveHandle(QObject *parent)
    : QObject(parent)
    , pfile(nullptr)
{

    qRegisterMetaType<UINT64>("UINT64");
    qRegisterMetaType<INT32>("INT32");
    qRegisterMetaType<std::string>("std::string");
    qRegisterMetaType<tagAgentPos>("tagAgentPos");
    qRegisterMetaType<tagUserDefs>("tagUserDefs");
    qRegisterMetaType<tagIntervalVar>("tagIntervalVar");
    qRegisterMetaType<QHash<QString, QString>>("QHash<QString, QString>");

    connect(this,&HDF5SaveHandle::update_agentpos_sig,this,&HDF5SaveHandle::update_agentpos_slot);
    connect(this,&HDF5SaveHandle::update_userdef_sig,this,&HDF5SaveHandle::update_userdef_slot);
    connect(this,&HDF5SaveHandle::update_intervalvar_sig,this,&HDF5SaveHandle::update_intervalvar_slot);

    QString file_name = QString("%1/%2_debuginfo.h5").arg(SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_DEBUGINFO_CFG)).arg(QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()));

    // 定义复合数据类型
    agentPos_CompType = H5::CompType(sizeof(tagAgentPos));
    agentPos_CompType.insertMember("infoindex", HOFFSET(tagAgentPos, infoindex), H5::PredType::NATIVE_UINT64);
    agentPos_CompType.insertMember("messagecode", HOFFSET(tagAgentPos, messagecode), H5::PredType::NATIVE_INT32);
    agentPos_CompType.insertMember("agentid", HOFFSET(tagAgentPos, agentid), H5::PredType::NATIVE_UINT64);
    agentPos_CompType.insertMember("timestamp", HOFFSET(tagAgentPos, timestamp), H5::PredType::NATIVE_UINT64);

    agentPos_CompType.insertMember("doeconfigsig", HOFFSET(tagAgentPos, doeconfigsig), H5::StrType(H5::PredType::C_S1, 32));
    agentPos_CompType.insertMember("doeinstsignature", HOFFSET(tagAgentPos, doeinstsignature), H5::StrType(H5::PredType::C_S1, 32));
    agentPos_CompType.insertMember("agentkeyword", HOFFSET(tagAgentPos, agentkeyword), H5::StrType(H5::PredType::C_S1, 64));
    agentPos_CompType.insertMember("sim_time", HOFFSET(tagAgentPos, sim_time), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("time_step", HOFFSET(tagAgentPos, time_step), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("path_length", HOFFSET(tagAgentPos, path_length), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("longitude", HOFFSET(tagAgentPos, longitude), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("latitude", HOFFSET(tagAgentPos, latitude), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("amsl", HOFFSET(tagAgentPos, amsl), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("ref", HOFFSET(tagAgentPos, ref), H5::PredType::NATIVE_INT32);
    agentPos_CompType.insertMember("roll", HOFFSET(tagAgentPos, roll), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("pitch", HOFFSET(tagAgentPos, pitch), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("yaw", HOFFSET(tagAgentPos, yaw), H5::PredType::NATIVE_DOUBLE);
    agentPos_CompType.insertMember("speed", HOFFSET(tagAgentPos, speed), H5::PredType::NATIVE_DOUBLE);

    agentPos_CompType.insertMember("missionable", HOFFSET(tagAgentPos, missionable), H5::PredType::NATIVE_INT32);
    agentPos_CompType.insertMember("isnavigating", HOFFSET(tagAgentPos, isnavigating), H5::PredType::NATIVE_INT32);
    agentPos_CompType.insertMember("working_AgentLifeSpanstatus", HOFFSET(tagAgentPos, working_AgentLifeSpanstatus), H5::PredType::NATIVE_INT32);
    agentPos_CompType.insertMember("clear_AgentLifeSpanstatus", HOFFSET(tagAgentPos, clear_AgentLifeSpanstatus), H5::PredType::NATIVE_INT32);
    agentPos_CompType.insertMember("parentagentid", HOFFSET(tagAgentPos, parentagentid), H5::PredType::NATIVE_UINT64);


    userDefs_CompType = H5::CompType(sizeof(tagUserDefs));
    userDefs_CompType.insertMember("infoindex", HOFFSET(tagUserDefs, infoindex), H5::PredType::NATIVE_UINT64);
    userDefs_CompType.insertMember("messagecode", HOFFSET(tagUserDefs, messagecode), H5::PredType::NATIVE_INT32);
    userDefs_CompType.insertMember("agentid", HOFFSET(tagUserDefs, agentid), H5::PredType::NATIVE_UINT64);
    userDefs_CompType.insertMember("timestamp", HOFFSET(tagUserDefs, timestamp), H5::PredType::NATIVE_UINT64);
    userDefs_CompType.insertMember("doeconfigsig", HOFFSET(tagUserDefs, doeconfigsig), H5::StrType(H5::PredType::C_S1, 32));
    userDefs_CompType.insertMember("doeinstsignature", HOFFSET(tagUserDefs, doeinstsignature), H5::StrType(H5::PredType::C_S1, 32));
    userDefs_CompType.insertMember("sim_time", HOFFSET(tagUserDefs, sim_time), H5::PredType::NATIVE_DOUBLE);
    userDefs_CompType.insertMember("userdefs_content", HOFFSET(tagUserDefs, userdefs_content), H5::StrType(H5::PredType::C_S1, H5T_VARIABLE));



    intervalvar_CompType = H5::CompType(sizeof(tagIntervalVar));
    intervalvar_CompType.insertMember("infoindex", HOFFSET(tagIntervalVar, infoindex), H5::PredType::NATIVE_UINT64);
    intervalvar_CompType.insertMember("messagecode", HOFFSET(tagIntervalVar, messagecode), H5::PredType::NATIVE_INT32);
    intervalvar_CompType.insertMember("agentid", HOFFSET(tagIntervalVar, agentid), H5::PredType::NATIVE_UINT64);
    intervalvar_CompType.insertMember("timestamp", HOFFSET(tagIntervalVar, timestamp), H5::PredType::NATIVE_UINT64);
    intervalvar_CompType.insertMember("doeconfigsig", HOFFSET(tagIntervalVar, doeconfigsig), H5::StrType(H5::PredType::C_S1, 32));
    intervalvar_CompType.insertMember("doeinstsignature", HOFFSET(tagIntervalVar, doeinstsignature), H5::StrType(H5::PredType::C_S1, 32));
    intervalvar_CompType.insertMember("sim_time", HOFFSET(tagIntervalVar, sim_time), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_alon", HOFFSET(tagIntervalVar, fbb_alon), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_alat", HOFFSET(tagIntervalVar, fbb_alat), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_ahgt", HOFFSET(tagIntervalVar, fbb_ahgt), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_abdist", HOFFSET(tagIntervalVar, fbb_abdist), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_aref", HOFFSET(tagIntervalVar, fbb_aref), H5::PredType::NATIVE_INT32);
    intervalvar_CompType.insertMember("fbb_asimtime", HOFFSET(tagIntervalVar, fbb_asimtime), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_aid", HOFFSET(tagIntervalVar, fbb_aid), H5::PredType::NATIVE_UINT64);
    intervalvar_CompType.insertMember("fbb_usage", HOFFSET(tagIntervalVar, fbb_usage), H5::PredType::NATIVE_UINT8);
    intervalvar_CompType.insertMember("fbb_modsig", HOFFSET(tagIntervalVar, fbb_modsig), H5::PredType::NATIVE_UINT64);
    intervalvar_CompType.insertMember("fbb_field", HOFFSET(tagIntervalVar, fbb_field), H5::PredType::NATIVE_INT32);
    intervalvar_CompType.insertMember("fbb_poi_key", HOFFSET(tagIntervalVar, fbb_poi_key), H5::PredType::NATIVE_UINT64);
    intervalvar_CompType.insertMember("fbb_bid", HOFFSET(tagIntervalVar, fbb_bid), H5::PredType::NATIVE_UINT64);

    intervalvar_CompType.insertMember("fbb_blon", HOFFSET(tagIntervalVar, fbb_blon), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_blat", HOFFSET(tagIntervalVar, fbb_blat), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_bhgt", HOFFSET(tagIntervalVar, fbb_bhgt), H5::PredType::NATIVE_DOUBLE);

    intervalvar_CompType.insertMember("fbb_bref", HOFFSET(tagIntervalVar, fbb_bref), H5::PredType::NATIVE_INT32);

    intervalvar_CompType.insertMember("fbb_bsimtime", HOFFSET(tagIntervalVar, fbb_bsimtime), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_event_type", HOFFSET(tagIntervalVar, fbb_event_type), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_event_timestamp", HOFFSET(tagIntervalVar, fbb_event_timestamp), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_a_sensingid", HOFFSET(tagIntervalVar, fbb_a_sensingid), H5::PredType::NATIVE_UINT64);

    intervalvar_CompType.insertMember("fbb_self_id", HOFFSET(tagIntervalVar, fbb_self_id), H5::PredType::NATIVE_UINT64);

    intervalvar_CompType.insertMember("fbb_self_iffcode", HOFFSET(tagIntervalVar, fbb_self_iffcode), H5::StrType(H5::PredType::C_S1, 32));
    intervalvar_CompType.insertMember("fbb_a_iffcode", HOFFSET(tagIntervalVar, fbb_a_iffcode), H5::StrType(H5::PredType::C_S1, 32));
    intervalvar_CompType.insertMember("fbb_b_iffcode", HOFFSET(tagIntervalVar, fbb_b_iffcode), H5::StrType(H5::PredType::C_S1, 32));

    intervalvar_CompType.insertMember("fbb_sensorulidType", HOFFSET(tagIntervalVar, fbb_sensorulidType), H5::PredType::NATIVE_DOUBLE);
    intervalvar_CompType.insertMember("fbb_entityulidType", HOFFSET(tagIntervalVar, fbb_entityulidType), H5::PredType::NATIVE_DOUBLE);

    pfile = new H5File(file_name.toStdString().c_str(), H5F_ACC_TRUNC);

}

HDF5SaveHandle::~HDF5SaveHandle()
{
    std::unordered_map<UINT64, tagHdfDataSet>::iterator itor =  m_hdfDataSets.begin();
    while(itor != m_hdfDataSets.end())
    {
        if(itor->second.agentPos_dataset)
        {
            itor->second.agentPos_dataset->flush(H5F_SCOPE_LOCAL);
            delete itor->second.agentPos_dataset;
        }

        if(itor->second.userdef_dataset)
        {
            itor->second.userdef_dataset->flush(H5F_SCOPE_LOCAL);
            delete itor->second.userdef_dataset;
        }

        if(itor->second.intervalvar_dataset)
        {
            itor->second.intervalvar_dataset->flush(H5F_SCOPE_LOCAL);
            delete itor->second.intervalvar_dataset;
        }
        itor++;
    }

    if(pfile)
    {
        pfile->close();
        delete pfile;
    }
    H5close();
}

void HDF5SaveHandle::init_agentpos_dataset(const UINT64 & agentid, H5::DataSet *&agentPos_dataset, UINT32 &agentPos_dataset_count)
{
    DSetCreatPropList cparms;
    hsize_t chunk_dims[1] = {2};
    cparms.setChunk(1, chunk_dims);
    tagAgentPos _tagAgentPos;
    memset(&_tagAgentPos,0, sizeof(_tagAgentPos));
    cparms.setFillValue(agentPos_CompType, &_tagAgentPos);

    hsize_t   dims[1]    = {0};
    hsize_t   maxdims[1] = {H5S_UNLIMITED};
    DataSpace mspace1(1, dims, maxdims);
    // 创建一个数据集
    QString dataset_name = "agentpos_"+QString::number(agentid);
    agentPos_dataset = new H5::DataSet(pfile->createDataSet(dataset_name.toStdString().c_str(), agentPos_CompType, mspace1,cparms));


    agentPos_dataset_count = 0;

}

void HDF5SaveHandle::init_userdef_dataset(const UINT64 &agentid, H5::DataSet *&userdef_dataset, UINT32 &userdef_dataset_count)
{
    DSetCreatPropList cparms;
    hsize_t chunk_dims[1] = {2};
    cparms.setChunk(1, chunk_dims);
    tagUserDefs _tagUserDefs;
    _tagUserDefs.messagecode = 0;
    _tagUserDefs.agentid = 0;
    _tagUserDefs.timestamp = 0;
    _tagUserDefs.sim_time = 0;

    std::string  userdefs_content;
    memset(_tagUserDefs.doeconfigsig,0, sizeof(_tagUserDefs.doeconfigsig));

    memset(_tagUserDefs.doeinstsignature,0, sizeof(_tagUserDefs.doeinstsignature));
    _tagUserDefs.userdefs_content="";

    cparms.setFillValue(userDefs_CompType, &_tagUserDefs);

    hsize_t   dims[1]    = {0};
    hsize_t   maxdims[1] = {H5S_UNLIMITED};
    DataSpace mspace1(1, dims, maxdims);
    // 创建一个数据集
    QString dataset_name = "userdefs_"+QString::number(agentid);
    userdef_dataset = new H5::DataSet(pfile->createDataSet(dataset_name.toStdString().c_str(), userDefs_CompType, mspace1,cparms));


    userdef_dataset_count = 0;
}

void HDF5SaveHandle::init_intervalvar_dataset(const UINT64 &agentid, H5::DataSet *&intervalvar_dataset, UINT32 &intervalvar_dataset_count)
{
    DSetCreatPropList cparms;
    hsize_t chunk_dims[1] = {2};
    cparms.setChunk(1, chunk_dims);
    tagIntervalVar _tagIntervalVar;
    memset(&_tagIntervalVar,0, sizeof(_tagIntervalVar));

    cparms.setFillValue(intervalvar_CompType, &_tagIntervalVar);

    hsize_t   dims[1]    = {0};
    hsize_t   maxdims[1] = {H5S_UNLIMITED};
    DataSpace mspace1(1, dims, maxdims);
    // 创建一个数据集
    QString dataset_name = "intervalvar_"+QString::number(agentid);
    intervalvar_dataset = new H5::DataSet(pfile->createDataSet(dataset_name.toStdString().c_str(), intervalvar_CompType, mspace1,cparms));


    intervalvar_dataset_count = 0;

}

void HDF5SaveHandle::update_agentpos_slot(const UINT64 &agentid, const tagAgentPos &_tagAgentPos)
{
    if(m_hdfDataSets.find(agentid) == m_hdfDataSets.end())
    {
        tagHdfDataSet _tagTable;
        _tagTable.agentPos_dataset_count = 0;
        _tagTable.agentPos_dataset = nullptr;


        _tagTable.userdef_dataset_count = 0;
        _tagTable.userdef_dataset = nullptr;


        _tagTable.intervalvar_dataset_count = 0;
        _tagTable.intervalvar_dataset = nullptr;
        m_hdfDataSets.insert(std::make_pair(agentid,std::move(_tagTable)));
    }


    tagHdfDataSet * ptagTable = &m_hdfDataSets.at(agentid);
    if(ptagTable)
    {
        if(nullptr == ptagTable->agentPos_dataset)
        {
            init_agentpos_dataset(agentid, ptagTable->agentPos_dataset, ptagTable->agentPos_dataset_count);
        }
        hsize_t size_ex[1]={ptagTable->agentPos_dataset_count+1};
        ptagTable->agentPos_dataset->extend(size_ex);

        H5::DataSpace agentPos_dataspace = ptagTable->agentPos_dataset->getSpace();

        hsize_t start[1] = {ptagTable->agentPos_dataset_count}; // 超块起始位置
        hsize_t stride[1] = {1}; // 步长（连续选择）
        hsize_t count[1] = {1}; // 超块中的元素数量
        hsize_t block[1] = {1}; // 块大小
        agentPos_dataspace.selectHyperslab(H5S_SELECT_SET, count, start, stride, block);

        hsize_t dim1[] = {1};
        DataSpace mspace1(1, dim1);
        start[0]  = 0;
        stride[0] = 1;
        count[0]  = 1;
        block[0]  = 1;


        mspace1.selectHyperslab(H5S_SELECT_SET, count, start, stride, block);
        ptagTable->agentPos_dataset->write(&_tagAgentPos, agentPos_CompType, mspace1, agentPos_dataspace);
        ptagTable->agentPos_dataset_count++;
        if(ptagTable->agentPos_dataset_count % 100 == 0)
        {
            ptagTable->agentPos_dataset->flush(H5F_SCOPE_LOCAL);
        }
    }
}

void HDF5SaveHandle::update_userdef_slot(const UINT64 &agentid, const tagUserDefs &data)
{

    if(m_hdfDataSets.find(agentid) == m_hdfDataSets.end())
    {
        tagHdfDataSet _tagTable;
        _tagTable.agentPos_dataset_count = 0;
        _tagTable.agentPos_dataset = nullptr;


        _tagTable.userdef_dataset_count = 0;
        _tagTable.userdef_dataset = nullptr;


        _tagTable.intervalvar_dataset_count = 0;
        _tagTable.intervalvar_dataset = nullptr;
        m_hdfDataSets.insert(std::make_pair(agentid,std::move(_tagTable)));
    }


    tagHdfDataSet * ptagTable = &m_hdfDataSets.at(agentid);
    if(ptagTable)
    {
        if( nullptr == ptagTable->userdef_dataset)
        {
            init_userdef_dataset(agentid, ptagTable->userdef_dataset, ptagTable->agentPos_dataset_count);
        }
        hsize_t size_ex[1]={ptagTable->userdef_dataset_count+1};
        ptagTable->userdef_dataset->extend(size_ex);

        H5::DataSpace _dataspace = ptagTable->userdef_dataset->getSpace();

        hsize_t start[1] = {ptagTable->userdef_dataset_count}; // 超块起始位置
        hsize_t stride[1] = {1}; // 步长（连续选择）
        hsize_t count[1] = {1}; // 超块中的元素数量
        hsize_t block[1] = {1}; // 块大小
        _dataspace.selectHyperslab(H5S_SELECT_SET, count, start, stride, block);

        hsize_t dim1[] = {1};
        DataSpace mspace1(1, dim1);
        start[0]  = 0;
        stride[0] = 1;
        count[0]  = 1;
        block[0]  = 1;
        mspace1.selectHyperslab(H5S_SELECT_SET, count, start, stride, block);
        ptagTable->userdef_dataset->write(&data, userDefs_CompType, mspace1, _dataspace);
        ptagTable->userdef_dataset_count++;
        if(ptagTable->userdef_dataset_count % 100 == 0)
        {
            ptagTable->userdef_dataset->flush(H5F_SCOPE_LOCAL);
        }
    }
}

void HDF5SaveHandle::update_intervalvar_slot(const UINT64 &agentid, const tagIntervalVar &data)
{
    if(m_hdfDataSets.find(agentid) == m_hdfDataSets.end())
    {
        tagHdfDataSet _tagTable;
        _tagTable.agentPos_dataset_count = 0;
        _tagTable.agentPos_dataset = nullptr;


        _tagTable.userdef_dataset_count = 0;
        _tagTable.userdef_dataset = nullptr;


        _tagTable.intervalvar_dataset_count = 0;
        _tagTable.intervalvar_dataset = nullptr;
        m_hdfDataSets.insert(std::make_pair(agentid,std::move(_tagTable)));
    }


    tagHdfDataSet * ptagTable = &m_hdfDataSets.at(agentid);
    if(ptagTable)
    {
        if( nullptr == ptagTable->intervalvar_dataset)
        {
            init_intervalvar_dataset(agentid, ptagTable->intervalvar_dataset, ptagTable->intervalvar_dataset_count);
        }
        hsize_t size_ex[1]={ptagTable->intervalvar_dataset_count+1};
        ptagTable->intervalvar_dataset->extend(size_ex);

        H5::DataSpace agentPos_dataspace = ptagTable->intervalvar_dataset->getSpace();

        hsize_t start[1] = {ptagTable->intervalvar_dataset_count}; // 超块起始位置
        hsize_t stride[1] = {1}; // 步长（连续选择）
        hsize_t count[1] = {1}; // 超块中的元素数量
        hsize_t block[1] = {1}; // 块大小
        agentPos_dataspace.selectHyperslab(H5S_SELECT_SET, count, start, stride, block);

        hsize_t dim1[] = {1};
        DataSpace mspace1(1, dim1);
        start[0]  = 0;
        stride[0] = 1;
        count[0]  = 1;
        block[0]  = 1;
        mspace1.selectHyperslab(H5S_SELECT_SET, count, start, stride, block);
        ptagTable->intervalvar_dataset->write(&data, intervalvar_CompType, mspace1, agentPos_dataspace);
        ptagTable->intervalvar_dataset_count++;
        if(ptagTable->intervalvar_dataset_count % 100 == 0)
        {
            ptagTable->intervalvar_dataset->flush(H5F_SCOPE_LOCAL);
        }
    }
}
}



