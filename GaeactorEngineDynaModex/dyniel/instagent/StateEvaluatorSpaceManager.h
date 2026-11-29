#ifndef STATEEVALUATORSPACEMANAGER_H
#define STATEEVALUATORSPACEMANAGER_H
#include <QObject>

#include "instagent_export_globals.h"
#include "StateEvaluatorSpace.h"
namespace iagnt {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
class INSTAGENT_EXPORT StateEvaluatorSpaceManager : public QObject
{
    Q_OBJECT
public:
    StateEvaluatorSpaceManager(QObject *parent=nullptr);
    ~StateEvaluatorSpaceManager();

    void init();
    void reset();
    void clear();

    template<class T>
    void createSpaces(const QString &statename, const T& defaultval)
    {
        iagnt::E_SPACE_DATATYPE stateDataType;
        bool force_unsigned = false;
        if(std::is_floating_point<T>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_NUMBER;
        }
        else if(std::is_same<T,double>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_NUMBER;
        }
        else if(std::is_same<T,float>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_NUMBER;
        }
        else if(std::is_same<T,bool>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_BOOL;
        }
        else if(std::is_same<T,std::string>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_STRING;
        }
        else if(std::is_same<T,QByteArray>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_BYTES;
        }
        else if(std::is_same<T,POSITION_TYPE>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_POSITION;
        }
        else if(std::is_same<T,LOCATION_TYPE>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_LOCATION;
        }
        else if(std::is_same<T,WAYPOINT_TYPE>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_WAYPOINT;
        }
        else if(std::is_same<T,uint8_t>::value ||
                 std::is_same<T,int8_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER8;
        }        
        else if(std::is_same<T,uint16_t>::value ||
                 std::is_same<T,int16_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER16;
        }
        else if(std::is_same<T,uint32_t>::value ||
                 std::is_same<T,int32_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER32;
        }
        else if(std::is_same<T,uint64_t>::value ||
                 std::is_same<T,int64_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER64;
        }

        if(std::is_unsigned<T>::value)
        {
            force_unsigned = true;
        }
        else if(std::is_signed<T>::value)
        {
            force_unsigned = false;
        }

        {
            QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
            if(m_EvaluatorSpaceRefList.find(statename) == m_EvaluatorSpaceRefList.end())
            {
                StateEvaluatorSpace * pEvaluatorSpacePtr = nullptr;
                pEvaluatorSpacePtr = new StateEvaluatorSpace();
                if(pEvaluatorSpacePtr)
                {
                    pEvaluatorSpacePtr->setKernelStateDataType(statename, stateDataType, force_unsigned);
                    bool bUpdateNewValue = pEvaluatorSpacePtr->update_variable(defaultval);
                }
                EVALUATOR_SPACE_PTR ptr = pEvaluatorSpacePtr->getSpacePtr();
                m_EvaluatorSpaceRefList.insert(std::make_pair(statename, std::make_tuple(pEvaluatorSpacePtr,ptr)));
            }
        }
    }

    StateEvaluatorSpace* getEvaluatorSpaceRefPtr_or_null(const QString &statename);

    template<class T>
    bool updateEvaluatorSpace(const QString &statename, const T& setval)
    {
        StateEvaluatorSpace * ptr = getEvaluatorSpaceRefPtr_or_null(statename);
        if(ptr)
        {
            return ptr->update_variable(setval);
        }
        return false;
    }

#if 1

    template<class T>
    bool getEvaluatorSpace(const QString &statename,  T& getval)
    {
        StateEvaluatorSpace * pStateEvaluatorSpace = getEvaluatorSpaceRefPtr_or_null(statename);
        if(pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if(ptr)
            {
                if(StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE ==  pStateEvaluatorSpace->getEvaluatorType() ||
                    StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION ==  pStateEvaluatorSpace->getEvaluatorType() ||
                    StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION ==  pStateEvaluatorSpace->getEvaluatorType() ||
                    StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    memcpy(&getval, ptr,sizeof (T));
                }
            }
        }
        return false;
    }
#else

    template<class T>
    bool getEvaluatorSpace(const QString &statename,  T& getval)
    {
        StateEvaluatorSpace * pStateEvaluatorSpace = getEvaluatorSpaceRefPtr_or_null(statename);
        if(pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if(ptr)
            {
                if(StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    NUMERICAL_TYPE * dptr = reinterpret_cast<NUMERICAL_TYPE *>(ptr);
                    if(dptr)
                    {
                        if (std::is_floating_point<T>::value
                            ||
                            std::is_integral<T>::value)
                        {
                            getval = *dptr;
                        }
                        return true;
                    }
                }
//                else if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION ==  pStateEvaluatorSpace->getEvaluatorType())
//                {
//                    POSITION_TYPE * dptr = reinterpret_cast<POSITION_TYPE *>(ptr);
//                    if(dptr)
//                    {
//                        getval=*dptr;
//                    }
//                }
//                else if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION ==  pStateEvaluatorSpace->getEvaluatorType())
//                {
//                    LOCATION_TYPE * dptr = reinterpret_cast<LOCATION_TYPE *>(ptr);
//                    if(dptr)
//                    {
//                        getval=*dptr;
//                    }
//                }
//                else if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT ==  pStateEvaluatorSpace->getEvaluatorType())
//                {
//                    WAYPOINT_TYPE * dptr = reinterpret_cast<WAYPOINT_TYPE *>(ptr);
//                    if(dptr)
//                    {
//                        getval=*dptr;
//                    }
//                }
            }
        }
        return false;
    }



#ifdef WIN32
    template<>
    bool getEvaluatorSpace<POSITION_TYPE>(const QString &statename, POSITION_TYPE& getval)
#else
    bool getEvaluatorSpace(const QString &statename, POSITION_TYPE& getval)
#endif
    {
        StateEvaluatorSpace * pStateEvaluatorSpace = getEvaluatorSpaceRefPtr_or_null(statename);
        if(pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if(ptr)
            {
                if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    POSITION_TYPE * dptr = reinterpret_cast<POSITION_TYPE *>(ptr);
                    if(dptr)
                    {
                        getval=*dptr;
                        return true;
                    }
                }
            }
        }
        return false;
    }


#ifdef WIN32
    template<>
    bool getEvaluatorSpace<LOCATION_TYPE>(const QString &statename, LOCATION_TYPE& getval)
#else
    bool getEvaluatorSpace(const QString &statename, LOCATION_TYPE& getval)
#endif
    {
        StateEvaluatorSpace * pStateEvaluatorSpace = getEvaluatorSpaceRefPtr_or_null(statename);
        if(pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if(ptr)
            {
                if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    LOCATION_TYPE * dptr = reinterpret_cast<LOCATION_TYPE *>(ptr);
                    if(dptr)
                    {
                        getval=*dptr;
                        return true;
                    }
                }
            }
        }
        return false;
    }



#ifdef WIN32
    template<>
    bool getEvaluatorSpace<WAYPOINT_TYPE>(const QString &statename, WAYPOINT_TYPE& getval)
#else
    bool getEvaluatorSpace(const QString &statename, WAYPOINT_TYPE& getval)
#endif
    {
        StateEvaluatorSpace * pStateEvaluatorSpace = getEvaluatorSpaceRefPtr_or_null(statename);
        if(pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if(ptr)
            {
                if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    WAYPOINT_TYPE * dptr = reinterpret_cast<WAYPOINT_TYPE *>(ptr);
                    if(dptr)
                    {
                        getval=*dptr;
                        return true;
                    }
                }
            }
        }
        return false;
    }
#endif

#ifdef WIN32
    template<>
    bool getEvaluatorSpace<std::string>(const QString &statename, std::string& getval)
#else
    bool getEvaluatorSpace(const QString &statename, std::string& getval)
#endif
    {
        StateEvaluatorSpace * pStateEvaluatorSpace = getEvaluatorSpaceRefPtr_or_null(statename);
        if(pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if(ptr)
            {
                if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    STRING_TYPE * dptr = reinterpret_cast<STRING_TYPE *>(ptr);
                    if(dptr)
                    {
                        getval=*dptr;
                        return true;
                    }
                }
            }
        }
        return false;
    }



    void updateDataFromEvaluatorSpaceRefValid();
private:
    QReadWriteLock m_EvaluatorSpaceRefList_mutex;
    std::unordered_map<QString, std::tuple<StateEvaluatorSpace*,EVALUATOR_SPACE_PTR>> m_EvaluatorSpaceRefList;

};
#endif
}
#endif // STATEEVALUATORSPACE_H
