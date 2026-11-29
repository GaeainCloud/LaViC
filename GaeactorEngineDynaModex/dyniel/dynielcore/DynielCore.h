#ifndef DYNIELCORE_H
#define DYNIELCORE_H

#include "dynielcore_global.h"
#include <string>
#include <vector>
#include "matlabModelInterface.h"

namespace dync {

enum INIT_TYPE {
    INIT_BY_MODEL_NAME = 0,
    INIT_BY_MODEL_PATH = 1
};

class DYNIELCORE_EXPORT DynielCore
{
public:

//    /**
//     * @brief DynielCore
//     * @param modelName, e.g.  SimpleDynamics
//     */
//    explicit DynielCore(const std::string& modelName);

    /**
     * @brief DynielCore
     * @param modelPath, give a full path with extension
     * @param dummy
     */
    explicit DynielCore(const std::string& model_init_option, INIT_TYPE type_option);

    bool isModelLoaded();
    std::string modelName() const;
    void setModelName(const std::string &newModelName);

public:

    bool initialize();
    bool step();
    bool terminate();




public:

    uint_T          getBlockParametersNum() const;
    std::string     getBlockParameterName(int index) const;
    void*           getBlockParameterPointer(int index) const;
    uint_T          getBlockParameterDimension(int index) const;
    uint_T          getBlockParameterDimensionSize(int index) const;
    void            getBlockParameterDimensions(int index, std::vector<int>& rdims) const;
    uint8_T         getBlockParameterDataType(int index) const;
    uint16_T        getBlockParameterDataTypeSize(int index) const;

public:

    uint_T          getModelParametersNum() const;
    std::string     getModelParameterName(int index) const;
    void*           getModelParameterPointer(int index) const;
    uint_T          getModelParameterDimension(int index) const;
    uint_T          getModelParameterDimensionSize(int index) const;
    void            getModelParameterDimensions(int index, std::vector<int>& rdims) const;
    uint8_T         getModelParameterDataType(int index) const;
    uint16_T        getModelParameterDataTypeSize(int index) const;

public:

    uint_T          getSignalsNum() const;
    std::string     getSignalName(int index) const;
    std::string     getSignalBlockPath(int index) const;
    void*           getSignalPointer(int index) const;
    uint_T          getSignalDimension(int index) const;
    uint_T          getSignalDimensionSize(int index) const;
    void            getSignalDimensions(int index, std::vector<int>& rdims) const;
    uint8_T         getSignalDataType(int index) const;
    uint16_T        getSignalDataTypeSize(int index) const;

public:

    uint_T          getStatesNum() const;
    std::string     getStateName(int index) const;
    void*           getStatePointer(int index) const;
    uint_T          getStateDimension(int index) const;
    uint_T          getStateDimensionSize(int index) const;
    void            getStateDimensions(int index, std::vector<int>& rdims) const;
    uint8_T         getStateDataType(int index) const;
    uint16_T        getStateDataTypeSize(int index) const;

public:

    uint_T          getRootInputSignalsNum() const;
    std::string     getRootInputSignalName(int index) const;
    std::string     getRootInputSignalBlockPath(int index) const;
    void*           getRootInputSignalPointer(int index) const;
    uint_T          getRootInputSignalDimension(int index) const;
    uint_T          getRootInputSignalDimensionSize(int index) const;
    void            getRootInputSignalDimensions(int index, std::vector<int>& rdims) const;
    uint8_T         getRootInputSignalDataType(int index) const;
    uint16_T        getRootInputSignalDataTypeSize(int index) const;
    void            printRootInputInfo(int index);
    double*         getRootInputSignalAsDoubleIfOk(int index, bool& ok);

public:

    uint_T          getRootOutputSignalsNum() const;
    std::string     getRootOutputSignalName(int index) const;
    std::string     getRootOutputSignalBlockPath(int index) const;
    void*           getRootOutputSignalPointer(int index) const;
    uint_T          getRootOutputSignalDimension(int index) const;
    uint_T          getRootOutputSignalDimensionSize(int index) const;
    void            getRootOutputSignalDimensions(int index, std::vector<int>& rdims) const;
    uint8_T         getRootOutputSignalDataType(int index) const;
    uint16_T        getRootOutputSignalDataTypeSize(int index) const;
    void            printRootOutputInfo(int index);
    // not necessary to add an root output signal reference API
//    double*         getRootOutputSignalAsDoubleIfOk(int index, bool& ok);


private:

    ModelInterface_t *modelInterface() const;
    void setModelInterface(ModelInterface_t *newModelInterface);

    rtwCAPI_ModelMappingStaticInfo* getStaticMap() const;
    rtwCAPI_ModelMappingInfo* getInfo() const;

private:

    std::string modelName_;
    std::string modelInterfaceNameGetInterfaceVersion_;
    std::string modelInterfaceNameGetModelInterface_;

    ModelInterface_t* modelInterface_ = nullptr;

};

}



#endif // DYNIELCORE_H
