#include "DynielCore.h"
#include "builtin_typeid_types.h"

#include <iostream>
#include <sstream>
#include <iomanip>

#include <stdio.h>
#include <stddef.h>
#include <filesystem>

#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
#include <windows.h>
#define GETSYMBOLADDR GetProcAddress
#define LOADLIB LoadLibrary
#define CLOSELIB FreeLibrary

#else /* UNIX */
#include <dlfcn.h>
#define GETSYMBOLADDR dlsym
#define LOADLIB dlopen
#define CLOSELIB dlclose

#endif

#include "matlabModelInterface.h"

dync::DynielCore::DynielCore(const std::string &model_init_option, INIT_TYPE type_option)
{
    switch (type_option) {
    case dync::INIT_BY_MODEL_NAME: {
        auto modelName = model_init_option;
#if defined(_WIN64)
        std::string fileName = "./" + modelName + ".dll";
        auto handleLib = LOADLIB(fileName.c_str());
#else
#if defined(_WIN32)
        std::string fileName = "./" + modelName + ".dll";
        auto handleLib = LOADLIB(fileName.c_str());
#else
#if defined(__APPLE__)
        std::string fileName = "./" + modelName + ".dylib";
        auto handleLib = LOADLIB(fileName.c_str(), RTLD_LAZY);
#else
        std::string fileName = "./" + modelName + ".so";
        auto handleLib = LOADLIB(fileName.c_str(), RTLD_LAZY);
#endif
#endif
#endif

        if (!handleLib) {
            printf("Cannot open the specified shared library.\n");
            return;
        }

        modelName_ = modelName;
        modelInterfaceNameGetInterfaceVersion_ = modelName + "_GetInterfaceVersion";
        modelInterfaceNameGetModelInterface_ = modelName + "_GetModelInterface";
        modelInterface_ = nullptr;

        // auto verinterf = (void(*)(unsigned int*))GETSYMBOLADDR(handleLib, modelInterfaceNameGetInterfaceVersion_.c_str());
        auto mdlinterf = (ModelInterface_t * (*)(void))GETSYMBOLADDR(handleLib, modelInterfaceNameGetModelInterface_.c_str());

        this->modelInterface_ = mdlinterf();
        break;
    }
    case dync::INIT_BY_MODEL_PATH: {
        auto modelPath = model_init_option;
#if defined(_WIN64)
        std::string fileName = modelPath;
        auto handleLib = LOADLIB(fileName.c_str());
#else
#if defined(_WIN32)
        std::string fileName = modelPath;
        auto handleLib = LOADLIB(fileName.c_str());
#else
#if defined(__APPLE__)
        std::string fileName = modelPath;
        auto handleLib = LOADLIB(fileName.c_str(), RTLD_LAZY);
#else
        std::string fileName = modelPath;
        auto handleLib = LOADLIB(fileName.c_str(), RTLD_LAZY);
#endif
#endif
#endif

        if (!handleLib) {
            printf("Cannot open the specified shared library.\n");
            return;
        }

        std::filesystem::path p(modelPath);
#ifdef Q_OS_WINDOWS
        modelName_ = p.stem().u8string();
#else
        modelName_ = p.stem();
#endif
        modelInterfaceNameGetInterfaceVersion_ = (modelName_ + "_GetInterfaceVersion");
        modelInterfaceNameGetModelInterface_   = (modelName_ + "_GetModelInterface");
        modelInterface_                        = (nullptr);

        // auto verinterf = (void(*)(unsigned int*))GETSYMBOLADDR(handleLib, modelInterfaceNameGetInterfaceVersion_.c_str());
        auto mdlinterf = (ModelInterface_t * (*)(void))GETSYMBOLADDR(handleLib, modelInterfaceNameGetModelInterface_.c_str());

        this->modelInterface_ = mdlinterf();
        break;
    }
    }
}

bool dync::DynielCore::isModelLoaded()
{
    return this->modelInterface() != nullptr;
}

std::string dync::DynielCore::modelName() const
{
    return modelName_;
}

void dync::DynielCore::setModelName(const std::string &newModelName)
{
    modelName_ = newModelName;
}

bool dync::DynielCore::initialize()
{
    if (!this->modelInterface_) {
        return false;
    }
    this->modelInterface()->pModelInitFunc();
    return true;
}

bool dync::DynielCore::step()
{
    if (!this->modelInterface_) {
        return false;
    }
    this->modelInterface()->pModelStepFunc();
    return true;
}

bool dync::DynielCore::terminate()
{
    if (!this->modelInterface_) {
        return false;
    }
    this->modelInterface()->pModelTerminalFunc();
    return true;
}

void dync::DynielCore::printRootInputInfo(int index)
{
    auto rin = getRootInputSignalBlockPath(index);
    auto rip = getRootInputSignalPointer(index);
    auto rit = getRootInputSignalDataType(index);
    auto rid = getRootInputSignalDimension(index);
    switch (rit) {
    case SS_DOUBLE: {
        auto data = static_cast<real_T*>(rip);
        if (rid == 1) {
            std::cout << "rooti: " << rin << "[" << rid << "]" << (*data) << std::endl;
        } else {
            std::cout << "rooti: " << rin << "[" << rid << "]" << std::endl;
            for (auto j = 0; j < rid; ++j) {
                std::cout << std::setprecision(15) << *(data + j) << std::endl;
            }
        }
        break;
    }
    }
}

double *dync::DynielCore::getRootInputSignalAsDoubleIfOk(int index, bool &ok)
{
    auto rip = getRootInputSignalPointer(index);
    auto rit = getRootInputSignalDataType(index);
    auto rid = getRootInputSignalDimension(index);
    switch (rit) {
    case SS_DOUBLE: {
        auto data = static_cast<real_T*>(rip);
        if (rid == 1) {
            ok = true;
            return data;
        } else {
            ok = false;
            return nullptr;
        }
        break;
    }
    }
    ok = false;
    return nullptr;
}

void dync::DynielCore::printRootOutputInfo(int index)
{
    auto ron = getRootOutputSignalBlockPath(index);
    auto rop = getRootOutputSignalPointer(index);
    auto rot = getRootOutputSignalDataType(index);
    auto rod = getRootOutputSignalDimension(index);
    switch (rot) {
    case SS_DOUBLE: {
        auto data = static_cast<real_T*>(rop);
        if (rod == 1) {
            std::cout << "rooto: " << ron << "[" << rod << "]" << (*data) << std::endl;
        } else {
            std::cout << "rooto: " << ron << "[" << rod << "]" << std::endl;
            for (auto j = 0; j < rod; ++j) {
                std::cout << std::setprecision(15) << *(data + j) << std::endl;
            }
        }
        break;
    }
    }
}

//double *dync::DynielCore::getRootOutputSignalAsDoubleIfOk(int index, bool &ok)
//{
//    auto ron = getRootOutputSignalName(index);
//    auto rop = getRootOutputSignalPointer(index);
//    auto rot = getRootOutputSignalDataType(index);
//    auto rod = getRootOutputSignalDimension(index);
//    switch (rot) {
//    case SS_DOUBLE: {
//        auto data = static_cast<real_T*>(rop);
//        if (rod == 1) {
//            ok = true;
//            return data;
//        } else {
//            ok = false;
//            return nullptr;
//        }
//        break;
//    }
//    }
//    ok = false;
//    return nullptr;
//}

uint_T dync::DynielCore::getBlockParametersNum() const
{
    return getStaticMap()->Params.numBlockParameters;
}

std::string dync::DynielCore::getBlockParameterName(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetBlockParameters(mmi);
    auto name = rtwCAPI_GetBlockParameterName(params, index);
    return std::string(std::move(name));
}

void *dync::DynielCore::getBlockParameterPointer(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetBlockParameters(mmi);
    auto addrIdx = rtwCAPI_GetBlockParameterAddrIdx(params, index);
    auto dataAddrMap = rtwCAPI_GetDataAddressMap(mmi);
    return dataAddrMap[addrIdx];
}

uint_T dync::DynielCore::getBlockParameterDimension(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetBlockParameters(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetBlockParameterDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    auto dimAllSize = 1;
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        auto d = dimArray[dIndex + dimIdx];
        //ss << dims[dimIdx] << ",";
        dimAllSize *= d;
    }
    return dimAllSize;
}

uint_T dync::DynielCore::getBlockParameterDimensionSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetBlockParameters(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);

    auto dimIdx = rtwCAPI_GetBlockParameterDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    return nDims;
}

void dync::DynielCore::getBlockParameterDimensions(int index, std::vector<int> &rdims) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetBlockParameters(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetBlockParameterDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    std::vector<int> t;
    rdims.swap(t);
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        rdims.push_back(dimArray[dIndex + dimIdx]);
    }
}

uint8_T dync::DynielCore::getBlockParameterDataType(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetBlockParameters(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetBlockParameterDataTypeIdx(params, index);
    auto slDataType = rtwCAPI_GetDataTypeSLId(dataTypeMap, dTypeIdx);
    return slDataType;
}

uint16_T dync::DynielCore::getBlockParameterDataTypeSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetBlockParameters(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetBlockParameterDataTypeIdx(params, index);
    auto dataSize = rtwCAPI_GetDataTypeSize(dataTypeMap, dTypeIdx);
    return dataSize;
}

uint_T dync::DynielCore::getModelParametersNum() const
{
    return getStaticMap()->Params.numModelParameters;
}

std::string dync::DynielCore::getModelParameterName(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetModelParameters(mmi);
    auto name   = rtwCAPI_GetModelParameterName(params, index);
    return std::string(std::move(name));
}

void *dync::DynielCore::getModelParameterPointer(int index) const
{
    auto mmi = getInfo();
    auto params         = rtwCAPI_GetModelParameters(mmi);
    auto addrIdx        = rtwCAPI_GetModelParameterAddrIdx(params, index);
    auto dataAddrMap    = rtwCAPI_GetDataAddressMap(mmi);
    return dataAddrMap[addrIdx];
}

uint_T dync::DynielCore::getModelParameterDimension(int index) const
{
    auto mmi = getInfo();
    auto params   = rtwCAPI_GetModelParameters(mmi);
    auto dimMap   = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx   = rtwCAPI_GetModelParameterDimensionIdx(params, index);
    auto nDims    = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex   = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    auto dimAllSize = 1;
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        auto d = dimArray[dIndex + dimIdx];
        //ss << dims[dimIdx] << ",";
        dimAllSize *= d;
    }
    return dimAllSize;
}

uint_T dync::DynielCore::getModelParameterDimensionSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetModelParameters(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);

    auto dimIdx = rtwCAPI_GetModelParameterDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    return nDims;
}

void dync::DynielCore::getModelParameterDimensions(int index, std::vector<int> &rdims) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetModelParameters(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetModelParameterDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    std::vector<int> t;
    rdims.swap(t);
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        rdims.push_back(dimArray[dIndex + dimIdx]);
    }
}

uint8_T dync::DynielCore::getModelParameterDataType(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetModelParameters(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetModelParameterDataTypeIdx(params, index);
    auto slDataType = rtwCAPI_GetDataTypeSLId(dataTypeMap, dTypeIdx);
    return slDataType;
}

uint16_T dync::DynielCore::getModelParameterDataTypeSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetModelParameters(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetModelParameterDataTypeIdx(params, index);
    auto dataSize = rtwCAPI_GetDataTypeSize(dataTypeMap, dTypeIdx);
    return dataSize;
}

uint_T dync::DynielCore::getSignalsNum() const
{
    return getStaticMap()->Signals.numSignals;
}

std::string dync::DynielCore::getSignalName(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto name = rtwCAPI_GetSignalName(params, index);
    return std::string(std::move(name));
}

std::string dync::DynielCore::getSignalBlockPath(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto path = rtwCAPI_GetSignalBlockPath(params, index);
    return std::string(std::move(path));
}

void *dync::DynielCore::getSignalPointer(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto addrIdx = rtwCAPI_GetSignalAddrIdx(params, index);
    auto dataAddrMap = rtwCAPI_GetDataAddressMap(mmi);
    return dataAddrMap[addrIdx];
}

uint_T dync::DynielCore::getSignalDimension(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    auto dimAllSize = 1;
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        auto d = dimArray[dIndex + dimIdx];
        //ss << dims[dimIdx] << ",";
        dimAllSize *= d;
    }
    return dimAllSize;
}

uint_T dync::DynielCore::getSignalDimensionSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    return nDims;
}

void dync::DynielCore::getSignalDimensions(int index, std::vector<int> &rdims) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    std::vector<int> t;
    rdims.swap(t);
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        rdims.push_back(dimArray[dIndex + dimIdx]);
    }
}

uint8_T dync::DynielCore::getSignalDataType(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetSignalDataTypeIdx(params, index);
    auto slDataType = rtwCAPI_GetDataTypeSLId(dataTypeMap, dTypeIdx);
    return slDataType;
}

uint16_T dync::DynielCore::getSignalDataTypeSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetSignals(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetSignalDataTypeIdx(params, index);
    auto dataSize = rtwCAPI_GetDataTypeSize(dataTypeMap, dTypeIdx);
    return dataSize;
}

uint_T dync::DynielCore::getStatesNum() const
{
    return getStaticMap()->States.numStates;
}

std::string dync::DynielCore::getStateName(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetStates(mmi);
    auto name = rtwCAPI_GetStateName(params, index);
    return std::string(std::move(name));
}

void *dync::DynielCore::getStatePointer(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetStates(mmi);
    auto addrIdx = rtwCAPI_GetStateAddrIdx(params, index);
    auto dataAddrMap = rtwCAPI_GetDataAddressMap(mmi);
    return dataAddrMap[addrIdx];
}

uint_T dync::DynielCore::getStateDimension(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetStates(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetStateDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    auto dimAllSize = 1;
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        auto d = dimArray[dIndex + dimIdx];
        //ss << dims[dimIdx] << ",";
        dimAllSize *= d;
    }
    return dimAllSize;
}

uint_T dync::DynielCore::getStateDimensionSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetStates(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);

    auto dimIdx = rtwCAPI_GetStateDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    return nDims;
}

void dync::DynielCore::getStateDimensions(int index, std::vector<int> &rdims) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetStates(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetStateDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    std::vector<int> t;
    rdims.swap(t);
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        rdims.push_back(dimArray[dIndex + dimIdx]);
    }
}

uint8_T dync::DynielCore::getStateDataType(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetStates(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetStateDataTypeIdx(params, index);
    auto slDataType = rtwCAPI_GetDataTypeSLId(dataTypeMap, dTypeIdx);
    return slDataType;
}

uint16_T dync::DynielCore::getStateDataTypeSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetStates(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetStateDataTypeIdx(params, index);
    auto dataSize = rtwCAPI_GetDataTypeSize(dataTypeMap, dTypeIdx);
    return dataSize;
}

uint_T dync::DynielCore::getRootInputSignalsNum() const
{
    auto mmi = getInfo();
    auto nrooti = rtwCAPI_GetNumRootInputs(mmi);
    return nrooti;
}

std::string dync::DynielCore::getRootInputSignalName(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto name = rtwCAPI_GetSignalName(params, index);
    return std::string(std::move(name));
}

std::string dync::DynielCore::getRootInputSignalBlockPath(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto name = rtwCAPI_GetSignalBlockPath(params, index);
    return std::string(std::move(name));
}

void *dync::DynielCore::getRootInputSignalPointer(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto addrIdx = rtwCAPI_GetSignalAddrIdx(params, index);
    auto dataAddrMap = rtwCAPI_GetDataAddressMap(mmi);
    return dataAddrMap[addrIdx];
}

uint_T dync::DynielCore::getRootInputSignalDimension(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    auto dimAllSize = 1;
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        auto d = dimArray[dIndex + dimIdx];
        //ss << dims[dimIdx] << ",";
        dimAllSize *= d;
    }
    return dimAllSize;
}

uint_T dync::DynielCore::getRootInputSignalDimensionSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    return nDims;
}

void dync::DynielCore::getRootInputSignalDimensions(int index, std::vector<int> &rdims) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    std::vector<int> t;
    rdims.swap(t);
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        rdims.push_back(dimArray[dIndex + dimIdx]);
    }
}

uint8_T dync::DynielCore::getRootInputSignalDataType(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetSignalDataTypeIdx(params, index);
    auto slDataType = rtwCAPI_GetDataTypeSLId(dataTypeMap, dTypeIdx);
    return slDataType;
}

uint16_T dync::DynielCore::getRootInputSignalDataTypeSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootInputs(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetSignalDataTypeIdx(params, index);
    auto dataSize = rtwCAPI_GetDataTypeSize(dataTypeMap, dTypeIdx);
    return dataSize;
}

uint_T dync::DynielCore::getRootOutputSignalsNum() const
{
    auto mmi = getInfo();
    auto nrooto = rtwCAPI_GetNumRootOutputs(mmi);
    return nrooto;
}

std::string dync::DynielCore::getRootOutputSignalName(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto name = rtwCAPI_GetSignalName(params, index);
    return std::string(std::move(name));
}

std::string dync::DynielCore::getRootOutputSignalBlockPath(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto name = rtwCAPI_GetSignalBlockPath(params, index);
    return std::string(std::move(name));
}

void *dync::DynielCore::getRootOutputSignalPointer(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto addrIdx = rtwCAPI_GetSignalAddrIdx(params, index);
    auto dataAddrMap = rtwCAPI_GetDataAddressMap(mmi);
    return dataAddrMap[addrIdx];
}

uint_T dync::DynielCore::getRootOutputSignalDimension(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    auto dimAllSize = 1;
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        auto d = dimArray[dIndex + dimIdx];
        //ss << dims[dimIdx] << ",";
        dimAllSize *= d;
    }
    return dimAllSize;
}

uint_T dync::DynielCore::getRootOutputSignalDimensionSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    return nDims;
}

void dync::DynielCore::getRootOutputSignalDimensions(int index, std::vector<int> &rdims) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto dimMap = rtwCAPI_GetDimensionMap(mmi);
    auto dimArray = rtwCAPI_GetDimensionArray(mmi);

    auto dimIdx = rtwCAPI_GetSignalDimensionIdx(params, index);
    auto nDims = rtwCAPI_GetNumDims(dimMap, dimIdx);
    auto dIndex = rtwCAPI_GetDimArrayIndex(dimMap, dimIdx);

    std::vector<int> t;
    rdims.swap(t);
    for (dimIdx = 0; dimIdx < nDims; dimIdx++) {
        rdims.push_back(dimArray[dIndex + dimIdx]);
    }
}

uint8_T dync::DynielCore::getRootOutputSignalDataType(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetSignalDataTypeIdx(params, index);
    auto slDataType = rtwCAPI_GetDataTypeSLId(dataTypeMap, dTypeIdx);
    return slDataType;
}

uint16_T dync::DynielCore::getRootOutputSignalDataTypeSize(int index) const
{
    auto mmi = getInfo();
    auto params = rtwCAPI_GetRootOutputs(mmi);
    auto dataTypeMap = rtwCAPI_GetDataTypeMap(mmi);
    auto dTypeIdx = rtwCAPI_GetSignalDataTypeIdx(params, index);
    auto dataSize = rtwCAPI_GetDataTypeSize(dataTypeMap, dTypeIdx);
    return dataSize;
}


ModelInterface_t *dync::DynielCore::modelInterface() const
{
    return modelInterface_;
}

void dync::DynielCore::setModelInterface(ModelInterface_t *newModelInterface)
{
    modelInterface_ = newModelInterface;
}

rtwCAPI_ModelMappingStaticInfo *dync::DynielCore::getStaticMap() const
{
    return getInfo()->staticMap;
}

rtwCAPI_ModelMappingInfo *dync::DynielCore::getInfo() const
{
    return modelInterface()->pmmi;
}
