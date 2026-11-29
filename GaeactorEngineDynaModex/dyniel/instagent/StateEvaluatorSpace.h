#ifndef STATEEVALUATORSPACE_H
#define STATEEVALUATORSPACE_H


#include "instagent_export_globals.h"

#include <QString>
#include <QReadWriteLock>
#include <string>

typedef int8_t  INTEGER_8_TYPE;
typedef int16_t  INTEGER_16_TYPE;
typedef int32_t  INTEGER_32_TYPE;
typedef int64_t  INTEGER_64_TYPE;

typedef uint8_t  UINTEGER_8_TYPE;
typedef uint16_t  UINTEGER_16_TYPE;
typedef uint32_t  UINTEGER_32_TYPE;
typedef uint64_t  UINTEGER_64_TYPE;
typedef double  NUMERICAL_TYPE;
typedef std::string  STRING_TYPE;
typedef   void*  EVALUATOR_SPACE_PTR;



namespace iagnt {

#pragma pack(1)
/////////////////////////////////////////////////////////////////////
#define POSITION_ELEMENT_SIZE (4)
typedef struct tagSpacePosition_ref
{
    NUMERICAL_TYPE x;
    NUMERICAL_TYPE y;
    NUMERICAL_TYPE z;
    NUMERICAL_TYPE sim_timestamp;
}POSITION_TYPE_REF;

typedef struct tagSpacePosition
{
    NUMERICAL_TYPE data[POSITION_ELEMENT_SIZE];

    bool operator==(const tagSpacePosition& other)
    {
        if(this == &other)
        {
            return true;
        }
        return (0 == memcmp(data, other.data, sizeof(NUMERICAL_TYPE)*POSITION_ELEMENT_SIZE)) ? true : false;
    }
    bool operator != (const tagSpacePosition &other)
    {
        if(this == &other)
        {
            return false;
        }
        return (0 == memcmp(data, other.data, sizeof(NUMERICAL_TYPE)*POSITION_ELEMENT_SIZE)) ? false:true;
    }
}POSITION_TYPE;


typedef union tagSpacePosition_ref_ex
{
    POSITION_TYPE position;
    POSITION_TYPE_REF position_ref;
}POSITION_TYPE_REF_EX;

/////////////////////////////////////////////////////////////////////
#define LOCATION_ELEMENT_SIZE (5)
typedef struct tagSpaceLocation_ref
{
    NUMERICAL_TYPE lon;
    NUMERICAL_TYPE lat;
    NUMERICAL_TYPE hgt;
    NUMERICAL_TYPE ref;
    NUMERICAL_TYPE sim_timestamp;
}LOCATION_TYPE_REF;

typedef struct tagSpaceLocation
{
    NUMERICAL_TYPE data[LOCATION_ELEMENT_SIZE];
    bool operator==(const tagSpaceLocation& other)
    {
        if(this == &other)
        {
            return true;
        }
        return (0 == memcmp(data, other.data, sizeof(NUMERICAL_TYPE)*LOCATION_ELEMENT_SIZE)) ? true : false;
    }
    bool operator != (const tagSpaceLocation &other)
    {
        if(this == &other)
        {
            return false;
        }
        return (0 == memcmp(data, other.data, sizeof(NUMERICAL_TYPE)*LOCATION_ELEMENT_SIZE)) ? false:true;
    }
}LOCATION_TYPE;

typedef union tagSpaceLocation_ref_ex
{
    LOCATION_TYPE location;
    LOCATION_TYPE_REF location_ref;
}LOCATION_TYPE_REF_EX;

/////////////////////////////////////////////////////////////////////
#define WAYPOINT_ELEMENT_SIZE (11)
typedef struct tagSpaceWaypoint_ref
{
    NUMERICAL_TYPE lon;
    NUMERICAL_TYPE lat;
    NUMERICAL_TYPE hgt;
    NUMERICAL_TYPE ref;
    NUMERICAL_TYPE t;
    NUMERICAL_TYPE useExt;
    NUMERICAL_TYPE speed;
    NUMERICAL_TYPE roll;
    NUMERICAL_TYPE pitch;
    NUMERICAL_TYPE yaw;
    NUMERICAL_TYPE yawEx;
}WAYPOINT_TYPE_REF;

typedef struct tagSpaceWaypoint
{
    NUMERICAL_TYPE data[WAYPOINT_ELEMENT_SIZE];
    bool operator==(const tagSpaceWaypoint& other)
    {
        if(this == &other)
        {
            return true;
        }
        return (0 == memcmp(data, other.data, sizeof(NUMERICAL_TYPE)*WAYPOINT_ELEMENT_SIZE)) ? true : false;
    }
    bool operator != (const tagSpaceWaypoint &other)
    {
        if(this == &other)
        {
            return false;
        }
        return (0 == memcmp(data, other.data, sizeof(NUMERICAL_TYPE)*WAYPOINT_ELEMENT_SIZE)) ? false:true;
    }
}WAYPOINT_TYPE;

typedef union tagSpaceWaypoint_ref_ex
{
    WAYPOINT_TYPE waypoint;
    WAYPOINT_TYPE_REF waypoint_ref;
}WAYPOINT_TYPE_REF_EX;

#pragma pack()

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
enum E_SPACE_DATATYPE
{
    E_SPACE_DATATYPE_BOOL,
    E_SPACE_DATATYPE_INTEGER8,
    E_SPACE_DATATYPE_INTEGER16,
    E_SPACE_DATATYPE_INTEGER32,
    E_SPACE_DATATYPE_INTEGER64,
    E_SPACE_DATATYPE_NUMBER,
    E_SPACE_DATATYPE_STRING,
    E_SPACE_DATATYPE_BYTES,
    E_SPACE_DATATYPE_POSITION,
    E_SPACE_DATATYPE_LOCATION,
    E_SPACE_DATATYPE_WAYPOINT
};



class ElementBase
{
public:
    ElementBase(void)
    {
        m_dataName = "";
        m_pData = nullptr;
    }
    virtual ~ElementBase()
    {

    }

    ElementBase& operator=(const ElementBase& other)
    {
        if(this == &other)
        {
            return *this;
        }
        m_kernelStateDataType = other.m_kernelStateDataType;
        m_dataName = other.m_dataName;
        m_pData = other.m_pData;
        return *this;
    }

    iagnt::E_SPACE_DATATYPE getKernelStateDataType() const
    {
        return m_kernelStateDataType;
    }

    std::string getDataName() const
    {
        return m_dataName;
    }
    virtual void printf() {}

public:
    std::string m_dataName;
    iagnt::E_SPACE_DATATYPE m_kernelStateDataType;
    EVALUATOR_SPACE_PTR m_pData;
};



template<class T>
class ShareCommonType
{
public:
    ShareCommonType() {}
    ShareCommonType(T &val) :m_val(std::move(val)) {}
    ~ShareCommonType() {}
    void resize(int isize) { set_size(m_val, isize); }
    size_t size(){return get_size<T>(m_val);}

//    char *data() { return get_data(m_val); }
//    const char *cstchar() { return get_const_data(m_val); }
    T get() { return get_const_val(m_val); }
    T &getValue() { return get_value(m_val); }
    T *getValuePtr() { return get_value_ptr(m_val); }

    void setval(const T & val) { m_val = val; }

private:
    template<class U>
    size_t get_size(const U &ele)
    {
        return sizeof(U);
    }

#ifdef WIN32
    template<>
    size_t get_size<STRING_TYPE>(const STRING_TYPE &ele)
#else
    size_t get_size(const STRING_TYPE &ele)
#endif
    {
        return ele.size();
    }


    template<class U>
    void set_size(U &ele,int isize)
    {
    }

#ifdef WIN32
    template<>
    void set_size<STRING_TYPE>(STRING_TYPE &ele, int isize)
#else
    void set_size(STRING_TYPE &ele, int isize)
#endif
    {
        ele.resize(isize);
    }

//    template<class U>
//    char* get_data(U &ele)
//    {
//        return (char*)&ele;
//    }

//#ifdef WIN32
//    template<>
//    char* get_data<STRING_TYPE>(STRING_TYPE &ele)
//#else
//    char* get_data(STRING_TYPE &ele)
//#endif
//    {
//        return (char*)ele.data();
//    }

//    template<class U>
//    const char * get_const_data(const U &ele)
//    {
//        return (const char*)&ele;
//    }
//#ifdef WIN32
//    template<>
//    const char * get_const_data<STRING_TYPE>(const STRING_TYPE &ele)
//#else
//    const char * get_const_data(const STRING_TYPE &ele)
//#endif
//    {
//        return (const char*)ele.data();
//    }

    template<class U>
    U get_const_val(U &ele)
    {
        return ele;
    }

#ifdef WIN32
    template<>
    STRING_TYPE get_const_val<STRING_TYPE>(STRING_TYPE &ele)
#else
    STRING_TYPE get_const_val(STRING_TYPE &ele)
#endif
    {
        return ele;
    }

    template<class U>
    U& get_value(U &ele)
    {
        return ele;
    }

#ifdef WIN32
    template<>
    STRING_TYPE& get_value<STRING_TYPE>(STRING_TYPE &ele)
#else
    STRING_TYPE& get_value(STRING_TYPE &ele)
#endif
    {
        return ele;
    }

    template<class U>
    U* get_value_ptr(U &ele)
    {
        return &ele;
    }

#ifdef WIN32
    template<>
    STRING_TYPE* get_value_ptr<STRING_TYPE>(STRING_TYPE &ele)
#else
    STRING_TYPE* get_value_ptr(STRING_TYPE &ele)
#endif
    {
        return &ele;
    }
private:
    T m_val;
};

template <class T>
class ElementImplement :public ElementBase
{
public:
    ElementImplement(const QString &statename)
    {
        m_pData = new ShareCommonType<T>();
        m_dataName = statename.toStdString();
    }

    ~ElementImplement()
    {
        if (m_pData)
        {
            delete m_pData;
            m_pData = nullptr;
        }
    }

    T & getValue()
    {
        ShareCommonType<T> * pDst = reinterpret_cast<ShareCommonType<T> *>(m_pData);
        return pDst->getValue();
    }

    T * getValuePtr()
    {
        ShareCommonType<T> * pDst = reinterpret_cast<ShareCommonType<T> *>(m_pData);
        return pDst->getValuePtr();
    }

    void setValue(const T& val)
    {
        ShareCommonType<T> * pDst = reinterpret_cast<ShareCommonType<T> *>(m_pData);
        pDst->setval(val);
    }

    size_t size()
    {
        ShareCommonType<T> * pDst = reinterpret_cast<ShareCommonType<T> *>(m_pData);
        return pDst->size();
    }

    virtual void printf()
    {
    }
};

class INSTAGENT_EXPORT StateEvaluatorSpace
{
public:
    enum E_KERNEL_STATE_EVALUATOR_SPACE_TYPE
    {
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_NULL,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_BOOL,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER8,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER16,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER32,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER64,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER8,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER16,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER32,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER64,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION,
        E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT,
    };
    StateEvaluatorSpace();
    ~StateEvaluatorSpace();
    E_SPACE_DATATYPE kernelStateDataType() const;
    void setKernelStateDataType(const QString & statename, const E_SPACE_DATATYPE &kernelStateDataType, bool force_unsigned);
    //将数据从QByteArray 转换到 空间中
    template<class T>
    bool update_variable(const T& val)
    {
        bool bUpdateNewValue = false;
        EVALUATOR_SPACE_PTR ptr = getSpacePtr();
        if(nullptr != ptr)
        {
            T * pdst = reinterpret_cast<T*>(ptr);
            if(pdst)
            {
                if(0 != memcmp(pdst, &val, sizeof (T)))
                {
                    setUpdateStatus(true);
                    memcpy(pdst,&val,sizeof (T));
                    bUpdateNewValue = true;
                }
                else
                {
                    if(!m_bInit)
                    {
                        m_bInit = true;
                        setUpdateStatus(true);
                        bUpdateNewValue = true;
                    }
                }
                setValid(true);
            }
        }
        return bUpdateNewValue;
    }
#ifdef WIN32
    template<>
    bool  update_variable<STRING_TYPE>(const STRING_TYPE& val)
#else
    bool  update_variable(const STRING_TYPE& val)
#endif
    {
        bool bUpdateNewValue = false;
        EVALUATOR_SPACE_PTR ptr = getSpacePtr();
        if(nullptr != ptr)
        {
            STRING_TYPE * pdst = reinterpret_cast<STRING_TYPE*>(ptr);
            if(pdst)
            {
                if(*pdst != val)
                {
                    setUpdateStatus(true);
                    *pdst = val;
                    bUpdateNewValue = true;
                }
                else
                {
                    if(!m_bInit)
                    {
                        m_bInit = true;
                        setUpdateStatus(true);
                        bUpdateNewValue = true;
                    }
                }
                setValid(true);
            }
        }
        return bUpdateNewValue;
    }


    template<class T>
    bool get_variable(T& val)
    {
        EVALUATOR_SPACE_PTR ptr = getSpacePtr();
        if(nullptr != ptr)
        {
            T * pdst = reinterpret_cast<T*>(ptr);
            if(pdst)
            {
                memcpy(&val, pdst,sizeof (T));
                return true;
            }
        }
        return false;
    }
#ifdef WIN32
    template<>
    bool  get_variable<STRING_TYPE>(STRING_TYPE& val)
#else
    bool  get_variable(STRING_TYPE& val)
#endif
    {
        EVALUATOR_SPACE_PTR ptr = getSpacePtr();
        if(nullptr != ptr)
        {
            STRING_TYPE * pdst = reinterpret_cast<STRING_TYPE*>(ptr);
            if(pdst)
            {
                val = *pdst;
                return true;
            }
        }
        return false;
    }


#ifdef WIN32
    template<>
    bool update_variable<QByteArray>(const QByteArray & data)
#else
    bool update_variable(const QByteArray & data)
#endif
    {
        EVALUATOR_SPACE_PTR ptr = getSpacePtr();
        if(nullptr != ptr)
        {
            switch (m_kernelStateDataType)
            {
            case iagnt::E_SPACE_DATATYPE_BOOL:
            {
                UINTEGER_8_TYPE ivalue = 0;
                memcpy(&ivalue, data.data(), data.size());
                return update_variable<UINTEGER_8_TYPE>(ivalue);
            }
            break;
            case iagnt::E_SPACE_DATATYPE_INTEGER8:
            {
                auto width = data.size();
                if (m_force_unsigned)
                {
                    UINTEGER_8_TYPE ivalue = 0;
                    if (width > 0 && width == 1)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<UINTEGER_8_TYPE>(ivalue);
                }
                else
                {
                    INTEGER_8_TYPE ivalue = 0;
                    if (width > 0 && width == 1)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<INTEGER_8_TYPE>(ivalue);
                }
            }
            break;
            case iagnt::E_SPACE_DATATYPE_INTEGER16:
            {
                auto width = data.size();
                if (m_force_unsigned)
                {
                    UINTEGER_16_TYPE ivalue = 0;
                    if (width > 0 && width == 2)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<UINTEGER_16_TYPE>(ivalue);
                }
                else
                {
                    INTEGER_16_TYPE ivalue = 0;
                    if (width > 0 && width == 2)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<INTEGER_16_TYPE>(ivalue);
                }
            }
            break;
            case iagnt::E_SPACE_DATATYPE_INTEGER32:
            {
                auto width = data.size();
                if (m_force_unsigned)
                {
                    UINTEGER_32_TYPE ivalue = 0;
                    if (width > 0 && width == 4)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<UINTEGER_32_TYPE>(ivalue);
                }
                else
                {
                    INTEGER_32_TYPE ivalue = 0;
                    if (width > 0 && width == 4)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<INTEGER_32_TYPE>(ivalue);
                }
            }
            break;
            case iagnt::E_SPACE_DATATYPE_INTEGER64:
            {
                auto width = data.size();
                if (m_force_unsigned)
                {
                    UINTEGER_64_TYPE ivalue = 0;
                    if (width > 0 && width == 8)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<UINTEGER_64_TYPE>(ivalue);
                }
                else
                {
                    INTEGER_64_TYPE ivalue = 0;
                    if (width > 0 && width == 8)
                    {
                        memcpy(&ivalue, data.data(), data.size());
                    }
                    return update_variable<INTEGER_64_TYPE>(ivalue);
                }
            }
            break;
            case iagnt::E_SPACE_DATATYPE_NUMBER:
            {
                auto width = data.size();
                switch (width)
                {
                case 4:
                {
                    float f = 0.0;
                    memcpy(&f, data.data(), 4);
                    return update_variable<NUMERICAL_TYPE>(static_cast<NUMERICAL_TYPE>(f));
                }
                break;
                case 8:
                {
                    auto d = 0.0;
                    memcpy(&d, data.data(), 8);
                    return update_variable<NUMERICAL_TYPE>(d);
                }
                break;
                default:
                {
                    return update_variable<NUMERICAL_TYPE>(0.0);
                }
                break;
                }
            }
            break;
            case iagnt::E_SPACE_DATATYPE_BYTES:
            {
                std::string tmp;
                tmp.resize((int)data.size());
                memcpy(tmp.data(), data.data(), data.size());
                return update_variable<STRING_TYPE>(tmp);
            }
            break;
            case iagnt::E_SPACE_DATATYPE_STRING:
            {
                return update_variable<STRING_TYPE>(QString(data).toStdString());
            }
            break;
            case iagnt::E_SPACE_DATATYPE_POSITION:
            {
                POSITION_TYPE *pPosition = reinterpret_cast<POSITION_TYPE *>(const_cast<char*>(data.data()));
                return update_variable<POSITION_TYPE>(*pPosition);
            }
            break;
            case iagnt::E_SPACE_DATATYPE_LOCATION:
            {
                LOCATION_TYPE *pLocation = reinterpret_cast<LOCATION_TYPE *>(const_cast<char*>(data.data()));
                return update_variable<LOCATION_TYPE>(*pLocation);
            }
            break;
            case iagnt::E_SPACE_DATATYPE_WAYPOINT:
            {
                WAYPOINT_TYPE *pWaypoint = reinterpret_cast<WAYPOINT_TYPE *>(const_cast<char*>(data.data()));
                return update_variable<WAYPOINT_TYPE>(*pWaypoint);
            }
            break;
            default:
                break;
            }
        }
        return false;
    }


    EVALUATOR_SPACE_PTR getSpacePtr();

#if 0
    template<class T>
    T& get_value_ref()
    {
        return *(reinterpret_cast<T*>(m_ptr));
    }

    template<class T>
    T* get_value_ptr()
    {
        T* ptr = nullptr;
        if (m_EvaluatorType == E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE)
        {
            ElementImplement<NUMERICAL_TYPE> * pdstptr = dynamic_cast<ElementImplement<NUMERICAL_TYPE> *>(m_pEvaluatorSpacePtr);
            if (pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
        return ptr;
    }
#ifdef WIN32
    template<>
    STRING_TYPE* get_value_ptr<STRING_TYPE>()
#else
    STRING_TYPE* get_value_ptr()
#endif
    {
        STRING_TYPE* ptr = nullptr;
        if (m_EvaluatorType == E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING)
        {
            ElementImplement<STRING_TYPE> * pdstptr = dynamic_cast<ElementImplement<STRING_TYPE> *>(m_pEvaluatorSpacePtr);
            if (pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
        return ptr;
    }
#endif
    E_KERNEL_STATE_EVALUATOR_SPACE_TYPE getEvaluatorType() const;

    QString getStatename() const;

    bool getValid() const;
    void setValid(bool bValid);

    bool getUpdateStatus() const;
    void setUpdateStatus(bool bUpdate);

    void set_data_updatestatus_new();
    void set_data_updatestatus_old();


private:
    bool malloc(bool reCreate = false);
    void release();
private:
    bool m_force_unsigned;
    iagnt::E_SPACE_DATATYPE m_kernelStateDataType;
    QString m_statename;
    E_KERNEL_STATE_EVALUATOR_SPACE_TYPE m_EvaluatorType;
    ElementBase* m_pEvaluatorSpacePtr;
    EVALUATOR_SPACE_PTR m_ptr;
    bool m_bValid;

    std::atomic_bool m_bUpdateStatus;
    std::atomic_bool m_bInit;
};
#endif
}
#endif // STATEEVALUATORSPACE_H
