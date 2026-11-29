#include "StateEvaluatorSpace.h"
#include "head_define.h"
namespace iagnt {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
StateEvaluatorSpace::StateEvaluatorSpace()
    : m_force_unsigned(false)
    , m_EvaluatorType(E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_NULL)
    , m_pEvaluatorSpacePtr(nullptr)
    , m_ptr(nullptr)
    , m_bValid(false)
    , m_bUpdateStatus(true)
    , m_bInit(false)
{
}

StateEvaluatorSpace::~StateEvaluatorSpace()
{
    release();
}

iagnt::E_SPACE_DATATYPE StateEvaluatorSpace::kernelStateDataType() const
{
    return m_kernelStateDataType;
}

void StateEvaluatorSpace::setKernelStateDataType(const QString &statename, const iagnt::E_SPACE_DATATYPE &kernelStateDataType, bool force_unsigned)
{
    m_statename = statename;
    m_kernelStateDataType = kernelStateDataType;
    m_force_unsigned = force_unsigned;
    E_KERNEL_STATE_EVALUATOR_SPACE_TYPE old_EvaluatorType = m_EvaluatorType;
    switch (m_kernelStateDataType)
    {
    case iagnt::E_SPACE_DATATYPE_BOOL:
    {
        m_EvaluatorType = E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_BOOL;
    }break;
    case iagnt::E_SPACE_DATATYPE_INTEGER8:
    {
        m_EvaluatorType = force_unsigned ? E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER8 : E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER8;
    }break;
    case iagnt::E_SPACE_DATATYPE_INTEGER16:
    {
        m_EvaluatorType = force_unsigned ? E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER16 : E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER16;
    }break;
    case iagnt::E_SPACE_DATATYPE_INTEGER32:
    {
        m_EvaluatorType = force_unsigned ? E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER32 : E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER32;
    }break;
    case iagnt::E_SPACE_DATATYPE_INTEGER64:
    {
        m_EvaluatorType = force_unsigned ? E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_UINTEGER64 : E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER64;
    }break;
    case iagnt::E_SPACE_DATATYPE_NUMBER:
    {
        m_EvaluatorType = E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE;
    }break;
    case iagnt::E_SPACE_DATATYPE_BYTES:
    case iagnt::E_SPACE_DATATYPE_STRING:
    {
        m_EvaluatorType = E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING;
    }break;
    case iagnt::E_SPACE_DATATYPE_POSITION:
    {
        m_EvaluatorType = E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION;
    }
    break;
    case iagnt::E_SPACE_DATATYPE_LOCATION:
    {
        m_EvaluatorType = E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION;
    }break;
    case iagnt::E_SPACE_DATATYPE_WAYPOINT:
    {
        m_EvaluatorType = E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT;
    }break;
    }
    malloc((old_EvaluatorType == m_EvaluatorType) ? false : true);
}



//将数据从QByteArray 转换到 空间中

bool StateEvaluatorSpace::malloc(bool reCreate /*= false*/)
{
    if(reCreate)
    {
        release();
    }
    if(nullptr != m_pEvaluatorSpacePtr)
    {
        return false;
    }
    try {
        switch (m_EvaluatorType)
        {            
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_BOOL:
        {
            m_pEvaluatorSpacePtr = new ElementImplement<UINTEGER_8_TYPE>(m_statename);
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER8:
        {
            if(m_force_unsigned)
            {
                m_pEvaluatorSpacePtr = new ElementImplement<UINTEGER_8_TYPE>(m_statename);
            }
            else
            {
                m_pEvaluatorSpacePtr = new ElementImplement<INTEGER_8_TYPE>(m_statename);
            }
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER16:
        {
            if(m_force_unsigned)
            {
                m_pEvaluatorSpacePtr = new ElementImplement<UINTEGER_16_TYPE>(m_statename);
            }
            else
            {
                m_pEvaluatorSpacePtr = new ElementImplement<INTEGER_16_TYPE>(m_statename);
            }
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER32:
        {
            if(m_force_unsigned)
            {
                m_pEvaluatorSpacePtr = new ElementImplement<UINTEGER_32_TYPE>(m_statename);
            }
            else
            {
                m_pEvaluatorSpacePtr = new ElementImplement<INTEGER_32_TYPE>(m_statename);
            }
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER64:
        {
            if(m_force_unsigned)
            {
                m_pEvaluatorSpacePtr = new ElementImplement<UINTEGER_64_TYPE>(m_statename);
            }
            else
            {
                m_pEvaluatorSpacePtr = new ElementImplement<INTEGER_64_TYPE>(m_statename);
            }
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE:
        {
            m_pEvaluatorSpacePtr = new ElementImplement<NUMERICAL_TYPE>(m_statename);
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING:
        {
            m_pEvaluatorSpacePtr = new ElementImplement<STRING_TYPE>(m_statename);
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION:
        {
            m_pEvaluatorSpacePtr = new ElementImplement<POSITION_TYPE>(m_statename);
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION:
        {
            m_pEvaluatorSpacePtr = new ElementImplement<LOCATION_TYPE>(m_statename);
        }break;
        case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT:
        {
            m_pEvaluatorSpacePtr = new ElementImplement<WAYPOINT_TYPE>(m_statename);
        }break;
        default:return false;
            break;
        }
    } catch (...)
    {
        return false;
    }
    m_ptr = getSpacePtr();
    return (m_ptr == nullptr) ? false : true;
}

void StateEvaluatorSpace::release()
{
    if(nullptr == m_pEvaluatorSpacePtr)
    {
        return;
    }
    switch (m_EvaluatorType)
    {
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_BOOL:
    {
        ElementImplement<UINTEGER_8_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_8_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            delete pdstptr;
        }

    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER8:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_8_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_8_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
        else
        {
            ElementImplement<INTEGER_8_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_8_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER16:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_16_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_16_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
        else
        {
            ElementImplement<INTEGER_16_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_16_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER32:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_32_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_32_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
        else
        {
            ElementImplement<INTEGER_32_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_32_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER64:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_64_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_64_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
        else
        {
            ElementImplement<INTEGER_64_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_64_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                delete pdstptr;
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE:
    {
        ElementImplement<NUMERICAL_TYPE> * pdstptr = dynamic_cast<ElementImplement<NUMERICAL_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            delete pdstptr;
        }

    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING:
    {
        ElementImplement<STRING_TYPE> * pdstptr = dynamic_cast<ElementImplement<STRING_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            delete pdstptr;
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION:
    {
        ElementImplement<POSITION_TYPE> * pdstptr = dynamic_cast<ElementImplement<POSITION_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            delete pdstptr;
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION:
    {
        ElementImplement<LOCATION_TYPE> * pdstptr = dynamic_cast<ElementImplement<LOCATION_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            delete pdstptr;
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT:
    {
        ElementImplement<WAYPOINT_TYPE> * pdstptr = dynamic_cast<ElementImplement<WAYPOINT_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            delete pdstptr;
        }
    }break;
    default:
        break;
    }
    m_pEvaluatorSpacePtr = nullptr;
}

bool StateEvaluatorSpace::getValid() const
{
    return m_bValid;
}

void StateEvaluatorSpace::setValid(bool bValid)
{
    m_bValid = bValid;
}

bool StateEvaluatorSpace::getUpdateStatus() const
{
    return m_bUpdateStatus;
}

void StateEvaluatorSpace::setUpdateStatus(bool bUpdate)
{
    m_bUpdateStatus = bUpdate;
}

void StateEvaluatorSpace::set_data_updatestatus_new()
{
    setUpdateStatus(true);
}

void StateEvaluatorSpace::set_data_updatestatus_old()
{
    setUpdateStatus(false);
}

QString StateEvaluatorSpace::getStatename() const
{
    return m_statename;
}

StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE StateEvaluatorSpace::getEvaluatorType() const
{
    return m_EvaluatorType;
}

EVALUATOR_SPACE_PTR StateEvaluatorSpace::getSpacePtr()
{
    EVALUATOR_SPACE_PTR ptr = nullptr;
    switch (m_EvaluatorType)
    {        
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_BOOL:
    {
        ElementImplement<UINTEGER_8_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_8_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            ptr = pdstptr->getValuePtr();
        }
    }break;

    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER8:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_8_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_8_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
        else
        {
            ElementImplement<INTEGER_8_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_8_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER16:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_16_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_16_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
        else
        {
            ElementImplement<INTEGER_16_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_16_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER32:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_32_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_32_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
        else
        {
            ElementImplement<INTEGER_32_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_32_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_INTEGER64:
    {
        if(m_force_unsigned)
        {
            ElementImplement<UINTEGER_64_TYPE> * pdstptr = dynamic_cast<ElementImplement<UINTEGER_64_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
        else
        {
            ElementImplement<INTEGER_64_TYPE> * pdstptr = dynamic_cast<ElementImplement<INTEGER_64_TYPE> *>(m_pEvaluatorSpacePtr);
            if(pdstptr)
            {
                ptr = pdstptr->getValuePtr();
            }
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE:
    {
        ElementImplement<NUMERICAL_TYPE> * pdstptr = dynamic_cast<ElementImplement<NUMERICAL_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            ptr = pdstptr->getValuePtr();
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING:
    {
        ElementImplement<STRING_TYPE> * pdstptr = dynamic_cast<ElementImplement<STRING_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            ptr = pdstptr->getValuePtr();
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION:
    {
        ElementImplement<POSITION_TYPE> * pdstptr = dynamic_cast<ElementImplement<POSITION_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            ptr = pdstptr->getValuePtr();
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION:
    {
        ElementImplement<LOCATION_TYPE> * pdstptr = dynamic_cast<ElementImplement<LOCATION_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            ptr = pdstptr->getValuePtr();
        }
    }break;
    case E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT:
    {
        ElementImplement<WAYPOINT_TYPE> * pdstptr = dynamic_cast<ElementImplement<WAYPOINT_TYPE> *>(m_pEvaluatorSpacePtr);
        if(pdstptr)
        {
            ptr = pdstptr->getValuePtr();
        }
    }break;
    default:
        break;
    }
    return ptr;
}
#endif
}
