#ifndef HDF5_SAVE_HANDLE_H
#define HDF5_SAVE_HANDLE_H

#include <QObject>
#include "datadefine.h"


#define H5_BUILT_AS_DYNAMIC_LIB

#include <hdf5.h>
#include <H5Cpp.h>

#ifdef Q_OS_WIN32
#elif defined(Q_OS_LINUX)
extern int memcpy_s(void *det, size_t detSize, const void * src, size_t srcSize);
#endif


namespace geactorprocessmonitor {

struct tagHdfDataSet
{
    UINT32 agentPos_dataset_count;
    H5::DataSet *agentPos_dataset;


    UINT32 userdef_dataset_count;
    H5::DataSet *userdef_dataset;


    UINT32 intervalvar_dataset_count;
    H5::DataSet *intervalvar_dataset;

};



class HDF5SaveHandle : public QObject
{
    Q_OBJECT

public:
    HDF5SaveHandle(QObject *parent = nullptr);
    ~HDF5SaveHandle();
public slots:
    void update_agentpos_slot(const UINT64 &agentid, const tagAgentPos& data);
    void update_userdef_slot(const UINT64 &agentid, const tagUserDefs& data);
    void update_intervalvar_slot(const UINT64 &agentid, const tagIntervalVar& data);
private:
    void init_agentpos_dataset(const UINT64 &agentid, H5::DataSet *&agentPos_dataset, UINT32 &agentPos_dataset_count);

    void init_userdef_dataset(const UINT64 &agentid, H5::DataSet *&userdef_dataset, UINT32 &userdef_dataset_count);

    void init_intervalvar_dataset(const UINT64 &agentid, H5::DataSet *&interval_dataset, UINT32 &interval_dataset_count);
signals:
    void update_agentpos_sig(const UINT64 &agentid, const tagAgentPos& _tagAgentPos);
    void update_userdef_sig(const UINT64 &agentid, const tagUserDefs& data);
    void update_intervalvar_sig(const UINT64 &agentid, const tagIntervalVar& data);

private:

    std::unordered_map<UINT64, tagHdfDataSet> m_hdfDataSets;

    H5::CompType agentPos_CompType;
    H5::CompType userDefs_CompType;
    H5::CompType intervalvar_CompType;
    H5::H5File*pfile;
};
};
#endif // GAEACTOR_PROCESS_MONITOR_H
