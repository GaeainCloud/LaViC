
#include "AgentService.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "AosKernelCommon.h"
#include "base_define.h"

#include "redismanager.h"
#include <QDir>
#include "runningmodeconfig.h"
#include "AosKernelCommon.h"
#include "../../gaeactor_hub_manager.h"
#include "gaeactor_processor_interface.h"
#include "LocationHelper.h"
#include "../../review_manager.h"
#include "../../../gaeactor-hub/env/EnvServiceClientHub.h"
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStringList>
#include <cmath>

namespace {

constexpr const char* kFixedHgtMountPath = "/home/lavic/core/serviceData/hgt";

oatpp::String toOatppString(const QString& value)
{
    return oatpp::String(value.toStdString().c_str());
}

QString compactJson(const QJsonObject& object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

bool isValidLatLon(double lat, double lon)
{
    return std::isfinite(lat) && std::isfinite(lon)
        && lat >= -90.0 && lat <= 90.0
        && lon >= -180.0 && lon <= 180.0;
}

QString hgtTileNameFromLatLon(double lat, double lon)
{
    const int southLat = lat >= 90.0 ? 89 : static_cast<int>(std::floor(lat));
    const int westLon = lon >= 180.0 ? 179 : static_cast<int>(std::floor(lon));
    const QChar latHemisphere = southLat < 0 ? QChar('S') : QChar('N');
    const QChar lonHemisphere = westLon < 0 ? QChar('W') : QChar('E');
    return QStringLiteral("%1%2%3%4.hgt")
        .arg(latHemisphere)
        .arg(std::abs(southLat), 2, 10, QLatin1Char('0'))
        .arg(lonHemisphere)
        .arg(std::abs(westLon), 3, 10, QLatin1Char('0'));
}

QString firstImportError(const QJsonObject& result)
{
    const QString error = result.value(QStringLiteral("error")).toString().trimmed();
    if (!error.isEmpty()) {
        return error;
    }
    const QJsonArray errors = result.value(QStringLiteral("errors")).toArray();
    if (!errors.isEmpty()) {
        return errors.first().toObject().value(QStringLiteral("error")).toString();
    }
    return QString();
}

QString hgtMissingMessage(const QString& tile)
{
    return tile.isEmpty()
        ? QStringLiteral("对应高程文件不存在")
        : QStringLiteral("对应高程文件不存在: %1").arg(tile);
}

int hgtSamplesForSize(qint64 sizeBytes)
{
    if (sizeBytes == 1201LL * 1201LL * 2LL) {
        return 1201;
    }
    if (sizeBytes == 3601LL * 3601LL * 2LL) {
        return 3601;
    }
    return 0;
}

bool parseHgtTileFileName(const QString& fileName, int& southLat, int& westLon)
{
    const QString base = QFileInfo(fileName).completeBaseName().toUpper();
    if (base.size() != 7) {
        return false;
    }

    const QChar latHemisphere = base.at(0);
    const QChar lonHemisphere = base.at(3);
    if ((latHemisphere != QChar('N') && latHemisphere != QChar('S'))
        || (lonHemisphere != QChar('E') && lonHemisphere != QChar('W'))) {
        return false;
    }

    bool okLat = false;
    bool okLon = false;
    const int latValue = base.mid(1, 2).toInt(&okLat);
    const int lonValue = base.mid(4, 3).toInt(&okLon);
    if (!okLat || !okLon || latValue > 90 || lonValue > 180) {
        return false;
    }

    southLat = latHemisphere == QChar('S') ? -latValue : latValue;
    westLon = lonHemisphere == QChar('W') ? -lonValue : lonValue;
    return southLat >= -90 && southLat <= 89 && westLon >= -180 && westLon <= 179;
}

void applyHgtJsonToDto(const oatpp::Object<HgtFileDto>& file, const QJsonObject& tile)
{
    const QJsonObject bbox = tile.value(QStringLiteral("bbox")).toObject();

    file->tile = toOatppString(tile.value(QStringLiteral("tile")).toString());
    file->path = toOatppString(tile.value(QStringLiteral("path")).toString());
    file->fileName = toOatppString(tile.value(QStringLiteral("file_name")).toString());
    file->status = toOatppString(tile.value(QStringLiteral("status")).toString());
    file->loaded = tile.value(QStringLiteral("loaded")).toBool(false);
    file->southLat = tile.value(QStringLiteral("south_lat")).toInt(0);
    file->westLon = tile.value(QStringLiteral("west_lon")).toInt(0);
    file->samples = tile.value(QStringLiteral("samples")).toInt(0);
    file->sizeBytes = static_cast<v_int64>(tile.value(QStringLiteral("size_bytes")).toVariant().toLongLong());
    file->bboxSouth = bbox.value(QStringLiteral("south")).toDouble(0.0);
    file->bboxWest = bbox.value(QStringLiteral("west")).toDouble(0.0);
    file->bboxNorth = bbox.value(QStringLiteral("north")).toDouble(0.0);
    file->bboxEast = bbox.value(QStringLiteral("east")).toDouble(0.0);
}

oatpp::Object<HgtFileDto> hgtFileDtoFromJson(const QJsonObject& tile)
{
    auto file = HgtFileDto::createShared();
    applyHgtJsonToDto(file, tile);
    return file;
}

oatpp::Object<HgtFileDto> hgtFileDtoFromFile(const QFileInfo& fileInfo)
{
    auto file = HgtFileDto::createShared();
    int southLat = 0;
    int westLon = 0;
    const bool validName = parseHgtTileFileName(fileInfo.fileName(), southLat, westLon);
    const int samples = hgtSamplesForSize(fileInfo.size());
    const QString tileName = validName
        ? QFileInfo(fileInfo.fileName()).completeBaseName().toUpper() + QStringLiteral(".hgt")
        : fileInfo.fileName();

    file->tile = toOatppString(tileName);
    file->path = toOatppString(fileInfo.absoluteFilePath());
    file->fileName = toOatppString(fileInfo.fileName());
    file->status = toOatppString(validName
        ? (samples > 0 ? QStringLiteral("mounted") : QStringLiteral("invalid_size"))
        : QStringLiteral("invalid_name"));
    file->loaded = false;
    file->southLat = validName ? southLat : 0;
    file->westLon = validName ? westLon : 0;
    file->samples = samples;
    file->sizeBytes = static_cast<v_int64>(fileInfo.size());
    file->bboxSouth = validName ? southLat : 0.0;
    file->bboxWest = validName ? westLon : 0.0;
    file->bboxNorth = validName ? southLat + 1.0 : 0.0;
    file->bboxEast = validName ? westLon + 1.0 : 0.0;

    return file;
}

} // namespace

AgentService::AgentService()
{
    m_jsonmapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
    m_jsonmapper->getSerializer()->getConfig()->useBeautifier = false;
}

AgentService::~AgentService()
{

}

oatpp::Object<RunningModeSetttingsDto> AgentService::outputRunningMode()
{
    auto _RunningModeSetttingsDto = RunningModeSetttingsDto::createShared();

    _RunningModeSetttingsDto->transposdata = runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_POSDATA();
    _RunningModeSetttingsDto->transposdatapoi = runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_POSDATA_POI();
    _RunningModeSetttingsDto->transsensordata = runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_SENSORDATA();
    _RunningModeSetttingsDto->transeventdata = runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_EVENTDATA();
    _RunningModeSetttingsDto->transsmdinfodata = runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_SMDINFODATA();

    _RunningModeSetttingsDto->recordrecivedata = runningmode::RunningModeConfig::getInstance().get_USING_RECORD_RECEIVE_DATA();
    _RunningModeSetttingsDto->recordreviewdata = runningmode::RunningModeConfig::getInstance().get_USING_RECORD_REVIEW_DATA();
    _RunningModeSetttingsDto->recordhdf5data = runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA();
    _RunningModeSetttingsDto->recordhdf5data_userdef = runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA_USERDEF();
    _RunningModeSetttingsDto->recordhdf5data_intervalvar = runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA_INERVALVAR();
    _RunningModeSetttingsDto->recordhdf5data_agentpos = runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA_AGENTPOS();
    _RunningModeSetttingsDto->recordsqlitedata = runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA();

    _RunningModeSetttingsDto->createbyruntimedata = runningmode::RunningModeConfig::getInstance().get_USING_CREATE_BY_RUNTIMEDATA();
    _RunningModeSetttingsDto->experimentautostart = runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START();
    _RunningModeSetttingsDto->dealupdateevent = runningmode::RunningModeConfig::getInstance().get_USING_DEAL_UPDATE_EVENT();
    _RunningModeSetttingsDto->dealsensingfilter = runningmode::RunningModeConfig::getInstance().get_USING_DEAL_SENSINGMEDIA_FILTER();
    _RunningModeSetttingsDto->dealattachfilter = runningmode::RunningModeConfig::getInstance().get_USING_DEAL_ATTACHED_FILTER();
    _RunningModeSetttingsDto->dealattachgenerate = runningmode::RunningModeConfig::getInstance().get_USING_DEAL_ATTACHED_GENERATE();
    _RunningModeSetttingsDto->dealeventorder = runningmode::RunningModeConfig::getInstance().get_USING_DEAL_EVENT_BY_TIMESTAMP_ORDER();
    _RunningModeSetttingsDto->generatesensebysweep = runningmode::RunningModeConfig::getInstance().get_USING_DEAL_GENERATE_SENSE_BY_SWEEP();
    _RunningModeSetttingsDto->hightriplespeed = runningmode::RunningModeConfig::getInstance().get_USING_DEAL_HIGH_TRIPLE_SPEED();
    _RunningModeSetttingsDto->clearoldsensingforce = runningmode::RunningModeConfig::getInstance().get_MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE();
    _RunningModeSetttingsDto->debuginfo = runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO();
    _RunningModeSetttingsDto->filtertarget = runningmode::RunningModeConfig::getInstance().get_MODE_USING_FILTER_TARGET();
    _RunningModeSetttingsDto->echogeneretedirect = runningmode::RunningModeConfig::getInstance().get_MODE_USING_ECHO_GENERATE_DIRECT();
    _RunningModeSetttingsDto->runningparallel = runningmode::RunningModeConfig::getInstance().get_MODE_USING_RUNNING_PARALLEL_MODE();
    _RunningModeSetttingsDto->mode939 = runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE();


    return _RunningModeSetttingsDto;
}

oatpp::Object<RunningModeSetttingsDto> AgentService::inputRunningMode(const oatpp::Object<RunningModeSetttingsDto> &dto)
{
    bool runningparallel = runningmode::RunningModeConfig::getInstance().get_MODE_USING_RUNNING_PARALLEL_MODE();
    bool mode939 = runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE();

    bool createbyruntimedata = runningmode::RunningModeConfig::getInstance().get_USING_CREATE_BY_RUNTIMEDATA();
    bool experimentautostart = runningmode::RunningModeConfig::getInstance().get_USING_EXPERIMENT_AUTO_START();

    runningmode::tagRunningModeParam _tagRunningModeParam;
    _tagRunningModeParam._USING_TRANS_MODE_POSDATA = dto->transposdata;
    _tagRunningModeParam._USING_TRANS_MODE_POSDATA_POI = dto->transposdatapoi;
    _tagRunningModeParam._USING_TRANS_MODE_SENSORDATA = dto->transsensordata;
    _tagRunningModeParam._USING_TRANS_MODE_EVENTDATA = dto->transeventdata;
    _tagRunningModeParam._USING_TRANS_MODE_SMDINFODATA = dto->transsmdinfodata;
    _tagRunningModeParam._USING_RECORD_RECEIVE_DATA = dto->recordrecivedata;

    _tagRunningModeParam._USING_RECORD_REVIEW_DATA = dto->recordreviewdata;
    _tagRunningModeParam._USING_RECORD_HDF5_DATA = dto->recordhdf5data;
    _tagRunningModeParam._USING_RECORD_HDF5_DATA_USERDEF = dto->recordhdf5data_userdef;
    _tagRunningModeParam._USING_RECORD_HDF5_DATA_INERVALVAR = dto->recordhdf5data_intervalvar;
    _tagRunningModeParam._USING_RECORD_HDF5_DATA_AGENTPOS = dto->recordhdf5data_agentpos;
    _tagRunningModeParam._USING_RECORD_SQLITE_DATA = dto->recordsqlitedata;


    _tagRunningModeParam._USING_CREATE_BY_RUNTIMEDATA = dto->createbyruntimedata;
    _tagRunningModeParam._USING_EXPERIMENT_AUTO_START = dto->experimentautostart;
    _tagRunningModeParam._USING_DEAL_UPDATE_EVENT = dto->dealupdateevent;
    _tagRunningModeParam._USING_DEAL_SENSINGMEDIA_FILTER = dto->dealsensingfilter;
    _tagRunningModeParam._USING_DEAL_ATTACHED_FILTER = dto->dealattachfilter;
    _tagRunningModeParam._USING_DEAL_ATTACHED_GENERATE = dto->dealattachgenerate;
    _tagRunningModeParam._USING_DEAL_EVENT_BY_TIMESTAMP_ORDER = dto->dealeventorder;
    _tagRunningModeParam._USING_DEAL_GENERATE_SENSE_BY_SWEEP = dto->generatesensebysweep;
    _tagRunningModeParam._USING_DEAL_HIGH_TRIPLE_SPEED = dto->hightriplespeed;    
    _tagRunningModeParam._MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE = dto->clearoldsensingforce;
    _tagRunningModeParam._MODE_USING_FILTER_TARGET = dto->filtertarget;
    _tagRunningModeParam._MODE_USING_DEBUG_INFO = dto->debuginfo;
    _tagRunningModeParam._MODE_USING_RUNNING_PARALLEL_MODE = dto->runningparallel;
    _tagRunningModeParam._MODE_USING_939_MODE = dto->mode939;
    _tagRunningModeParam._MODE_USING_ECHO_GENERATE_DIRECT = dto->echogeneretedirect;
    runningmode::RunningModeConfig::getInstance().update(_tagRunningModeParam);

    runningmode::RunningModeConfig::getInstance().load();

    bool bNeedReload = false;
    if(runningparallel != _tagRunningModeParam._MODE_USING_RUNNING_PARALLEL_MODE)
    {
        bNeedReload = true;
    }
    else
    {
        if(!_tagRunningModeParam._MODE_USING_RUNNING_PARALLEL_MODE)
        {
            if(mode939 != _tagRunningModeParam._MODE_USING_939_MODE)
            {
                bNeedReload = true;
            }
        }
    }
    if(createbyruntimedata != _tagRunningModeParam._USING_CREATE_BY_RUNTIMEDATA)
    {
        bNeedReload = true;
    }
    if(experimentautostart != _tagRunningModeParam._USING_EXPERIMENT_AUTO_START)
    {
        bNeedReload = true;
    }

    if(bNeedReload)
    {
        if(_tagRunningModeParam._MODE_USING_939_MODE)
        {
            runningmode::RunningModeConfig::getInstance().restart_process("TierAirlineAirPortSimulation");
//            runningmode::RunningModeConfig::getInstance().restart_process("LaViCDesktop");
        }
        else
        {
            geactorhubmanager::GaeactorHubManager::getInstance().setRunningSim(true);
        }
    }

    return dto;
}

oatpp::Object<pluginsItemDto> AgentService::outputFreqHoppingPlugins()
{
    //std::cout<<"*************recv query plugins"<<std::endl;

    QString prefix = "";
    QString suffix = "dll";
#if defined (Q_OS_WIN)
    suffix = "dll";
#elif defined (Q_OS_MAC)
    prefix = "lib";
    suffix = "dylib";
#elif defined (Q_OS_LINUX)
    prefix = "lib";
    suffix = "so";
#else
#error "Current aos-kernel only runnable on Win/Mac/Linux systems."
#endif

    std::unordered_map<QString, std::tuple<QJsonObject,QString>> _mPlugins;

    QString pluginsdir = QCoreApplication::applicationDirPath() + "/apps/DynaModex/freqhopping";
    QString  pluginsavedir = pluginsdir;
    QDir rootdir(pluginsdir);
    rootdir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
    QFileInfoList fileEntryList = rootdir.entryInfoList();
    for (auto fileinfo : fileEntryList)
    {
        if (fileinfo.isDir())
        {
            QString titledir = fileinfo.absoluteFilePath();
            QString pluginitembasename = fileinfo.baseName();
            QDir timedir(titledir);
            timedir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
            QFileInfoList fileEntryListtime = timedir.entryInfoList();
            for (auto fileinfotime : fileEntryListtime)
            {
                if(fileinfotime.isFile())
                {
                    QString suffixdst = fileinfotime.completeSuffix();
                    QString plugininstacebasename = fileinfotime.baseName();
                    QString filename = fileinfotime.absoluteFilePath();
                    if(suffixdst == suffix)
                    {
                        if(_mPlugins.find(plugininstacebasename) == _mPlugins.end())
                        {
                            _mPlugins.insert(std::make_pair(plugininstacebasename, std::tuple<QJsonObject,QString>()));
                        }
                    }
                    else if(suffixdst == "json")
                    {
                        QJsonObject jsontmp;
                        jsontmp = aos::AosKernelCommon::read_json_file_object(filename);
                        if(_mPlugins.find(plugininstacebasename) == _mPlugins.end())
                        {
                            _mPlugins.insert(std::make_pair(plugininstacebasename, std::make_tuple(jsontmp,filename)));
                        }
                        else
                        {
                            std::get<0>(_mPlugins.at(plugininstacebasename)) = jsontmp;
                            std::get<1>(_mPlugins.at(plugininstacebasename)) = filename;
                        }
                    }
                }
            }
        }
    }

    ////////////////////////////////////////////////////////


    ////////////////////////////////////////////////////////
    auto _pluginsItemDto = pluginsItemDto::createShared();
    _pluginsItemDto->plugintype = "freqhopping";
    _pluginsItemDto->plugininstances = oatpp::Vector<oatpp::Object<plugininstaceDto>>::createShared();
        ////////////////////////////////////////////////////////

    auto subplugins_itor = _mPlugins.begin();
    while(subplugins_itor != _mPlugins.end())
    {
        auto &pluginname = subplugins_itor->first;
        QJsonObject& js = std::get<0>(subplugins_itor->second);
        auto& jsfilename = std::get<1>(subplugins_itor->second);
        ////////////////////////////////////////////////////////
        auto _plugininstaceDto = plugininstaceDto::createShared();
        _plugininstaceDto->pluginname = pluginname.toStdString();
        _plugininstaceDto->pluginfilepath = jsfilename.toStdString();

        _plugininstaceDto->pluginsettings = aos::AosKernelCommon::json_object_to_string(js).toStdString();
        _pluginsItemDto->plugininstances->push_back(_plugininstaceDto);
        ////////////////////////////////////////////////////////
        subplugins_itor++;
    }
    return _pluginsItemDto;
}

oatpp::Object<pluginsDto> AgentService::outputPlugins()
{
    //std::cout<<"*************recv query plugins"<<std::endl;
    QString prefix = "";
    QString suffix = "dll";
#if defined (Q_OS_WIN)
    suffix = "dll";
#elif defined (Q_OS_MAC)
    prefix = "lib";
    suffix = "dylib";
#elif defined (Q_OS_LINUX)
    prefix = "lib";
    suffix = "so";
#else
#error "Current aos-kernel only runnable on Win/Mac/Linux systems."
#endif
    std::unordered_map<QString, std::unordered_map<QString, std::tuple<QJsonObject,QString>>> _mPlugins;

    QString pluginsdir = QCoreApplication::applicationDirPath() + "/apps/DynaModex";
    QDir timedir(pluginsdir);
    timedir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
    QFileInfoList fileEntryListtime = timedir.entryInfoList();
    for (auto fileinfotime : fileEntryListtime)
    {
        if (fileinfotime.isDir())
        {
            QString  pluginsavedir = fileinfotime.absoluteFilePath();
            QString pluginsbasename = fileinfotime.baseName();

            std::unordered_map<QString, std::tuple<QJsonObject,QString>> *subplugins = nullptr;
            if(_mPlugins.find(pluginsbasename) == _mPlugins.end())
            {
                _mPlugins.insert(std::make_pair(pluginsbasename, std::unordered_map<QString, std::tuple<QJsonObject,QString>>()));
            }
            subplugins = &_mPlugins.at(pluginsbasename);

            QDir rootdir(pluginsavedir);
            rootdir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
            QFileInfoList fileEntryList = rootdir.entryInfoList();
            for (auto fileinfo : fileEntryList)
            {
                if (fileinfo.isDir())
                {
                    QString titledir = fileinfo.absoluteFilePath();
                    QString pluginitembasename = fileinfo.baseName();
                    QDir timedir(titledir);
                    timedir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
                    QFileInfoList fileEntryListtime = timedir.entryInfoList();
                    for (auto fileinfotime : fileEntryListtime)
                    {
                        if(fileinfotime.isFile())
                        {
                            QString suffixdst = fileinfotime.completeSuffix();
                            QString plugininstacebasename = fileinfotime.baseName();
                            QString filename = fileinfotime.absoluteFilePath();
                            if(suffixdst == suffix)
                            {
                                if(subplugins->find(plugininstacebasename) == subplugins->end())
                                {
                                    subplugins->insert(std::make_pair(plugininstacebasename, std::tuple<QJsonObject,QString>()));
                                }
                            }
                            else if(suffixdst == "json")
                            {
                                QJsonObject jsontmp;
                                jsontmp = aos::AosKernelCommon::read_json_file_object(filename);
                                if(subplugins->find(plugininstacebasename) == subplugins->end())
                                {
                                    subplugins->insert(std::make_pair(plugininstacebasename, std::make_tuple(jsontmp,filename)));
                                }
                                else
                                {
                                    std::get<0>(subplugins->at(plugininstacebasename)) = jsontmp;
                                    std::get<1>(subplugins->at(plugininstacebasename)) = filename;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    ////////////////////////////////////////////////////////

    auto _pluginsDto = pluginsDto::createShared();
    _pluginsDto->plugins = oatpp::Vector<oatpp::Object<pluginsItemDto>>::createShared();

    ////////////////////////////////////////////////////////
    auto _mPlugins_itor = _mPlugins.begin();
    while(_mPlugins_itor != _mPlugins.end())
    {
        auto &plugintypename = _mPlugins_itor->first;

        ////////////////////////////////////////////////////////
        auto _pluginsItemDto = pluginsItemDto::createShared();
        _pluginsItemDto->plugintype = plugintypename.toStdString();
        _pluginsItemDto->plugininstances = oatpp::Vector<oatpp::Object<plugininstaceDto>>::createShared();
            ////////////////////////////////////////////////////////

        std::unordered_map<QString, std::tuple<QJsonObject,QString>> &subplugins = _mPlugins_itor->second;
        auto subplugins_itor = subplugins.begin();
        while(subplugins_itor != subplugins.end())
        {
            auto &pluginname = subplugins_itor->first;
            QJsonObject& js = std::get<0>(subplugins_itor->second);
            auto& jsfilename = std::get<1>(subplugins_itor->second);
            ////////////////////////////////////////////////////////
            auto _plugininstaceDto = plugininstaceDto::createShared();
            _plugininstaceDto->pluginname = pluginname.toStdString();
            _plugininstaceDto->pluginfilepath = jsfilename.toStdString();

            _plugininstaceDto->pluginsettings = aos::AosKernelCommon::json_object_to_string(js).toStdString();
            _pluginsItemDto->plugininstances->push_back(_plugininstaceDto);
            ////////////////////////////////////////////////////////
            subplugins_itor++;
        }
        _pluginsDto->plugins->push_back(_pluginsItemDto);
        _mPlugins_itor++;
    }
    return _pluginsDto;
}

QJsonArray AgentService::getSensingConnectiones(const std::vector<UINT64> &queryagentids)
{
    QJsonArray sensingInfos;
    AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS sensingconnectitones = gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectiones(queryagentids);

    auto sensingconnectitones_itor = sensingconnectitones.cbegin();
    while(sensingconnectitones_itor != sensingconnectitones.cend())
    {
        QString bidstr = QString::number(sensingconnectitones_itor->first);
        const MODSIG_AGENTA_SENSINGCONNCTIONS& modsig_hashmap_val = sensingconnectitones_itor->second;
        QJsonArray modsigaids;
        for(auto modsigitor = modsig_hashmap_val.cbegin(); modsigitor != modsig_hashmap_val.cend(); modsigitor++)
        {
            QString modsigstr = QString::number(modsigitor->first);
            const AGENTA_SENSINGCONNCTIONS &aidscs = modsigitor->second;
            QJsonArray aidinfos;
            for(auto aidscs_itor = aidscs.cbegin(); aidscs_itor != aidscs.cend(); aidscs_itor++)
            {
                const gaeacomm::SensingConnection& sc = aidscs_itor->second;
                QJsonObject aidinfo;
                aidinfo = gaeacomm::ConnectionGraph::SensingConnection_to_json(sc);
                aidinfos.push_back(aidinfo);
            }

            QJsonObject modsigaid;
            modsigaid.insert("modsig",modsigstr);
            QString bidmodsighkey = QString("sns_b_m_to_a_%1_%2").arg(bidstr).arg(modsigstr);
            modsigaid.insert("bidmodsighkey", bidmodsighkey);
            modsigaid.insert("aidinfos",aidinfos);
            modsigaids.push_back(modsigaid);
        }
        QJsonObject sensingInfo;
        sensingInfo.insert("bid",bidstr);
        sensingInfo.insert("modsigaids",modsigaids);
        sensingInfos.push_back(sensingInfo);

        sensingconnectitones_itor++;
    }
    return sensingInfos;
}

oatpp::Object<sensingInfosDto> AgentService::outputSensingInfos()
{
    //std::cout<<"*************recv query SensingInfos"<<std::endl;
    QJsonArray sensingInfos;

#ifdef USING_TRANS_BY_ECAL
    sensingInfos = getSensingConnectiones();
#else
    auto sensing_prefix = gaeacomm::ConnectionGraph::get_sensing_hash_bid_head();

    auto matchlist = RedisManager::getInstance().get_all_match_key(sensing_prefix.toStdString());


    for(auto item : matchlist)
    {
        QString bidstr = QString::fromStdString(item);
        QString bidstr_val = bidstr.mid(sensing_prefix.size(), bidstr.size() - sensing_prefix.size());


        QJsonArray modsigaids;
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(item, modsig_hashmap_val);
        auto sensing_modsig_prefix = gaeacomm::ConnectionGraph::get_sensing_hash_field_modsig_head();

        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            QString modsigstr_val = modsigitor->first.mid(sensing_modsig_prefix.size(), modsigitor->first.size() - sensing_modsig_prefix.size());

            std::string val = modsigitor->second;

            QJsonArray aidinfos;
            std::unordered_map<QString,std::string> _hashmap_val;
            RedisManager::getInstance().get_hash_map(val, _hashmap_val);

            if(!_hashmap_val.empty())
            {
                for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
                {
                    if(!itor->second.empty())
                    {
                        QJsonObject aidinfo;
                        if(itor->second.size() == sizeof(gaeacomm::SensingConnection))
                        {
                            gaeacomm::SensingConnection sc;
                            memcpy(&sc, itor->second.c_str(),sizeof(gaeacomm::SensingConnection));
                            if((sc.bvalid_ == E_EVENT_MODE_REMOVE) ? false:true)
                            {
                                aidinfo = gaeacomm::ConnectionGraph::SensingConnection_to_json(sc);
                                aidinfos.push_back(aidinfo);
                            }
                        }
                    }
                }
            }

            QJsonObject modsigaid;
            modsigaid.insert("modsig",modsigstr_val);
            modsigaid.insert("bidmodsighkey",QString::fromStdString(val));
            modsigaid.insert("aidinfos",aidinfos);
            modsigaids.push_back(modsigaid);
        }


        QJsonObject sensingInfo;
        sensingInfo.insert("bid",bidstr_val);
        sensingInfo.insert("modsigaids",modsigaids);
        sensingInfos.push_back(sensingInfo);
    }
#endif

    QJsonObject resultObj;
    resultObj.insert("sensingInfos",sensingInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<sensingInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<sensingInfosDto>>(str);
    return result;
}

oatpp::Object<sensingInfosDto> AgentService::inputSensingAgentQuery(const oatpp::Object<SensingQueryRunningDto> &dto)
{
    //std::cout<<"*************recv query designated SensingInfos"<<std::endl;


    QJsonArray sensingInfos;
#ifdef USING_TRANS_BY_ECAL
    std::vector<UINT64> queryagentids;
    queryagentids.reserve(dto->agentsId->size());
    auto itor = dto->agentsId->begin();
    while(itor != dto->agentsId->end())
    {
        auto bidstr = QString::fromStdString(*itor);
        queryagentids.push_back(bidstr.toULongLong());
        itor++;
    }    
    sensingInfos = getSensingConnectiones(queryagentids);
#else
    auto sensing_prefix = gaeacomm::ConnectionGraph::get_sensing_hash_bid_head();
    auto itor = dto->agentsId->begin();
    while(itor != dto->agentsId->end())
    {
        auto bidstr_val = QString::fromStdString(*itor);

        auto item = sensing_prefix.toStdString() + bidstr_val.toStdString();

        QJsonArray modsigaids;
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(item, modsig_hashmap_val);
        auto sensing_modsig_prefix = gaeacomm::ConnectionGraph::get_sensing_hash_field_modsig_head();

        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            QString modsigstr_val = modsigitor->first.mid(sensing_modsig_prefix.size(), modsigitor->first.size() - sensing_modsig_prefix.size());

            std::string val = modsigitor->second;

            QJsonArray aidinfos;
            std::unordered_map<QString,std::string> _hashmap_val;
            RedisManager::getInstance().get_hash_map(val, _hashmap_val);

            if(!_hashmap_val.empty())
            {
                for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
                {
                    if(!itor->second.empty())
                    {
                        QJsonObject aidinfo;
                        if(itor->second.size() == sizeof(gaeacomm::SensingConnection))
                        {
                            gaeacomm::SensingConnection sc;
                            memcpy(&sc, itor->second.c_str(),sizeof(gaeacomm::SensingConnection));
                            if((sc.bvalid_ == E_EVENT_MODE_REMOVE) ? false:true)
                            {
                                aidinfo = gaeacomm::ConnectionGraph::SensingConnection_to_json(sc);
                                aidinfos.push_back(aidinfo);
                            }
                        }
                    }
                }
            }

            QJsonObject modsigaid;
            modsigaid.insert("bidmodsighkey",QString::fromStdString(val));
            modsigaid.insert("modsig",modsigstr_val);
            modsigaid.insert("aidinfos",aidinfos);
            modsigaids.push_back(modsigaid);
        }


        QJsonObject sensingInfo;
        sensingInfo.insert("bid",bidstr_val);
        sensingInfo.insert("modsigaids",modsigaids);
        sensingInfos.push_back(sensingInfo);
        itor++;
    }
#endif
    QJsonObject resultObj;
    resultObj.insert("sensingInfos",sensingInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<sensingInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<sensingInfosDto>>(str);
    return result;
}

oatpp::Object<AgentAttachParentInfosDto> AgentService::inputAgentAttachQuery(const oatpp::Object<AgentAttachQueryRunningDto> &dto)
{
    QStringList queryagentlables;
    QJsonArray parentagentattachinfos;

    auto labelitor = dto->agentLabels->begin();
    while(labelitor != dto->agentLabels->end())
    {
        auto queryagentlabel = QString::fromStdString(*labelitor);
        queryagentlables.append(queryagentlabel);
        labelitor++;
    }

    auto itor = dto->agentsId->begin();
    while(itor != dto->agentsId->end())
    {
        auto bidstr_val = QString::fromStdString(*itor);


        auto agentlist = gaeacomm::GaeaComm::getInstance().conn_channel().getAttachChildAgentids(bidstr_val.toULongLong());
        QJsonObject parentagentattachinfo;
        parentagentattachinfo.insert("parentagentid",bidstr_val);
        QJsonArray agentattachinfos;
        if(queryagentlables.isEmpty())
        {
            QJsonObject agentattachinfo;
            agentattachinfo.insert("agentlabel","");
            QJsonArray attachagentids;
            for(auto agentlist_itor = agentlist.begin(); agentlist_itor != agentlist.end(); agentlist_itor++)
            {
                const auto &agentid = std::get<0>(*agentlist_itor);
                const gaeacomm::E_AGENT_RELATIONSHIP& _E_AGENT_RELATIONSHIP = std::get<1>(*agentlist_itor);
                QString relationtype;
                switch(_E_AGENT_RELATIONSHIP)
                {
                case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_ATTACH: relationtype = "parent_attach";break;
                case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH: relationtype = "parent_detach";break;
                case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_ATTACH: relationtype = "child_attach";break;
                case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH: relationtype = "child_detach";break;
                case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_COLLABORATE: relationtype = "collaborate";break;
                }
                attachagentids.append(QString::number(agentid));
            }
            agentattachinfo.insert("attachagentids", attachagentids);
            agentattachinfos.append(agentattachinfo);
        }
        else
        {
            for(auto queryagentlable : queryagentlables)
            {
                QJsonObject agentattachinfo;
                agentattachinfo.insert("agentlabel", queryagentlable);
                QJsonArray attachagentids;
                for(auto agentlist_itor = agentlist.begin(); agentlist_itor != agentlist.end(); agentlist_itor++)
                {
                    const auto &agentid = std::get<0>(*agentlist_itor);
                    const gaeacomm::E_AGENT_RELATIONSHIP& _E_AGENT_RELATIONSHIP = std::get<1>(*agentlist_itor);
                    QString relationtype;
                    switch(_E_AGENT_RELATIONSHIP)
                    {
                    case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_ATTACH: relationtype = "parent_attach";break;
                    case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH: relationtype = "parent_detach";break;
                    case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_ATTACH: relationtype = "child_attach";break;
                    case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH: relationtype = "child_detach";break;
                    case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_COLLABORATE: relationtype = "collaborate";break;
                    }

                    if(relationtype.contains(queryagentlable))
                    {
                        attachagentids.append(QString::number(agentid));
                    }
                }
                agentattachinfo.insert("attachagentids", attachagentids);
                agentattachinfos.append(agentattachinfo);
            }
        }
        parentagentattachinfo.insert("agentattachinfos",agentattachinfos);
        parentagentattachinfos.push_back(parentagentattachinfo);
        itor++;
    }

    QJsonObject resultObj;
    resultObj.insert("parentagentattachinfos",parentagentattachinfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<AgentAttachParentInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<AgentAttachParentInfosDto>>(str);
    return result;
}


oatpp::Object<AgentsRelationInfo> AgentService::inputAgentsAttachRelationQuery(const oatpp::Object<AgentAttachQueryRunningDto>& dto)
{
    QJsonArray agentsrelationinfos;
    auto itor = dto->agentsId->begin();
    while(itor != dto->agentsId->end())
    {
        auto bidstr_val = QString::fromStdString(*itor);
#ifdef USING_TRANS_BY_ECAL
        auto agentlist = gaeacomm::GaeaComm::getInstance().conn_channel().getAttachChildAgentids(bidstr_val.toULongLong());
#else
        auto agentlist = gaeacomm::ConnectionRedis::getAttachChildAgentids(bidstr_val.toULongLong());
#endif


        QJsonObject parentagentattachinfo;
        parentagentattachinfo.insert("agentid",bidstr_val);

        QJsonArray agentrelations;
        for(auto agentlist_itor = agentlist.begin(); agentlist_itor != agentlist.end(); agentlist_itor++)
        {
            const auto &agentid = std::get<0>(*agentlist_itor);
            const gaeacomm::E_AGENT_RELATIONSHIP& _E_AGENT_RELATIONSHIP = std::get<1>(*agentlist_itor);
            QString relationtype;
            switch(_E_AGENT_RELATIONSHIP)
            {
            case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_ATTACH: relationtype = "parent_attach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH: relationtype = "parent_detach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_ATTACH: relationtype = "child_attach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH: relationtype = "child_detach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_COLLABORATE: relationtype = "collaborate";break;
            }
            QJsonObject agentrelationsitem;
            agentrelationsitem.insert("agentid",QString::number(agentid));
            agentrelationsitem.insert("relationtype",relationtype);
            agentrelations.append(agentrelationsitem);
        }
        parentagentattachinfo.insert("agentrelations",agentrelations);
        agentsrelationinfos.push_back(parentagentattachinfo);
        itor++;
    }

    QJsonObject resultObj;
    resultObj.insert("agentsrelationinfos",agentsrelationinfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<AgentsRelationInfo> result = m_jsonmapper->readFromString<oatpp::Object<AgentsRelationInfo>>(str);
    return result;
}

oatpp::Object<AgentsRelationInfo> AgentService::inputAgentsCollaborateRelationQuery(const oatpp::Object<AgentAttachQueryRunningDto>& dto)
{
    QJsonArray agentsrelationinfos;
    auto itor = dto->agentsId->begin();
    while(itor != dto->agentsId->end())
    {
        auto bid = QString::fromStdString(*itor).toULongLong();
#ifdef USING_TRANS_BY_ECAL
        auto agentlist = gaeacomm::GaeaComm::getInstance().conn_channel().getCollaborateAgentids(bid);
#else
        auto agentlist = gaeacomm::ConnectionRedis::getCollaborateAgentids(bid);
#endif


        QJsonObject parentagentattachinfo;
        parentagentattachinfo.insert("agentid",QString::number(bid));

        QJsonArray agentrelations;
        for(auto agentlist_itor = agentlist.begin(); agentlist_itor != agentlist.end(); agentlist_itor++)
        {
            const auto &agentid = std::get<0>(*agentlist_itor);
            if(bid == agentid)
            {
                continue;
            }
            const gaeacomm::E_AGENT_RELATIONSHIP& _E_AGENT_RELATIONSHIP = std::get<1>(*agentlist_itor);
            QString relationtype;
            switch(_E_AGENT_RELATIONSHIP)
            {
            case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_ATTACH: relationtype = "parent_attach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH: relationtype = "parent_detach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_ATTACH: relationtype = "child_attach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH: relationtype = "child_detach";break;
            case gaeacomm::E_AGENT_RELATIONSHIP_CHILD_COLLABORATE: relationtype = "collaborate";break;
            }
            QJsonObject agentrelationsitem;
            agentrelationsitem.insert("agentid",QString::number(agentid));
            agentrelationsitem.insert("relationtype",relationtype);
            agentrelations.append(agentrelationsitem);
        }
        parentagentattachinfo.insert("agentrelations",agentrelations);
        agentsrelationinfos.push_back(parentagentattachinfo);
        itor++;
    }

    QJsonObject resultObj;
    resultObj.insert("agentsrelationinfos",agentsrelationinfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<AgentsRelationInfo> result = m_jsonmapper->readFromString<oatpp::Object<AgentsRelationInfo>>(str);
    return result;
}



QJsonArray AgentService::getTargetIndexTargetInfos(const std::vector<uint64_t> &querytargetindx, const std::vector<uint64_t> &querymodsig)
{
    QJsonArray targetInfos;
    
    auto targetInformations = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetInformations(true, querytargetindx, querymodsig);
    auto targetInformations_itor = targetInformations.cbegin();
    while(targetInformations_itor != targetInformations.cend())
    {
        QString targetstr_val = QString::number(targetInformations_itor->first);
        auto &_modsig_targetinfos = targetInformations_itor->second;

        QJsonArray targetmodsighandles;
        for(auto modsigitor = _modsig_targetinfos.cbegin(); modsigitor != _modsig_targetinfos.cend(); modsigitor++)
        {
            auto modsigid = modsigitor->first;
            const gaeacomm::TargetInformationBase &sc = modsigitor->second;
            QJsonObject targetmodsighandle;
            QJsonObject modsighandle;
            modsighandle = gaeacomm::ConnectionGraph::TargetInformationBase_to_json(sc);
            targetmodsighandle.insert("modsigid",QString::number(modsigid));

            ///////////////////////////////////////////////////////////////////////////

            auto patternAgentsitemobj_val = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_patterndata(sc.target_index_);
            if(patternAgentsitemobj_val.has_value())
            {
                auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternAgentsitemobj_val.value()));
                modsighandle.insert("iffcode",patternAgentsitemobj.value("iffcode"));
                modsighandle.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
            }
            ///////////////////////////////////////////////////////////////////////////

#ifdef USING_TRANS_BY_ECAL
            std::optional<std::string> biffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_fusion_id_iffcode(sc.handling_agnt_ids_hash_key);
#else
            std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sc.handling_agnt_ids_hash_key));
#endif
            if(biffcode.has_value())
            {
                modsighandle.insert("biffcode",QString::fromStdString(biffcode.value()));
            }

            targetmodsighandle.insert("modsighandle",modsighandle);
            targetmodsighandles.push_back(targetmodsighandle);
        }
        QJsonObject targetInfo;
        targetInfo.insert("targetId",targetstr_val);
        targetInfo.insert("targetmodsighandles",targetmodsighandles);
        targetInfos.push_back(targetInfo);
        targetInformations_itor++;
    }
    return targetInfos;
}

QJsonArray AgentService::getModsigTargetInfos(const std::vector<uint64_t> &querytargetindx, const std::vector<uint64_t> &querymodsig)
{
    QJsonArray targetInfos;
    auto targetInformations = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetInformations(false, querytargetindx, querymodsig);
    auto targetInformations_itor = targetInformations.cbegin();
    while(targetInformations_itor != targetInformations.cend())
    {
        QString modsigstr_val = QString::number(targetInformations_itor->first);
        auto &_target_targetinfos = targetInformations_itor->second;
        QJsonArray modsigtargethandles;
        for(auto targetindexitor = _target_targetinfos.cbegin(); targetindexitor != _target_targetinfos.cend(); targetindexitor++)
        {
            auto targetIndex = targetindexitor->first;
            const gaeacomm::TargetInformationBase &sc = targetindexitor->second;
            QJsonObject modsigtargethandle;
            QJsonObject modsighandle;
            modsighandle = gaeacomm::ConnectionGraph::TargetInformationBase_to_json(sc);
            modsigtargethandle.insert("targetId",QString::number(targetIndex));

            ///////////////////////////////////////////////////////////////////////////

            auto patternAgentsitemobj_val = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_patterndata(sc.target_index_);
            if(patternAgentsitemobj_val.has_value())
            {
                auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternAgentsitemobj_val.value()));
                modsighandle.insert("iffcode",patternAgentsitemobj.value("iffcode"));
                modsighandle.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
            }
            ///////////////////////////////////////////////////////////////////////////

#ifdef USING_TRANS_BY_ECAL
            std::optional<std::string> biffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_fusion_id_iffcode(sc.handling_agnt_ids_hash_key);
#else
            std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sc.handling_agnt_ids_hash_key));
#endif
            if(biffcode.has_value())
            {
                modsighandle.insert("biffcode",QString::fromStdString(biffcode.value()));
            }

            modsigtargethandle.insert("modsighandle",modsighandle);
            modsigtargethandles.push_back(modsigtargethandle);
        }
        QJsonObject targetInfo;
        targetInfo.insert("modsigid",modsigstr_val);
        targetInfo.insert("modsigtargethandles",modsigtargethandles);
        targetInfos.push_back(targetInfo);

        targetInformations_itor++;
    }
    return targetInfos;
}

oatpp::Object<targetInfosDto> AgentService::outputTargetInfos()
{
    //std::cout<<"*************recv query targetInfos"<<std::endl;

    QJsonArray targetInfos;

#ifdef USING_TRANS_BY_ECAL
    targetInfos = getTargetIndexTargetInfos();
#else

    auto target_prefix = gaeacomm::ConnectionGraph::get_target_hashkey_head();

    auto matchlist = RedisManager::getInstance().get_all_match_key(target_prefix.toStdString());

    for(auto item : matchlist)
    {
        QString targetstr = QString::fromStdString(item);
        QString targetstr_val = targetstr.mid(target_prefix.size(), targetstr.size() - target_prefix.size());

        QJsonArray targetmodsighandles;
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(item, modsig_hashmap_val);

        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->second.empty())
            {
                if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        QJsonObject targetmodsighandle;
                        QJsonObject modsighandle;
                        modsighandle = gaeacomm::ConnectionGraph::TargetInformationBase_to_json(sc);
                        targetmodsighandle.insert("modsigid",modsigitor->first);

                        ///////////////////////////////////////////////////////////////////////////
                        std::string agent_bid_pattern_str;
                        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(sc.target_index_).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
                        {
                            auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
                            modsighandle.insert("iffcode",patternAgentsitemobj.value("iffcode"));
                            modsighandle.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
                        }
                        ///////////////////////////////////////////////////////////////////////////

                        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sc.handling_agnt_ids_hash_key));
                        if(biffcode.has_value())
                        {
                            modsighandle.insert("biffcode",QString::fromStdString(biffcode.value()));
                        }

                        targetmodsighandle.insert("modsighandle",modsighandle);
                        targetmodsighandles.push_back(targetmodsighandle);
                    }
                }
            }
        }


        QJsonObject targetInfo;
        targetInfo.insert("targetId",targetstr_val);
        targetInfo.insert("targetmodsighandles",targetmodsighandles);
        targetInfos.push_back(targetInfo);
    }
#endif

    QJsonObject resultObj;
    resultObj.insert("targetInfos",targetInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<targetInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<targetInfosDto>>(str);
    return result;
}

oatpp::Object<targetInfosDto> AgentService::inputTargetAgentQuery(const oatpp::Object<TargetQueryRunningDto> &dto)
{
    //std::cout<<"*************recv query designated targetInfos"<<std::endl;
    QJsonArray targetInfos;

#ifdef USING_TRANS_BY_ECAL
    std::vector<UINT64> querytargetindx;
    querytargetindx.reserve(dto->targetsId->size());
    auto itor = dto->targetsId->begin();
    while(itor != dto->targetsId->end())
    {
        auto bidstr = QString::fromStdString(*itor);
        querytargetindx.push_back(bidstr.toULongLong());
        itor++;
    }
    targetInfos = getTargetIndexTargetInfos(querytargetindx);
#else

    auto target_prefix = gaeacomm::ConnectionGraph::get_target_hashkey_head();

    auto itor = dto->targetsId->begin();
    while(itor != dto->targetsId->end())
    {
        auto targetstr_val = QString::fromStdString(*itor);

        auto item = target_prefix.toStdString() + targetstr_val.toStdString();
        QJsonArray targetmodsighandles;
        auto matchtargetId_str = RedisManager::getInstance().get_all_match_key(item.c_str());
        for(auto target_hash_key : matchtargetId_str)
        {
            std::unordered_map<QString,std::string> modsig_hashmap_val;
            RedisManager::getInstance().get_hash_map(target_hash_key, modsig_hashmap_val);

            for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
            {
                if(!modsigitor->second.empty())
                {
                    if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                    {
                        gaeacomm::TargetInformationBase sc;
                        memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                        if(sc.bvalid_)
                        {
                            QJsonObject targetmodsighandle;
                            QJsonObject modsighandle;
                            modsighandle = gaeacomm::ConnectionGraph::TargetInformationBase_to_json(sc);
                            targetmodsighandle.insert("modsigid",modsigitor->first);
                            ///////////////////////////////////////////////////////////////////////////
                            std::string agent_bid_pattern_str;
                            if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(sc.target_index_).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
                            {
                                auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
                                modsighandle.insert("iffcode",patternAgentsitemobj.value("iffcode"));
                                modsighandle.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
                            }

                            ///////////////////////////////////////////////////////////////////////////


                            std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sc.handling_agnt_ids_hash_key));
                            if(biffcode.has_value())
                            {
                                modsighandle.insert("biffcode",QString::fromStdString(biffcode.value()));
                            }

                            ///////////////////////////////////////////////////////////////////////////
                            targetmodsighandle.insert("modsighandle",modsighandle);
                            targetmodsighandles.push_back(targetmodsighandle);
                        }
                    }
                }
            }
        }
        QJsonObject targetInfo;
        targetInfo.insert("targetId",targetstr_val);
        targetInfo.insert("targetmodsighandles",targetmodsighandles);
        targetInfos.push_back(targetInfo);

        itor++;
    }
#endif

    QJsonObject resultObj;
    resultObj.insert("targetInfos",targetInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<targetInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<targetInfosDto>>(str);
    return result;
}

oatpp::Object<modsigInfosDto> AgentService::outputModsigInfos()
{
    //std::cout<<"*************recv query modsigInfos"<<std::endl;

    QJsonArray targetInfos;
#ifdef USING_TRANS_BY_ECAL
    targetInfos = getModsigTargetInfos();
#else

    auto modsig_prefix = gaeacomm::ConnectionGraph::get_target_hash_field_modsig_head();

    auto matchlist = RedisManager::getInstance().get_all_match_key(modsig_prefix.toStdString());

    for(auto item : matchlist)
    {
        QString modsigstr = QString::fromStdString(item);
        QString modsigstr_val = modsigstr.mid(modsig_prefix.size(), modsigstr.size() - modsig_prefix.size());

        QJsonArray modsigtargethandles;
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(item, modsig_hashmap_val);

        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->second.empty())
            {
                if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        QJsonObject modsigtargethandle;
                        QJsonObject modsighandle;
                        modsighandle = gaeacomm::ConnectionGraph::TargetInformationBase_to_json(sc);
                        modsigtargethandle.insert("targetId",modsigitor->first);
                        ///////////////////////////////////////////////////////////////////////////
                        std::string agent_bid_pattern_str;
                        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(sc.target_index_).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
                        {
                            auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
                            modsighandle.insert("iffcode",patternAgentsitemobj.value("iffcode"));
                            modsighandle.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
                        }

                        ///////////////////////////////////////////////////////////////////////////

                        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sc.handling_agnt_ids_hash_key));
                        if(biffcode.has_value())
                        {
                            modsighandle.insert("biffcode",QString::fromStdString(biffcode.value()));
                        }
                        ///////////////////////////////////////////////////////////////////////////
                        modsigtargethandle.insert("modsighandle",modsighandle);
                        modsigtargethandles.push_back(modsigtargethandle);
                    }
                }
            }
        }


        QJsonObject targetInfo;
        targetInfo.insert("modsigid",modsigstr_val);
        targetInfo.insert("modsigtargethandles",modsigtargethandles);
        targetInfos.push_back(targetInfo);
    }
#endif


    QJsonObject resultObj;
    resultObj.insert("modsigInfos",targetInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<modsigInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<modsigInfosDto>>(str);
    return result;
}

oatpp::Object<modsigInfosDto> AgentService::inputModsigAgentQuery(const oatpp::Object<ModsigQueryRunningDto> &dto)
{

    //std::cout<<"*************recv query designated modsigInfos"<<std::endl;

    QJsonArray targetInfos;
#ifdef USING_TRANS_BY_ECAL
    std::vector<UINT64> querymodsig;
    querymodsig.reserve(dto->modsigsId->size());
    auto itor = dto->modsigsId->begin();
    while(itor != dto->modsigsId->end())
    {
        auto bidstr = QString::fromStdString(*itor);
        querymodsig.push_back(bidstr.toULongLong());
        itor++;
    }
    targetInfos = getModsigTargetInfos(std::vector<UINT64>(), querymodsig);
#else

    auto modsig_prefix = gaeacomm::ConnectionGraph::get_target_hash_field_modsig_head();

    auto itor = dto->modsigsId->begin();
    while(itor != dto->modsigsId->end())
    {
        auto modsigstr_val = QString::fromStdString(*itor);

        auto item = modsig_prefix.toStdString() + modsigstr_val.toStdString();

        QJsonArray modsigtargethandles;
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(item, modsig_hashmap_val);

        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->second.empty())
            {
                if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        QJsonObject modsigtargethandle;
                        QJsonObject modsighandle;
                        modsighandle = gaeacomm::ConnectionGraph::TargetInformationBase_to_json(sc);
                        modsigtargethandle.insert("targetId",modsigitor->first);

                        ///////////////////////////////////////////////////////////////////////////
                        std::string agent_bid_pattern_str;
                        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(sc.target_index_).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
                        {
                            auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
                            modsighandle.insert("iffcode",patternAgentsitemobj.value("iffcode"));
                            modsighandle.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
                        }

                        ///////////////////////////////////////////////////////////////////////////
                        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sc.handling_agnt_ids_hash_key));
                        if(biffcode.has_value())
                        {
                            modsighandle.insert("biffcode",QString::fromStdString(biffcode.value()));
                        }
                        ///////////////////////////////////////////////////////////////////////////
                        modsigtargethandle.insert("modsighandle",modsighandle);
                        modsigtargethandles.push_back(modsigtargethandle);
                    }
                }
            }
        }


        QJsonObject targetInfo;
        targetInfo.insert("modsigid",modsigstr_val);
        targetInfo.insert("modsigtargethandles",modsigtargethandles);
        targetInfos.push_back(targetInfo);
        itor++;
    }
#endif
    QJsonObject resultObj;
    resultObj.insert("modsigInfos",targetInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<modsigInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<modsigInfosDto>>(str);
    return result;
}

oatpp::Object<targetInfosDto> AgentService::inputTargetModsigAgentQuery(const oatpp::Object<TargetModsigQueryRunningDto> &dto)
{
    //std::cout<<"*************recv query designated targetId modsig targetInfos"<<std::endl;
    QJsonArray targetInfos;

#ifdef USING_TRANS_BY_ECAL
    std::vector<UINT64> querymodsig;
    std::vector<UINT64> querytargetindx;
    querymodsig.reserve(dto->targetModsigsId->size());
    querytargetindx.reserve(dto->targetModsigsId->size());
    auto itor = dto->targetModsigsId->begin();
    while(itor != dto->targetModsigsId->end())
    {
        auto itor_val = *itor;
        QString targetstr_val = QString::fromStdString(itor_val->targetId);
        QString modsigIdstr_val = QString::fromStdString(itor_val->modsigId);
        querymodsig.push_back(modsigIdstr_val.toULongLong());
        querytargetindx.push_back(targetstr_val.toULongLong());
        itor++;
    }

    targetInfos = getTargetIndexTargetInfos(querytargetindx, querymodsig);
#else

    auto target_prefix = gaeacomm::ConnectionGraph::get_target_hashkey_head();
    auto itor = dto->targetModsigsId->begin();
    while(itor != dto->targetModsigsId->end())
    {
        auto itor_val = *itor;
        QString targetstr_val = QString::fromStdString(itor_val->targetId);
        QString modsigIdstr_val = QString::fromStdString(itor_val->modsigId);

        QString targetstr = target_prefix+targetstr_val;
        QString modsigIdstr = gaeacomm::ConnectionGraph::get_target_hash_field_modsig_head()+modsigIdstr_val;

        auto matchtargetId_str = RedisManager::getInstance().get_all_match_key(targetstr.toStdString());
        QJsonArray targetmodsighandles;
        for(auto target_hash_key : matchtargetId_str)
        {

            std::string _val;

            if(RedisManager::getInstance().get_hash(target_hash_key, modsigIdstr.toStdString(), _val))
            {
                if(_val.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, _val.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        QJsonObject targetmodsighandle;
                        QJsonObject modsighandle;
                        modsighandle = gaeacomm::ConnectionGraph::TargetInformationBase_to_json(sc);
                        targetmodsighandle.insert("modsigid",modsigIdstr_val);
                        ///////////////////////////////////////////////////////////////////////////
                        std::string agent_bid_pattern_str;
                        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(sc.target_index_).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
                        {
                            auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
                            modsighandle.insert("iffcode",patternAgentsitemobj.value("iffcode"));
                            modsighandle.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
                        }

                        ///////////////////////////////////////////////////////////////////////////

                        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(sc.handling_agnt_ids_hash_key));
                        if(biffcode.has_value())
                        {
                            modsighandle.insert("biffcode",QString::fromStdString(biffcode.value()));
                        }
                        ///////////////////////////////////////////////////////////////////////////
                        targetmodsighandle.insert("modsighandle",modsighandle);
                        targetmodsighandles.push_back(targetmodsighandle);
                    }
                }
            }
        }

        QJsonObject targetInfo;
        targetInfo.insert("targetId",targetstr_val);
        targetInfo.insert("targetmodsighandles",targetmodsighandles);
        targetInfos.push_back(targetInfo);
        itor++;
    }
#endif

    QJsonObject resultObj;
    resultObj.insert("targetInfos",targetInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<targetInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<targetInfosDto>>(str);
    return result;
}

QJsonArray AgentService::getHandleInfos(const std::vector<TARGETHANDING_KEY> &querytargethandingids)
{
    QJsonArray handleInfos;
    auto  all_target_handling_handleinfos = gaeacomm::GaeaComm::getInstance().conn_channel().get_all_target_handling_handleinfos(querytargethandingids);

    auto all_target_handling_handleinfos_itor = all_target_handling_handleinfos.begin();
    while(all_target_handling_handleinfos_itor != all_target_handling_handleinfos.end())
    {
        const TARGETHANDING_KEY &_hash_handling_agnt_ids_hash_key = all_target_handling_handleinfos_itor->first;

        const UINT64& targetIndex = _hash_handling_agnt_ids_hash_key.target_index;
        const UINT64& handleId = _hash_handling_agnt_ids_hash_key.fusion_id;
        gaeacomm::targethandinghandleinfo &_targethandinghandleinfo = all_target_handling_handleinfos_itor->second;

        QJsonArray handleagentids;
        QJsonArray detect_agents;
        QJsonArray detect_assesses;
        for(auto itor = _targethandinghandleinfo.agentdetects.begin(); itor != _targethandinghandleinfo.agentdetects.end(); itor++)
        {
            const UINT64& agentdetectid = itor->first;
            const std::string& agentdetectiffcode = std::get<0>(itor->second);
            const bool& bvalid_agentdetectid = std::get<1>(itor->second);

            QJsonObject detect_agent_item;
            detect_agent_item.insert("detect_agent_id",QString::number(agentdetectid));
            detect_agent_item.insert("bvalid",bvalid_agentdetectid);
            detect_agents.push_back(detect_agent_item);
        }

        for(auto itor = _targethandinghandleinfo.followagents.begin(); itor != _targethandinghandleinfo.followagents.end(); itor++)
        {
            const UINT64& followagentid = itor->first;
            if(itor->second)
            {
                handleagentids.push_back(QString::number(followagentid));
            }
        }

        for(auto itor = _targethandinghandleinfo.cognitiveplugins.begin(); itor != _targethandinghandleinfo.cognitiveplugins.end(); itor++)
        {
            const std::string& cognitivepluginname = itor->first;
            const std::string& cognitivepluginreason = std::get<0>(itor->second);
            const bool& bvalid_cognitivepluginreason = std::get<1>(itor->second);
            if(bvalid_cognitivepluginreason)
            {
                QJsonObject detect_assesse_item = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(cognitivepluginreason));
                detect_assesse_item.insert("plugin",QString::fromStdString(cognitivepluginname));
                detect_assesses.push_back(detect_assesse_item);
            }
        }

        QJsonObject handleInfo;
        handleInfo.insert("handleId",QString::number(handleId));
        handleInfo.insert("targetId",QString::number(targetIndex));
        handleInfo.insert("handleagentids",handleagentids);
        handleInfo.insert("detect_agents",detect_agents);
        handleInfo.insert("detect_assesses",detect_assesses);
        handleInfo.insert("bvalid",_targethandinghandleinfo.bvalid);
        ///////////////////////////////////////////////////////////////////////////


        auto patternAgentsitemobj_val = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_patterndata(targetIndex);
        if(patternAgentsitemobj_val.has_value())
        {
            auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternAgentsitemobj_val.value()));
            handleInfo.insert("iffcode",patternAgentsitemobj.value("iffcode"));
            handleInfo.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
        }

#ifdef USING_TRANS_BY_ECAL
        std::optional<std::string> biffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_fusion_id_iffcode(handleId);
#else
        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(handleId));
#endif

        if(biffcode.has_value())
        {
            handleInfo.insert("biffcode",QString::fromStdString(biffcode.value()));
        }

        handleInfo.insert("threatstatus",QString::fromStdString(std::get<0>(_targethandinghandleinfo.threatstatus)));
        auto & location = std::get<0>(_targethandinghandleinfo.location);
        handleInfo.insert("rt_target_lon_",location.rt_target_lon_);
        handleInfo.insert("rt_target_lat_",location.rt_target_lat_);
        handleInfo.insert("rt_target_hgt_",location.rt_target_hgt_);
        handleInfo.insert("rt_target_ref_",location.rt_target_ref_);
        handleInfo.insert("rt_target_sim_timestamp",location.rt_target_sim_timestamp);
        handleInfo.insert("speed",location.speed);
        handleInfo.insert("roll",location.roll);
        handleInfo.insert("pitch",location.pitch);
        handleInfo.insert("azimuth",location.azimuth);

        ///////////////////////////////////////////////////////////////////////////
        handleInfos.push_back(handleInfo);

        all_target_handling_handleinfos_itor++;
    }
    return handleInfos;
}

oatpp::Object<handleInfosDto> AgentService::outputHandleInfos()
{
    //std::cout<<"*************recv query handleInfos"<<std::endl;
    QJsonArray handleInfos;

#ifdef USING_TRANS_BY_ECAL
    std::vector<TARGETHANDING_KEY> querytargethandingids;
    handleInfos = getHandleInfos(querytargethandingids);
#else

    auto handle_prefix = gaeacomm::ConnectionRedis::get_tgtfsn_id_();

    auto matchlist = RedisManager::getInstance().get_all_match_key(handle_prefix.toStdString());


    for(auto item : matchlist)
    {
        QString handlestr = QString::fromStdString(item);
        QStringList handlestrlist = handlestr.split("_");

        if(handlestrlist.size() != 4)
        {
            continue;
        }

        auto targetId = handlestrlist.at(2);
        auto handleId = handlestrlist.at(3);

        QJsonArray handleagentids;
        std::unordered_map<QString,std::string> handleIds_hashmap_val;
        RedisManager::getInstance().get_hash_map(item, handleIds_hashmap_val);
        std::string sensor_fusion_unit_id;
        QString threatstatusstr = "unknown";
        gaeacomm::LocationInformationBase _location;
        bool bvalid = false;
        QJsonArray detect_agents;
        QJsonArray detect_assesses;
        for(auto modsigitor = handleIds_hashmap_val.begin(); modsigitor != handleIds_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->first.isEmpty())
            {
                if(modsigitor->first == PLACEHOLDER_STR)
                {
                    sensor_fusion_unit_id = modsigitor->second;
                }
                else if(modsigitor->first == LOCATION_STR)
                {
                    if(modsigitor->second.size() == sizeof(gaeacomm::LocationInformationBase))
                    {
                        memcpy(&_location, modsigitor->second.c_str(),sizeof(gaeacomm::LocationInformationBase));
                    }
                }
                else if(modsigitor->first == THREAT_STATUS_STR)
                {
                    threatstatusstr = QString::fromStdString(modsigitor->second);
                }
                else if(modsigitor->first.startsWith(COGNITIVE_PLUGIN_STR))
                {
                    QString detect_agent_id_head = QString("%1_").arg(COGNITIVE_PLUGIN_STR);
                    QString plugin = modsigitor->first.mid(detect_agent_id_head.size(), modsigitor->first.size() - detect_agent_id_head.size());
                    QJsonObject detect_assesse_item = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(modsigitor->second));
                    detect_assesse_item.insert("plugin",plugin);
                    detect_assesses.push_back(detect_assesse_item);
                }
                else if(modsigitor->first.startsWith(AGENTDETECT_STR))
                {
                    QString detect_agent_id_head = QString("%1_").arg(AGENTDETECT_STR);
                    QString detect_agent_id = modsigitor->first.mid(detect_agent_id_head.size(), modsigitor->first.size() - detect_agent_id_head.size());
                    QJsonObject detect_agent_item;
                    detect_agent_item.insert("detect_agent_id",detect_agent_id);
                    detect_agent_item.insert("bvalid",modsigitor->second == VAL_VALID ? true : false);
                    detect_agents.push_back(detect_agent_item);
                }
                else if(modsigitor->first == VALID_STR)
                {
                    bvalid = modsigitor->second == VAL_VALID ? true : false;
                }
                else
                {
                    if(!modsigitor->first.startsWith(PLACEHOLDER_STR))
                    {
                        handleagentids.push_back(modsigitor->first);
                    }
                }
            }
        }

        QJsonObject handleInfo;
        handleInfo.insert("handleId",handleId);
        handleInfo.insert("targetId",targetId);
        handleInfo.insert("handleagentids",handleagentids);
        handleInfo.insert("detect_agents",detect_agents);
        handleInfo.insert("detect_assesses",detect_assesses);
        handleInfo.insert("bvalid",bvalid);
        ///////////////////////////////////////////////////////////////////////////
        std::string agent_bid_pattern_str;
        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(targetId.toULongLong()).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
        {
            auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
            handleInfo.insert("iffcode",patternAgentsitemobj.value("iffcode"));
            handleInfo.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
        }

        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(QString::fromStdString(sensor_fusion_unit_id).toULongLong()));
        if(biffcode.has_value())
        {
            handleInfo.insert("biffcode",QString::fromStdString(biffcode.value()));
        }



        handleInfo.insert("threatstatus",threatstatusstr);
        handleInfo.insert("rt_target_lon_",_location.rt_target_lon_);
        handleInfo.insert("rt_target_lat_",_location.rt_target_lat_);
        handleInfo.insert("rt_target_hgt_",_location.rt_target_hgt_);
        handleInfo.insert("rt_target_ref_",_location.rt_target_ref_);
        handleInfo.insert("rt_target_sim_timestamp",_location.rt_target_sim_timestamp);
        handleInfo.insert("speed",_location.speed);
        handleInfo.insert("roll",_location.roll);
        handleInfo.insert("pitch",_location.pitch);
        handleInfo.insert("azimuth",_location.azimuth);

        ///////////////////////////////////////////////////////////////////////////
        handleInfos.push_back(handleInfo);
    }
#endif

    QJsonObject resultObj;
    resultObj.insert("handleInfos",handleInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<handleInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<handleInfosDto>>(str);
    return result;
}

oatpp::Object<handleInfosDto> AgentService::inputHandleAgentQuery(const oatpp::Object<HandleQueryRunningDto> &dto)
{
    //std::cout<<"*************recv query handleInfos"<<std::endl;

    QJsonArray handleInfos;

#ifdef USING_TRANS_BY_ECAL

    std::vector<TARGETHANDING_KEY > querytargethandingids;
    querytargethandingids.reserve(dto->handlesId->size());
    auto itor = dto->handlesId->begin();
    while(itor != dto->handlesId->end())
    {
        auto itor_val = *itor;
        QString handleId = QString::fromStdString(itor_val->handleId);
        QString targetIndex = QString::fromStdString(itor_val->targetId);
        querytargethandingids.push_back(TARGETHANDING_KEY{targetIndex.toULongLong(), handleId.toULongLong()});
        itor++;
    }

    handleInfos = getHandleInfos(querytargethandingids);
#else

    auto itor = dto->handlesId->begin();
    while(itor != dto->handlesId->end())
    {
        auto itor_val = *itor;
        QString handleId = QString::fromStdString(itor_val->handleId);
        QString targetId = QString::fromStdString(itor_val->targetId);

        auto _hash_handling_agnt_ids_hash_key =  gaeacomm::ConnectionRedis::get_tgtfsn_id_key(targetId.toULongLong(), handleId.toULongLong());

        QJsonArray handleagentids;
        std::unordered_map<QString,std::string> handleIds_hashmap_val;
        RedisManager::getInstance().get_hash_map(_hash_handling_agnt_ids_hash_key.toStdString(), handleIds_hashmap_val);
        std::string sensor_fusion_unit_id;
        QString threatstatusstr = "unknown";
        gaeacomm::LocationInformationBase _location;
        bool bvalid = false;
        QJsonArray detect_agents;
        QJsonArray detect_assesses;
        for(auto modsigitor = handleIds_hashmap_val.begin(); modsigitor != handleIds_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->first.isEmpty())
            {
                if( modsigitor->first == PLACEHOLDER_STR)
                {
                    sensor_fusion_unit_id = modsigitor->second;
                }
                else if(modsigitor->first == LOCATION_STR)
                {
                    if(modsigitor->second.size() == sizeof(gaeacomm::LocationInformationBase))
                    {
                        memcpy(&_location, modsigitor->second.c_str(),sizeof(gaeacomm::LocationInformationBase));
                    }
                }
                else if(modsigitor->first == THREAT_STATUS_STR)
                {
                    threatstatusstr = QString::fromStdString(modsigitor->second);
                }
                else if(modsigitor->first.startsWith(COGNITIVE_PLUGIN_STR))
                {
                    QString detect_agent_id_head = QString("%1_").arg(COGNITIVE_PLUGIN_STR);
                    QString plugin = modsigitor->first.mid(detect_agent_id_head.size(), modsigitor->first.size() - detect_agent_id_head.size());
                    QJsonObject detect_assesse_item = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(modsigitor->second));
                    detect_assesse_item.insert("plugin",plugin);
                    detect_assesses.push_back(detect_assesse_item);
                }
                else if(modsigitor->first.startsWith(AGENTDETECT_STR))
                {
                    QString detect_agent_id_head = QString("%1_").arg(AGENTDETECT_STR);
                    QString detect_agent_id = modsigitor->first.mid(detect_agent_id_head.size(), modsigitor->first.size() - detect_agent_id_head.size());
                    QJsonObject detect_agent_item;
                    detect_agent_item.insert("detect_agent_id",detect_agent_id);
                    detect_agent_item.insert("bvalid",modsigitor->second == VAL_VALID ? true : false);
                    detect_agents.push_back(detect_agent_item);
                }
                else if(modsigitor->first == VALID_STR)
                {
                    bvalid = modsigitor->second == VAL_VALID ? true : false;
                }
                else
                {
                    if(!modsigitor->first.startsWith(PLACEHOLDER_STR))
                    {
                        handleagentids.push_back(modsigitor->first);
                    }
                }
            }
        }

        QJsonObject handleInfo;
        handleInfo.insert("handleId",handleId);
        handleInfo.insert("targetId",targetId);
        handleInfo.insert("handleagentids",handleagentids);
        handleInfo.insert("detect_agents",detect_agents);
        handleInfo.insert("detect_assesses",detect_assesses);
        handleInfo.insert("bvalid",bvalid);
        ///////////////////////////////////////////////////////////////////////////
        std::string agent_bid_pattern_str;
        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(targetId.toULongLong()).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
        {
            auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
            handleInfo.insert("iffcode",patternAgentsitemobj.value("iffcode"));
            handleInfo.insert("clusterCodes",patternAgentsitemobj.value("clusterCodes"));
        }

        std::optional<std::string> biffcode = gaeacomm::ConnectionRedis::get_fusion_id_iffcode(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(QString::fromStdString(sensor_fusion_unit_id).toULongLong()));
        if(biffcode.has_value())
        {
            handleInfo.insert("biffcode",QString::fromStdString(biffcode.value()));
        }

        handleInfo.insert("threatstatus",threatstatusstr);
        handleInfo.insert("rt_target_lon_",_location.rt_target_lon_);
        handleInfo.insert("rt_target_lat_",_location.rt_target_lat_);
        handleInfo.insert("rt_target_hgt_",_location.rt_target_hgt_);
        handleInfo.insert("rt_target_ref_",_location.rt_target_ref_);
        handleInfo.insert("rt_target_sim_timestamp",_location.rt_target_sim_timestamp);
        handleInfo.insert("speed",_location.speed);
        handleInfo.insert("roll",_location.roll);
        handleInfo.insert("pitch",_location.pitch);
        handleInfo.insert("azimuth",_location.azimuth);

        ///////////////////////////////////////////////////////////////////////////
        handleInfos.push_back(handleInfo);
        itor++;
    }
#endif


    QJsonObject resultObj;
    resultObj.insert("handleInfos",handleInfos);

    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<handleInfosDto> result = m_jsonmapper->readFromString<oatpp::Object<handleInfosDto>>(str);
    return result;
}

oatpp::Object<TargetModsigHandleAgentsReturnDto> AgentService::inputTargetModsigHandleAgents(const oatpp::Object<TargetModsigHandleAgentsDto> &dto)
{
    //std::cout<<"*************recv setting target modsig handleagents"<<std::endl;
    auto TargetModsigHandleAgentsReturndto = TargetModsigHandleAgentsReturnDto::createShared();


    TargetModsigHandleAgentsReturndto->TargetModsigHandleAgents = oatpp::Vector<oatpp::Object<TargetModsigHandleAgentItemReturnDto>>::createShared();

    QJsonArray handleInfos;

#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().reset_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
#endif
    auto itor = dto->TargetModsigHandleAgents->begin();
    while(itor != dto->TargetModsigHandleAgents->end())
    {
        auto itor_val = *itor;
        QString targetstr_val = QString::fromStdString(itor_val->targetId);
        QString modsigIdstr_val = QString::fromStdString(itor_val->modsigId);

        auto TargetModsigHandleAgentItemReturndto = TargetModsigHandleAgentItemReturnDto::createShared();
        TargetModsigHandleAgentItemReturndto->targetId = itor_val->targetId;
        TargetModsigHandleAgentItemReturndto->modsigId = itor_val->modsigId;

        std::vector<quint64> handling_agent_ids;
        handling_agent_ids.reserve(itor_val->handleagentsId->size());
        auto itor2 = itor_val->handleagentsId->begin();
        while(itor2 != itor_val->handleagentsId->end())
        {
            auto itor2_val = *itor2;
            QString handlestr_val = QString::fromStdString(itor2_val);
            handling_agent_ids.push_back(handlestr_val.toULongLong());
            itor2++;
        }

#ifdef USING_TRANS_BY_ECAL
        std::vector<uint64_t> querytargetindx;
        querytargetindx.push_back(targetstr_val.toULongLong());
        std::vector<uint64_t> querymodsig;
        querymodsig.push_back(modsigIdstr_val.toULongLong());

        auto targetInformations = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetInformations(true, querytargetindx, querymodsig);

        if(targetInformations.empty())
        {
            TargetModsigHandleAgentItemReturndto->status = false;
        }
        else
        {
            auto targetInformations_itor = targetInformations.cbegin();
            while(targetInformations_itor != targetInformations.cend())
            {
                auto targeindex = targetInformations_itor->first;
                auto &_modsig_targetinfos = targetInformations_itor->second;

                QJsonArray targetmodsighandles;
                for(auto modsigitor = _modsig_targetinfos.cbegin(); modsigitor != _modsig_targetinfos.cend(); modsigitor++)
                {
                    auto modsigid = modsigitor->first;
                    const gaeacomm::TargetInformationBase &sc = modsigitor->second;

                    std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
                    handling_agent_locations.push_back(gaeacomm::LocationInformationBase());
                    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(sc.target_index_,
                                                                                                                sc.handling_agnt_ids_hash_key,
                                                                                                                handling_agent_ids,
                                                                                                                handling_agent_locations);
                    TargetModsigHandleAgentItemReturndto->status = true;
                }
                targetInformations_itor++;
            }
        }
#else

        QString targetstr = gaeacomm::ConnectionGraph::get_target_hashkey_head()+targetstr_val;
        QString modsigIdstr = gaeacomm::ConnectionGraph::get_target_hash_field_modsig_head()+modsigIdstr_val;

        std::string _val;
        QString handlestr_val;
        auto matchtargetId_str = RedisManager::getInstance().get_all_match_key(targetstr.toStdString());
        QJsonArray targetmodsighandles;
        for(auto target_hash_key : matchtargetId_str)
        {
            if(RedisManager::getInstance().get_hash(target_hash_key, modsigIdstr.toStdString(), _val))
            {
                if(_val.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, _val.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    handlestr_val = QString::number(sc.handling_agnt_ids_hash_key);
                }
                auto _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(targetstr_val.toULongLong(), handlestr_val.toULongLong());

                TargetModsigHandleAgentItemReturndto->status  = gaeacomm::ConnectionGraph::update_handing_agents(_hash_handling_agnt_ids_hash_key, handling_agent_ids);
            }
            else
            {
                TargetModsigHandleAgentItemReturndto->status = false;
            }
        }
#endif

        TargetModsigHandleAgentsReturndto->TargetModsigHandleAgents->push_back(TargetModsigHandleAgentItemReturndto);
        itor++;
    }
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
#endif


    return TargetModsigHandleAgentsReturndto;
}

oatpp::Object<HandleAgentsReturnDto> AgentService::inputHandleAgents(const oatpp::Object<HandleAgentsDto> &dto)
{
    //std::cout<<"*************recv setting handleagents"<<std::endl;
    auto handleAgentsReturndto = HandleAgentsReturnDto::createShared();
    handleAgentsReturndto->handleagentids = oatpp::Vector<oatpp::Object<HandleAgentsItemReturnDto>>::createShared();
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().reset_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
#endif
    QJsonArray handleInfos;

    auto itor = dto->handleagentids->begin();
    while(itor != dto->handleagentids->end())
    {
        auto itor_val = *itor;
        QString handleId = QString::fromStdString(itor_val->handleId);
        QString targetIndex = QString::fromStdString(itor_val->targetId);


        auto handleAgentsItemReturndto = HandleAgentsItemReturnDto::createShared();
        handleAgentsItemReturndto->handleId = handleId.toStdString();
        handleAgentsItemReturndto->targetId = targetIndex.toStdString();

        std::vector<quint64> handling_agent_ids;
        handling_agent_ids.reserve(itor_val->handleagentsId->size());
        auto itor2 = itor_val->handleagentsId->begin();
        while(itor2 != itor_val->handleagentsId->end())
        {
            auto itor2_val = *itor2;
            QString handlestr_val = QString::fromStdString(itor2_val);
            handling_agent_ids.push_back(handlestr_val.toULongLong());
            itor2++;
        }
        std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
        handling_agent_locations.push_back(gaeacomm::LocationInformationBase());
#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetIndex.toULongLong(), handleId.toULongLong(), handling_agent_ids,handling_agent_locations);
        handleAgentsItemReturndto->status  = true;
#else
        auto _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(targetIndex.toULongLong(), handleId.toULongLong());

        handleAgentsItemReturndto->status  = gaeacomm::ConnectionGraph::update_handing_agents(_hash_handling_agnt_ids_hash_key, handling_agent_ids);
#endif
        handleAgentsReturndto->handleagentids->push_back(handleAgentsItemReturndto);
        itor++;
    }
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
#endif
    return handleAgentsReturndto;
}

oatpp::Object<HandleAgentsReturnDto> AgentService::clearHandleAgents(const oatpp::Object<ClearHandleAgentsDto> &dto)
{
    //std::cout<<"*************recv clear handleagents"<<std::endl;
    auto handleAgentsReturndto = HandleAgentsReturnDto::createShared();
    handleAgentsReturndto->handleagentids = oatpp::Vector<oatpp::Object<HandleAgentsItemReturnDto>>::createShared();
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().reset_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
#endif
    QJsonArray handleInfos;

    auto itor = dto->handleIds->begin();
    while(itor != dto->handleIds->end())
    {
        auto itor_val = *itor;
        QString handleId = QString::fromStdString(itor_val->handleId);
        QString targetIndex = QString::fromStdString(itor_val->targetId);


        auto handleAgentsItemReturndto = HandleAgentsItemReturnDto::createShared();
        handleAgentsItemReturndto->handleId = handleId.toStdString();
        handleAgentsItemReturndto->targetId = targetIndex.toStdString();


#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetIndex.toULongLong(), handleId.toULongLong(), std::vector<quint64> (), std::vector<gaeacomm::LocationInformationBase> ());
        handleAgentsItemReturndto->status  = true;
#else
        auto _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(targetIndex.toULongLong(), handleId.toULongLong());
        handleAgentsItemReturndto->status  = gaeacomm::ConnectionGraph::update_handing_agents(_hash_handling_agnt_ids_hash_key, std::vector<quint64> ());
#endif

        handleAgentsReturndto->handleagentids->push_back(handleAgentsItemReturndto);
        itor++;
    }
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH);
#endif
    return handleAgentsReturndto;
}

oatpp::Object<simulationCtrlReturnDto> AgentService::inputSimulationCtrl(const oatpp::Object<simulationCtrlDto>& dto)
{
    auto _simulationCtrlReturnDto= simulationCtrlReturnDto::createShared();
    _simulationCtrlReturnDto->ctrltype = dto->ctrltype;
    _simulationCtrlReturnDto->ctrlparam = dto->ctrlparam;
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
#if 0
    m_httpreceive_callback(E_DATA_TYPE_SIM_CTRL, jsonobj);

    if(jsonobj.contains("ctrltype") && jsonobj.contains("ctrlparam") && jsonobj.value("ctrltype").isString() && jsonobj.value("ctrlparam").isString())
    {
        auto ctrltype = jsonobj.value("ctrltype").toString();
        auto param = jsonobj.value("ctrlparam").toString();
        if(ctrltype == "prgctrl")
        {
            double speed = param.toDouble();
            if(speed >= MIN_SPEED_FREQ && speed <= MAX_SPEED_FREQ)
            {
                _simulationCtrlReturnDto->ctrlparam_status = "ok";
            }
            else
            {
                _simulationCtrlReturnDto->ctrlparam_status = QString("failed over range %1 - %2").arg(MIN_SPEED_FREQ).arg(MAX_SPEED_FREQ).toStdString();
            }
        }
    }
#else
    if(jsonobj.contains("ctrltype") && jsonobj.contains("ctrlparam") && jsonobj.value("ctrltype").isString() && jsonobj.value("ctrlparam").isString())
    {
        auto ctrltype = jsonobj.value("ctrltype").toString();
        auto ctrlparam = jsonobj.value("ctrlparam").toString();
        QString simid;
        if(jsonobj.contains("simid") && jsonobj.value("simid").isString())
        {
            simid = jsonobj.value("simid").toString();
        }
        if(ctrltype == "prgctrl")
        {
            double speed = ctrlparam.toDouble();
            if(speed < MIN_SPEED_FREQ || speed > MAX_SPEED_FREQ)
            {
                _simulationCtrlReturnDto->ctrlparam_status = QString("failed over range %1 - %2").arg(MIN_SPEED_FREQ).arg(MAX_SPEED_FREQ).toStdString();
                return _simulationCtrlReturnDto;
            }
        }
        geactorhubmanager::GaeactorHubManager::getInstance().enqueue_runtime_ctrl(jsonobj);
        _simulationCtrlReturnDto->ctrlparam_status = "accepted";
    }
#endif
    return _simulationCtrlReturnDto;
}

oatpp::Object<simulationCtrlReturnDto> AgentService::outputSimulationCtrl()
{
    auto _simulationCtrlReturnDto= simulationCtrlReturnDto::createShared();
    _simulationCtrlReturnDto->ctrltype = "processctrl";
    //    _simulationCtrlReturnDto->ctrltype = dto->ctrltype;
    //    _simulationCtrlReturnDto->ctrlparam = dto->ctrlparam;
    _simulationCtrlReturnDto->ctrlparam = geactorhubmanager::GaeactorHubManager::getInstance().ctrlparam().toStdString();
    return _simulationCtrlReturnDto;
}

oatpp::Object<simulationCtrlReturnDto> AgentService::outputSimulationProcessCtrl()
{
    auto _simulationCtrlReturnDto= simulationCtrlReturnDto::createShared();
    _simulationCtrlReturnDto->ctrltype = "prgctrl";
    _simulationCtrlReturnDto->ctrlparam = QString::number(geactorhubmanager::GaeactorHubManager::getInstance().speed()).toStdString();
    return _simulationCtrlReturnDto;
}

oatpp::Object<simulationCtrlReturnDto> AgentService::outputSimulationStepCtrl()
{
    auto _simulationCtrlReturnDto= simulationCtrlReturnDto::createShared();
    _simulationCtrlReturnDto->ctrltype = "stepintervalctrl";
    _simulationCtrlReturnDto->ctrlparam = QString::number(geactorhubmanager::GaeactorHubManager::getInstance().stepinterval()).toStdString();
    return _simulationCtrlReturnDto;
}

oatpp::Object<Agent_axns_return_Dto> AgentService::inputCheckActionScript(const oatpp::Object<Agent_axns_Dto> &dto)
{
    auto _Agent_axns_return_Dto = Agent_axns_return_Dto::createShared();
    _Agent_axns_return_Dto->script = dto;

    _Agent_axns_return_Dto->errors = oatpp::Vector<oatpp::String>::createShared();

    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject scriptjsobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

    QStringList errors;
    bool bresult = geactorhubmanager::GaeactorHubManager::getInstance().___prepare_axns___(scriptjsobj, errors);
    _Agent_axns_return_Dto->checkstatus = bresult;
    if(!bresult)
    {
        for(auto item : errors)
        {
            _Agent_axns_return_Dto->errors->push_back(item.toStdString());
        }
    }
    else
    {
        _Agent_axns_return_Dto->errors->push_back("no errors");
    }
    return _Agent_axns_return_Dto;
}

oatpp::Object<Agent_oodas_return_Dto> AgentService::inputCheckOODAScript(const oatpp::Object<Agent_oodas_Dto> &dto)
{
    auto _Agent_oodas_return_Dto = Agent_oodas_return_Dto::createShared();
    _Agent_oodas_return_Dto->script = dto;

    _Agent_oodas_return_Dto->errors = oatpp::Vector<oatpp::String>::createShared();

    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject scriptjsobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));

    QStringList errors;
    bool bresult = geactorhubmanager::GaeactorHubManager::getInstance().___prepare_oodas___(scriptjsobj, errors);
    _Agent_oodas_return_Dto->checkstatus = bresult;
    if(!bresult)
    {
        for(auto item : errors)
        {
            _Agent_oodas_return_Dto->errors->push_back(item.toStdString());
        }
    }
    else
    {
        _Agent_oodas_return_Dto->errors->push_back("no errors");
    }
    return _Agent_oodas_return_Dto;
}

oatpp::Object<GeoJson_Return_Dto> AgentService::inputCheckRoutePath(const oatpp::Object<GeoJson_linestring_Dto> &dto)
{
    auto _GeoJson_Return_Dto = GeoJson_Return_Dto::createShared();
    _GeoJson_Return_Dto->routes = dto;

    /////////////////////////////////////////////////////////////////////////////////////////////////////////

    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject linegeojson  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    /////////////////////////////////////////////////////////////////////////////////////////////////////////

    struct tagLineInfo{
        int32_t id;
        std::vector<LatLng> _line_latlngs;
        std::vector<double> _line_heights;
    };
    std::unordered_map<EVENT_KEY_TYPE, tagLineInfo> _lines;
    auto resolution  = linegeojson.value("resolution").toInt();

    {

        auto deal_line = [&](const TYPE_ULID& agentid,const TYPE_ULID& routeid, const std::vector<LatLng> & _line,std::vector<double> _heights,const double& heightlimitup, const double& heightlimitdown)
        {
            FLOAT64 hgt_start = 0.0;
            FLOAT64 hgt_end = 0.0;

            HEXIDX_HGT_ARRAY  _hexidxs;
            for(int j = 0; j < _line.size()-1; j++)
            {
                std::vector<LatLng> _line_section;
                _line_section.push_back(_line.at(j));
                _line_section.push_back(_line.at(j + 1));
                hgt_start = _heights.at(j);
                hgt_end = _heights.at(j+1);
                FLOAT64 hgt_diff = hgt_end-hgt_start;

                HEXIDX_ARRAY hexidxslist;
                LocationHelper::getPathIndex(hexidxslist, _line_section, resolution);
                if(hexidxslist.size() > 0)
                {
                    int index = _hexidxs.size();
                    _hexidxs.resize(index + hexidxslist.size());
                    //计算距离函数
                    auto calc_dist=[](const double &lat1, const double &lon1, const double &lat2, const double &lon2)->double{
                        double radLat1 = (lat1)* M_PI / 180.0;
                        double radLat2 = (lat2)* M_PI / 180.0;
                        double a = radLat1 - radLat2;
                        double b = (lon1)* M_PI / 180.0 - (lon2)* M_PI / 180.0;
                        double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
                        s = s * (6371007.180918475L);
                        s = round(s * 10000) / 10000;
                        return s;
                    };

                    double distance = calc_dist(_line_section.at(0).lat, _line_section.at(0).lng, _line_section.at(1).lat, _line_section.at(1).lng);
#if 0

                    FLOAT64 hgt_sec = hgt_diff / hexidxslist.size();

                    int intervals = hexidxslist.size();
                    // 计算方位角函数
                    auto calculateBearing=[](double lat1, double lon1, double lat2, double lon2)->double{
                        double phi1 = (lat1)* M_PI / 180.0;
                        double phi2 = (lat2)* M_PI / 180.0;
                        double lambda1 = (lon1)* M_PI / 180.0;
                        double lambda2 = (lon2)* M_PI / 180.0;

                        double deltaLambda = lambda2 - lambda1;

                        // 使用 atan2 计算反正切，并将结果转换为角度
                        double y = sin(deltaLambda) * cos(phi2);
                        double x = cos(phi1) * sin(phi2) - sin(phi1) * cos(phi2) * cos(deltaLambda);
                        double bearing = atan2(y, x);

                        // 将弧度转换为角度
                        bearing = bearing * 180.0 / M_PI;

                        // 将角度转换为0到360度的范围
                        if (bearing < 0) {
                            bearing += 360.0;
                        }

                        return bearing;
                    };


//                    double yaw = calculateBearing(_line_section.at(0).lat, _line_section.at(0).lng, _line_section.at(1).lat, _line_section.at(1).lng);
                    // 计算新的经纬度
                    auto calculateNewCoordinates=[&](double lat, double lon, double course, double distance)->LatLng {
                        double radLat = LocationHelper::degreeToRadian(lat);
                        double radLon = LocationHelper::degreeToRadian(lon);
                        double radCourse = LocationHelper::degreeToRadian(course);

                        double radDistance = distance / 6371000; // 地球半径，米

                        double newLat = asin(sin(radLat) * cos(radDistance) + cos(radLat) * sin(radDistance) * cos(radCourse));
                        double newLon = radLon + atan2(sin(radDistance) * sin(radCourse) * cos(radLat), cos(radDistance) - sin(radLat) * sin(newLat));

                        return LatLng{LocationHelper::radianToDegree(newLat),LocationHelper::radianToDegree(newLon)};
                    };

                    // 计算在两个时间点之间需要插值的次数
                    intervals = (std::min)(intervals,300);
                    std::vector<std::tuple<LatLng,double>> m_ptlist;
                    m_ptlist.resize(intervals);
                    double distance_interval = distance/intervals;
                    for (int i = 0; i < intervals; ++i)
                    {
                        // 计算新的经纬度
                        LatLng newCoords = calculateNewCoordinates(_line_section.at(0).lat, _line_section.at(0).lng, yaw, distance_interval * i);
                        FLOAT64 hgt_ = hgt_start + hgt_sec * i;
                        m_ptlist[i] = std::make_tuple(std::move(newCoords), std::move(hgt_));
                    }

                    for(int j = 0;j <hexidxslist.size();j++)
                    {
                        H3INDEX _h3Index = hexidxslist[j];
                        LatLng ret;
                        LocationHelper::doCell(ret, _h3Index);

                        LatLng location;
                        location.lng = LocationHelper::radianToDegree(ret.lng);
                        location.lat = LocationHelper::radianToDegree(ret.lat);
                        FLOAT64 hgt_ = 0;
                        double dis_max = 99999999999999999.0;
                        for (int i = 0; i < intervals; ++i)
                        {
                            double distance = calc_dist(location.lat, location.lng, std::get<0>(m_ptlist[i]).lat, std::get<0>(m_ptlist[i]).lng);
                            if(distance < dis_max)
                            {
                                dis_max = distance;
                                hgt_ = std::get<1>(m_ptlist[i]);
                            }
                        }
                        _hexidxs[index+j].PARAM_seq_hexidx_element = _h3Index;
                        _hexidxs[index+j].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgt0 = (hgt_-heightlimitdown)*1000.0f;
                        _hexidxs[index+j].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgtn = (hgt_+heightlimitup)*1000.0f;
                    }
#else
                    for(int j = 0;j <hexidxslist.size();j++)
                    {
                        H3INDEX _h3Index = hexidxslist[j];
                        LatLng ret;
                        LocationHelper::doCell(ret, _h3Index);

                        LatLng location;
                        location.lng = LocationHelper::radianToDegree(ret.lng);
                        location.lat = LocationHelper::radianToDegree(ret.lat);

                        double cur_distance = calc_dist(location.lat, location.lng, _line_section.at(0).lat, _line_section.at(0).lng);
                        FLOAT64 hgt_ = hgt_start + hgt_diff * (cur_distance / distance);
                        _hexidxs[index+j].PARAM_seq_hexidx_element = _h3Index;
                        _hexidxs[index+j].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgt0 = (hgt_-heightlimitdown)*1000.0f;
                        _hexidxs[index+j].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgtn = (hgt_+heightlimitup)*1000.0f;
                    }

#endif
                }
            }
            IDENTIFI_EVENT_INFO eventinfo;
            gaeactorenvironment::GaeactorProcessorInterface::getInstance().update_hexindex_sensor(agentid, routeid, _hexidxs, transdata_sensorposinfo(), POLYGON_LIST(), eventinfo);
        };
        /////////////////////////////////////////////////////////////////////////////////////////////////////////
        auto linefeatures  = linegeojson.value("features").toArray();
        if(!linefeatures.isEmpty())
        {
            for(auto featuresitem :linefeatures)
            {
                auto featuresitemobj = featuresitem.toObject();
                auto geometry = featuresitemobj.value("geometry").toObject();
                auto properties = featuresitemobj.value("properties").toObject();
                auto heightlimitup = properties.value("heightlimitup").toDouble();
                auto heightlimitdown = properties.value("heightlimitdown").toDouble();
                auto coordinates = geometry.value("coordinates").toArray();

                auto agentrouteid = properties.value("agentrouteid").toObject();
                auto agentid = agentrouteid.value("agentid").toString().toULongLong();
                auto routeid = agentrouteid.value("routeid").toInt();
                EVENT_KEY_TYPE key = EVENT_KEY_TYPE{agentid, 0, (TYPE_ULID)routeid};
                if(_lines.find(key) == _lines.end())
                {
                    _lines.insert(std::make_pair(key, tagLineInfo()));
                }
                tagLineInfo & _tagLineInfo = _lines.at(key);
                if(!coordinates.isEmpty())
                {
                    _tagLineInfo._line_latlngs.reserve(coordinates.size());
                    _tagLineInfo._line_heights.reserve(coordinates.size());
                    for(int index = 0; index < coordinates.size(); index++)
                    {
                        auto pt = coordinates.at(index).toArray();
                        if(pt.size() == 2)
                        {
                            _tagLineInfo._line_latlngs.push_back(LatLng{pt[1].toDouble(), pt[0].toDouble()});
                            _tagLineInfo._line_heights.push_back(0);
                        }
                        else if(pt.size() == 3)
                        {
                            _tagLineInfo._line_latlngs.push_back(LatLng{pt[1].toDouble(), pt[0].toDouble()});
                            _tagLineInfo._line_heights.push_back(std::move(pt[2].toDouble()));
                        }
                    }
                }

                deal_line(agentid,routeid, _tagLineInfo._line_latlngs,_tagLineInfo._line_heights,heightlimitup,heightlimitdown);
            }
        }
    }
    /////////////////////////////////////////////////////////////////////////////////////////////////////////
    auto generateRandomNumber=[]()->int {
        // 创建随机数生成器
        std::random_device rd;
        std::mt19937 gen(rd());

        // 创建一个在0到255之间的均匀分布
        std::uniform_int_distribution<> dis(0, 255);

        // 生成随机数
        return dis(gen);
    };
    /////////////////////////////////////////////////////////////////////////////////////////////////////////


    _GeoJson_Return_Dto->points = GeoJson_point_Dto::createShared();
    _GeoJson_Return_Dto->points->type = "FeatureCollection";
    _GeoJson_Return_Dto->points->resolution = resolution;

    _GeoJson_Return_Dto->points->features = oatpp::Vector<oatpp::Object<GeoJson_features_point_Dto>>::createShared();

    auto buggrt = gaeactorenvironment::GaeactorProcessorInterface::getInstance().getCellbuffersInfo();

    int point_id = 0;
    auto itor3 = buggrt.begin();
    while (itor3 != buggrt.end())
    {

        auto hexinfo = itor3->second;
//        auto hexinfo = *itor3;

        H3INDEX _h3Index = std::get<0>(hexinfo);
        bool _bValid = std::get<1>(hexinfo);
        uint32_t _eHexidexStatus = std::get<2>(hexinfo);
        auto sensorlists = std::get<3>(hexinfo);
        auto entitylists = std::get<4>(hexinfo);
        if (_bValid && _eHexidexStatus == 2)
        {
            if (sensorlists.size() > 1)
            {
                /////////////////////////////////////////////////////////////////////
                struct tagSensorConflictInfo{
                    std::tuple<TYPE_ULID,TYPE_ULID> m_sensorid;
                    std::vector<std::tuple<TYPE_ULID,TYPE_ULID>> m_sensorlist;
                    transdata_param_seq_hexidx_hgt m_hgtrange;
                };
                std::vector<tagSensorConflictInfo> _tagSensorConflictInfos;
                _tagSensorConflictInfos.reserve(sensorlists.size());
                for(int j = 0; j < sensorlists.size(); j++)
                {
                    const TYPE_ULID& agentid = std::get<0>(sensorlists.at(j));
                    const TYPE_ULID& sensingmediaid = std::get<1>(sensorlists.at(j));
                    const transdata_param_seq_hexidx_hgt& hgt = std::get<2>(sensorlists.at(j));

                    tagSensorConflictInfo _tagSensorConflictInfo;
                    _tagSensorConflictInfo.m_sensorid = std::make_tuple(agentid, sensingmediaid);
                    _tagSensorConflictInfo.m_sensorlist.push_back(std::make_tuple(agentid, sensingmediaid));
                    _tagSensorConflictInfo.m_hgtrange = hgt;

                    for(int m = 0; m < _tagSensorConflictInfos.size(); m++)
                    {
                        const std::tuple<TYPE_ULID,TYPE_ULID>& exist_sensorid = _tagSensorConflictInfos.at(m).m_sensorid;
                        std::vector<std::tuple<TYPE_ULID,TYPE_ULID>> &exist_sensorlist = _tagSensorConflictInfos.at(m).m_sensorlist;
                        const transdata_param_seq_hexidx_hgt& exist_hgt = _tagSensorConflictInfos.at(m).m_hgtrange;
                        if(!((hgt.PARAM_seq_hexidx_hgt0 < exist_hgt.PARAM_seq_hexidx_hgt0 && hgt.PARAM_seq_hexidx_hgtn < exist_hgt.PARAM_seq_hexidx_hgt0) ||
                              (hgt.PARAM_seq_hexidx_hgt0 > exist_hgt.PARAM_seq_hexidx_hgtn && hgt.PARAM_seq_hexidx_hgtn > exist_hgt.PARAM_seq_hexidx_hgtn)))
                        {
                            /////////////////////////////////////////////////////////////////////
                            exist_sensorlist.push_back(_tagSensorConflictInfo.m_sensorid);
                            _tagSensorConflictInfo.m_sensorlist.push_back(exist_sensorid);
                            /////////////////////////////////////////////////////////////////////
                        }
                    }
                    _tagSensorConflictInfos.push_back(std::move(_tagSensorConflictInfo));
                }

                /////////////////////////////////////////////////////////////////////
                for(int j = 0; j < _tagSensorConflictInfos.size(); j++)
                {
                    const std::tuple<TYPE_ULID,TYPE_ULID>& exist_sensorid = _tagSensorConflictInfos.at(j).m_sensorid;
                    std::vector<std::tuple<TYPE_ULID,TYPE_ULID>> &exist_sensorlist = _tagSensorConflictInfos.at(j).m_sensorlist;
                    const transdata_param_seq_hexidx_hgt& hgt = _tagSensorConflictInfos.at(j).m_hgtrange;
                    if(exist_sensorlist.size() > 1)
                    {
                        auto pointfeature = GeoJson_features_point_Dto::createShared();
                        pointfeature->type = "Feature";

                        ///////////////////////////////////////////////////////
                        pointfeature->properties = GeoJson_point_properties_Dto::createShared();
                        point_id++;
                        pointfeature->properties->pointid = point_id;

                        QString hexColor = QString("#%1%2%3")
                                               .arg(generateRandomNumber(), 2, 16, QLatin1Char('0'))
                                               .arg(generateRandomNumber(), 2, 16, QLatin1Char('0'))
                                               .arg(generateRandomNumber(), 2, 16, QLatin1Char('0'));
                        pointfeature->properties->color = hexColor.toStdString();
                        pointfeature->properties->height = 0.0;

                        pointfeature->properties->agentrouteids = oatpp::Vector<oatpp::Object<GeoJson_linestring_id_Dto>>::createShared();

                        auto agentrouteid = GeoJson_linestring_id_Dto::createShared();;
                        agentrouteid->agentid = QString::number(std::get<0>(exist_sensorid)).toStdString();
                        agentrouteid->routeid = (int32_t)(std::get<1>(exist_sensorid));
                        pointfeature->properties->agentrouteids->push_back(agentrouteid);

                        LatLng ret;
                        LocationHelper::doCell(ret, _h3Index);

                        LatLng location;
                        location.lng = LocationHelper::radianToDegree(ret.lng);
                        location.lat = LocationHelper::radianToDegree(ret.lat);
                        pointfeature->geometry = GeoJson_geometry_point_Dto::createShared();
                        pointfeature->geometry->type = "Point";
                        pointfeature->geometry->coordinates = oatpp::Vector<oatpp::Float64>::createShared();
                        pointfeature->geometry->coordinates->push_back(location.lng);
                        pointfeature->geometry->coordinates->push_back(location.lat);
                        pointfeature->geometry->coordinates->push_back(hgt.PARAM_seq_hexidx_hgt0 / 1000.0f);
                        pointfeature->geometry->coordinates->push_back(hgt.PARAM_seq_hexidx_hgtn / 1000.0f);
                        _GeoJson_Return_Dto->points->features ->push_back(pointfeature);
                    }
                }
            }
        }
        itor3++;
    }

    /////////////////////////////////////////////////////////////////////////////////////////////////////////
    gaeactorenvironment::GaeactorProcessorInterface::getInstance().reset();
    return _GeoJson_Return_Dto;
}


oatpp::Object<recordCtrlDto> AgentService::inputRecordCtrl(const oatpp::Object<recordCtrlDto>& dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    m_httpreceive_callback(E_DATA_TYPE_RECORD_CTRL, jsonobj);
    return dto;
}
oatpp::Object<simulationCtrlReturnDto> AgentService::inputSimulationReviewCtrl(const oatpp::Object<simulationCtrlDto>& dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    m_httpreceive_callback(E_DATA_TYPE_SIM_REVIEW_CTRL, jsonobj);
    auto _simulationCtrlReturnDto= simulationCtrlReturnDto::createShared();
    _simulationCtrlReturnDto->ctrltype = dto->ctrltype;
    _simulationCtrlReturnDto->ctrlparam = dto->ctrlparam;

    if(jsonobj.contains("ctrltype") && jsonobj.contains("ctrlparam") && jsonobj.value("ctrltype").isString() && jsonobj.value("ctrlparam").isString())
    {
        auto ctrltype = jsonobj.value("ctrltype").toString();
        auto param = jsonobj.value("ctrlparam").toString();
        if(ctrltype == "prgctrl")
        {
            double speed = param.toDouble();
            if(speed >= MIN_SPEED_FREQ && speed <= MAX_SPEED_FREQ)
            {
                _simulationCtrlReturnDto->ctrlparam_status = "ok";
            }
            else
            {
                _simulationCtrlReturnDto->ctrlparam_status = QString("failed over range %1 - %2").arg(MIN_SPEED_FREQ).arg(MAX_SPEED_FREQ).toStdString();
            }
        }
    }
    return _simulationCtrlReturnDto;
}

oatpp::Object<simulationReviewDataDto> AgentService::inputSimulationReviewData(const oatpp::Object<simulationReviewDataDto>& dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    m_httpreceive_callback(E_DATA_TYPE_SIM_REVIEW_DATA, jsonobj);
    return dto;
}

oatpp::Object<simulationReviewReturnDto> AgentService::outputSimulationReview()
{
    auto _simulationReviewReturnDto = simulationReviewReturnDto::createShared();
    _simulationReviewReturnDto->reviewdatas = oatpp::Vector<oatpp::Object<simulationReviewItemDto>>::createShared();

    geactorhubmanager::ReviewManager::getInstance().loadreviews();

    auto itor = geactorhubmanager::ReviewManager::getInstance().reviewdata().begin();
    while (itor != geactorhubmanager::ReviewManager::getInstance().reviewdata().end())
    {
        auto _simulationReviewCtrlDto = simulationReviewItemDto::createShared();

        _simulationReviewCtrlDto->reviewdata = itor->first.toStdString();

        _simulationReviewCtrlDto->size = itor->second.m_size;
        _simulationReviewCtrlDto->date = itor->second.m_date.toStdString();
        _simulationReviewCtrlDto->simid = itor->second.m_simid.toStdString();
        _simulationReviewCtrlDto->simname = itor->second.m_simid_name.toStdString();
        QString titlename_ = itor->second.m_titlename.mid(0, itor->second.m_titlename.lastIndexOf("_"));
        _simulationReviewCtrlDto->titlename = titlename_.toStdString();
        _simulationReviewCtrlDto->iTimeStampStart  = itor->second.m_iTimeStampStart;
        _simulationReviewCtrlDto->iTimeStampEnd  = itor->second.m_iTimeStampEnd;
        _simulationReviewCtrlDto->iValidDataTotalLen = itor->second.m_iValidDataTotalLen;
        _simulationReviewCtrlDto->iFrames = itor->second.m_iFrames;

        QDateTime startTime = QDateTime::fromMSecsSinceEpoch(itor->second.m_iTimeStampStart);
        QDateTime endTime = QDateTime::fromMSecsSinceEpoch(itor->second.m_iTimeStampEnd);
        qint64 msecs = startTime.msecsTo(endTime);


        startTime.setTimeSpec(Qt::UTC);
        endTime.setTimeSpec(Qt::UTC);
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
        QDateTime localstartTime = startTime;
        QDateTime localendTime = endTime;
#else /* UNIX */
        // 获取本地时区
//        //QTimeZone localTimeZone = QTimeZone::systemTimeZone();
//        // 设置时区偏移量为+8:00
//        QTimeZone localTimeZone = QTimeZone("Asia/Shanghai");

//        // 将UTC时间转换为本地时间
//        QDateTime localstartTime = startTime.toTimeZone(localTimeZone);
//        QDateTime localendTime = endTime.toTimeZone(localTimeZone);
        QDateTime localstartTime = startTime.toOffsetFromUtc(8 * 60 * 60);
        QDateTime localendTime = endTime.toOffsetFromUtc(8 * 60 * 60);
#endif
        _simulationReviewCtrlDto->iTimeStampStartStr = localstartTime.toString("yyyy-MM-dd hh:mm:ss").toStdString();
        _simulationReviewCtrlDto->iTimeStampEndStr = localendTime.toString("yyyy-MM-dd hh:mm:ss").toStdString();



        auto formatTimeStr=[](qint64 msecs)->std::string{
            qint64 dd =  msecs / (3600 * 1000 * 24);
            qint64 hh = (msecs - dd * (3600 * 1000 * 24)) / (3600 * 1000);
            qint64 mm = (msecs - hh * (3600 * 1000)) / (60 * 1000);
            qint64 ss = (msecs - hh * (3600 * 1000) - mm * (60 * 1000)) / 1000;
            qint64 ms = (msecs - hh * (3600 * 1000) - mm * (60 * 1000) - ss * 1000) % 1000;
            QString timestr = QString("%1 %2:%3:%4.%5").arg(QString::number(dd), 2, '0').arg(QString::number(hh), 2, '0').arg(QString::number(mm), 2, '0').arg(QString::number(ss), 2, '0').arg(QString::number(ms), 3, '0');
            return timestr.toStdString();
        };
        _simulationReviewCtrlDto->iTimeStampStr = formatTimeStr(msecs);

        _simulationReviewReturnDto->reviewdatas->push_back(_simulationReviewCtrlDto);
        itor++;
    }

    return _simulationReviewReturnDto;
}

oatpp::Object<simulationReviewRangeDto> AgentService::outputSimulationReviewRange()
{
    QJsonObject resultObj = geactorhubmanager::ReviewManager::getInstance().outputSimulationReviewRange();
    oatpp::String str = aos::AosKernelCommon::json_object_to_string(resultObj).toStdString();
    oatpp::Object<simulationReviewRangeDto> result = m_jsonmapper->readFromString<oatpp::Object<simulationReviewRangeDto>>(str);
    return result;
}

oatpp::Object<simulationCtrlReturnDto> AgentService::outputSimulationProcessReviewCtrl()
{
    auto _simulationCtrlReturnDto= simulationCtrlReturnDto::createShared();
    _simulationCtrlReturnDto->ctrltype = "prgctrl";
    _simulationCtrlReturnDto->ctrlparam = QString::number(geactorhubmanager::ReviewManager::getInstance().review_speed()).toStdString();
    return _simulationCtrlReturnDto;
}

oatpp::Object<simulationCtrlReturnDto> AgentService::outputSimulationReviewCtrl()
{
    auto _simulationCtrlReturnDto= simulationCtrlReturnDto::createShared();
    _simulationCtrlReturnDto->ctrltype = "processctrl";
    _simulationCtrlReturnDto->ctrlparam = geactorhubmanager::ReviewManager::getInstance().review_status().toStdString();
    return _simulationCtrlReturnDto;
}

oatpp::Object<simparamDto> AgentService::outputSimReviewParamCtrl()
{
    auto _simparamDto = simparamDto::createShared();
    _simparamDto->step_interval = geactorhubmanager::ReviewManager::getInstance().getReview_step_interval();
    _simparamDto->step_dt = geactorhubmanager::ReviewManager::getInstance().getReview_step_dt();
    _simparamDto->step_freq = geactorhubmanager::ReviewManager::getInstance().getReview_step_freq();
    _simparamDto->step_speed = geactorhubmanager::ReviewManager::getInstance().getReview_step_speed();
    _simparamDto->one_second_sim_step_second = geactorhubmanager::ReviewManager::getInstance().getReview_one_second_sim_step_second();

    _simparamDto->review_speed = geactorhubmanager::ReviewManager::getInstance().getReview_speed();
    _simparamDto->review_status = geactorhubmanager::ReviewManager::getInstance().review_status().toStdString();
    return _simparamDto;
}

oatpp::Object<recordCtrlDto> AgentService::outputRecordCtrl()
{
    auto _recordCtrlDto = recordCtrlDto::createShared();
    _recordCtrlDto->ctrl = SettingsConfig::getInstance().lavic_desktop_cfg().m_recording;
    return _recordCtrlDto;
}



#define DEAL_STATUS(VAL,NAME,INFOTYPE) \
    if(groupstatus & VAL)\
    {\
        _groupStatusReturnDto->moudleready->push_back(NAME); \
    }\
    else\
    {\
        _groupStatusReturnDto->moudleunready->push_back(NAME); \
        std::unordered_map<QString,std::string> _hashmap_val;\
        RedisManager::getInstance().get_hash_map(INFOTYPE, _hashmap_val);\
        bool bReady = true;\
        auto itor = _hashmap_val.begin();\
        while(itor != _hashmap_val.end())\
        {\
            QString val = QString::fromStdString(itor->second); \
            QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val); \
            auto infotype = jsonobj.value("infotype").toString(); \
            auto operatetype = jsonobj.value("operatetype").toBool(); \
            if((infotype == INFOTYPE))\
            {\
                bReady &= operatetype;\
            }\
            itor++;\
        }\
        geactorhubmanager::GaeactorHubManager::getInstance().setGroup_status(VAL,bReady);\
    }

oatpp::Object<groupStatusReturnDto> AgentService::outputGroupStatus()
{
    auto _groupStatusReturnDto= groupStatusReturnDto::createShared();
    _groupStatusReturnDto->moudleready = oatpp::Vector<oatpp::String>::createShared();
    _groupStatusReturnDto->moudleunready = oatpp::Vector<oatpp::String>::createShared();
    auto groupstatus = geactorhubmanager::GaeactorHubManager::getInstance().group_status();
    if(groupstatus == geactorhubmanager::E_GROUP_STATUS_GAEACTORHUB_FINISHED)
    {
        _groupStatusReturnDto->status = "finished";
        _groupStatusReturnDto->moudleunready->push_back("gaeactor-hub-manager");
        _groupStatusReturnDto->moudleunready->push_back("SensorClusterService");
        _groupStatusReturnDto->moudleunready->push_back("CommClusterService") ;
        _groupStatusReturnDto->moudleunready->push_back("CommPhysicsLayerService");
        _groupStatusReturnDto->moudleunready->push_back("CognitiveClusterService");
        _groupStatusReturnDto->moudleunready->push_back("DoctrineClusterService");
        _groupStatusReturnDto->moudleunready->push_back("gaeactor-hub");
    }
    else
    {
        if(groupstatus == geactorhubmanager::E_GROUP_STATUS_GAEACTORHUB_OK)
        {
            _groupStatusReturnDto->status = "ready";
        }
        else
        {
            _groupStatusReturnDto->status = "pending";
        }
        DEAL_STATUS(geactorhubmanager::E_GROUP_STATUS_GAEACTOR_HUB_MANAGER_READY, "gaeactor-hub-manager","gaeactorhub_sets")
        DEAL_STATUS(geactorhubmanager::E_GROUP_STATUS_SENSORCLUSTERSERVICE_READY, "SensorClusterService","sensorclusterservice_sets")
        DEAL_STATUS(geactorhubmanager::E_GROUP_STATUS_COMMCLUSTERSERVICE_READY, "CommClusterService","commclusterservice_sets")
        DEAL_STATUS(geactorhubmanager::E_GROUP_STATUS_COMMPHYSICSLAYERSERVICE_READY, "CommPhysicsLayerService","commphysicallayerservice_sets")
        DEAL_STATUS(geactorhubmanager::E_GROUP_STATUS_COGNITIVECLUSTERSERVICE_READY, "CognitiveClusterService","cognitiveclusterservice_sets")
        DEAL_STATUS(geactorhubmanager::E_GROUP_STATUS_DOCTRINECLUSTERSERVICE_READY, "DoctrineClusterService","doctrineclusterservice_sets")
        DEAL_STATUS(geactorhubmanager::E_GROUP_STATUS_GAEACTORHUB_READY, "gaeactor-hub","gaeactorhub_sets")
    }
    return _groupStatusReturnDto;
}

oatpp::Object<logDirReturnDto> AgentService::outputLogDir()
{
    auto _logDirReturnDto= logDirReturnDto::createShared();
    QString logdir = SettingsConfig::getInstance().get_base_log_dir();
    _logDirReturnDto->rootdir = logdir.toStdString();
    auto logdirs = logdir.split("/");
    QString datedir = logdirs.at(logdirs.size() - 2);
    QString srcparetndir = logdirs.at(logdirs.size() - 1);
    QStringList running_info = datedir.split("-");
    QString running_date;
    if (running_info.size() >= 1)
    {
        running_date = running_info.at(0);
    }
    QString running_id;
    if (running_info.size() >= 2)
    {
        running_id = running_info.at(1);
    }

    QString running_name;
    QString dir_path = QString("%1/siminfo.json").arg(logdir);
    QFileInfo siminfo(dir_path);
    if (siminfo.exists())
    {
        QJsonObject jsdata;
        jsdata = aos::AosKernelCommon::read_json_file_object(dir_path);
        running_name = jsdata.value("simname").toString();
    }

    QString reviewsig = srcparetndir + "_" + running_date + "_" + running_id + "_" + running_name;
    _logDirReturnDto->reviewsig = reviewsig.toStdString();

    _logDirReturnDto->subdirs = oatpp::Vector<oatpp::String>::createShared();
    _logDirReturnDto->subdirs->push_back("reviewdata");
    _logDirReturnDto->subdirs->push_back("agentdata");
    _logDirReturnDto->subdirs->push_back("partterndata");
    _logDirReturnDto->subdirs->push_back("formationsdata");
    _logDirReturnDto->subdirs->push_back("doctrinesconfig");
    _logDirReturnDto->subdirs->push_back("experimentconfig");
    _logDirReturnDto->subdirs->push_back("debugdata");
    return _logDirReturnDto;
}

oatpp::Object<HgtImportReturnDto> AgentService::importHgtData(const oatpp::Object<HgtImportDto> &dto)
{
    auto ret = HgtImportReturnDto::createShared();
    ret->ok = false;
    ret->partial = false;
    ret->attemptedCount = 0;
    ret->importedCount = 0;
    ret->errorCount = 0;
    ret->errorMessage = "";
    ret->resultJson = "";

    QJsonObject params;
    const QString path = dto && dto->path ? QString::fromStdString(dto->path->c_str()).trimmed() : QString();
    if (!path.isEmpty()) {
        params.insert(QStringLiteral("path"), path);
    }

    QJsonArray paths;
    if (dto && dto->paths) {
        for (const oatpp::String& item : *dto->paths) {
            const QString itemPath = item ? QString::fromStdString(item->c_str()).trimmed() : QString();
            if (!itemPath.isEmpty()) {
                paths.append(itemPath);
            }
        }
    }
    if (!paths.isEmpty()) {
        params.insert(QStringLiteral("paths"), paths);
    }

    if (!params.contains(QStringLiteral("path")) && !params.contains(QStringLiteral("paths"))) {
        ret->errorMessage = "missing_path";
        return ret;
    }

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    const QJsonObject result = client.requestSync(QStringLiteral("importHgtData"), params, 30000);
    ret->ok = result.value(QStringLiteral("ok")).toBool(false);
    ret->partial = result.value(QStringLiteral("partial")).toBool(false);
    ret->attemptedCount = result.value(QStringLiteral("attempted_count")).toInt(0);
    ret->importedCount = result.value(QStringLiteral("imported_count")).toInt(0);
    ret->errorCount = result.value(QStringLiteral("error_count")).toInt(0);
    ret->resultJson = toOatppString(compactJson(result));
    if (!ret->ok) {
        const QString error = firstImportError(result);
        ret->errorMessage = toOatppString(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
    }
    return ret;
}

oatpp::Object<HgtRemoveReturnDto> AgentService::removeHgtData(const oatpp::Object<HgtRemoveDto> &dto)
{
    auto ret = HgtRemoveReturnDto::createShared();
    ret->ok = false;
    ret->removed = false;
    ret->tile = "";
    ret->errorMessage = "";
    ret->resultJson = "";

    QJsonObject params;
    QString tile;
    const QString path = dto && dto->path ? QString::fromStdString(dto->path->c_str()).trimmed() : QString();
    if (!path.isEmpty()) {
        params.insert(QStringLiteral("path"), path);
    } else {
        tile = dto && dto->tile ? QString::fromStdString(dto->tile->c_str()).trimmed() : QString();
        if (!tile.isEmpty()) {
            params.insert(QStringLiteral("tile"), tile);
        } else if (dto && dto->latitude && dto->longitude) {
            const double lat = dto->latitude.getValue(0.0);
            const double lon = dto->longitude.getValue(0.0);
            if (!isValidLatLon(lat, lon)) {
                ret->errorMessage = "invalid_latitude_or_longitude";
                return ret;
            }
            const int southLat = lat >= 90.0 ? 89 : static_cast<int>(std::floor(lat));
            const int westLon = lon >= 180.0 ? 179 : static_cast<int>(std::floor(lon));
            params.insert(QStringLiteral("south_lat"), southLat);
            params.insert(QStringLiteral("west_lon"), westLon);
            tile = hgtTileNameFromLatLon(lat, lon);
        }
    }

    if (params.isEmpty()) {
        ret->errorMessage = "missing_remove_selector";
        return ret;
    }

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    const QJsonObject result = client.requestSync(QStringLiteral("removeHgtData"), params, 5000);
    ret->ok = result.value(QStringLiteral("ok")).toBool(false);
    ret->removed = ret->ok;
    ret->resultJson = toOatppString(compactJson(result));
    if (result.value(QStringLiteral("removed")).isObject()) {
        tile = result.value(QStringLiteral("removed")).toObject().value(QStringLiteral("tile")).toString(tile);
    }
    ret->tile = toOatppString(tile);
    if (!ret->ok) {
        const QString error = result.value(QStringLiteral("error")).toString();
        ret->errorMessage = toOatppString(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
    }
    return ret;
}

oatpp::Object<HgtQueryReturnDto> AgentService::queryHgtData(const oatpp::Object<HgtQueryDto> &dto)
{
    auto ret = HgtQueryReturnDto::createShared();
    ret->ok = false;
    ret->tile = "";
    ret->errorMessage = "";
    ret->resultJson = "";

    if (!dto || !dto->latitude || !dto->longitude) {
        ret->errorMessage = "missing_latitude_or_longitude";
        return ret;
    }

    const double lat = dto->latitude.getValue(0.0);
    const double lon = dto->longitude.getValue(0.0);
    if (!isValidLatLon(lat, lon)) {
        ret->errorMessage = "invalid_latitude_or_longitude";
        return ret;
    }

    const QString expectedTile = hgtTileNameFromLatLon(lat, lon);
    ret->tile = toOatppString(expectedTile);

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    const QJsonObject params{
        { "lat", lat },
        { "lon", lon }
    };
    const QJsonObject result = client.requestSync(QStringLiteral("getElevationAt"), params, 5000);
    ret->resultJson = toOatppString(compactJson(result));

    if (result.value(QStringLiteral("ok")).toBool(false)) {
        ret->ok = true;
        ret->height = result.value(QStringLiteral("elev_m")).toDouble(
            result.value(QStringLiteral("elev")).toDouble(0.0));
        const QString sourceTile = result.value(QStringLiteral("source_tile")).toString(
            result.value(QStringLiteral("source")).toString(expectedTile));
        ret->tile = toOatppString(sourceTile);
        return ret;
    }

    const QString error = result.value(QStringLiteral("error")).toString();
    if (error == QStringLiteral("no_tile") || error == QStringLiteral("no_hgt_dir")) {
        ret->errorMessage = toOatppString(hgtMissingMessage(expectedTile));
    } else {
        ret->errorMessage = toOatppString(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
    }
    return ret;
}

oatpp::Object<HgtListReturnDto> AgentService::listHgtData()
{
    auto ret = HgtListReturnDto::createShared();
    ret->ok = false;
    ret->mountPath = toOatppString(QString::fromLatin1(kFixedHgtMountPath));
    ret->fixedMountPath = toOatppString(QString::fromLatin1(kFixedHgtMountPath));
    ret->allCount = 0;
    ret->loadedCount = 0;
    ret->activeCount = 0;
    ret->maxLoadedCount = 0;
    ret->envServiceConnected = false;
    ret->loadedStateAvailable = false;
    ret->allHgtFiles = oatpp::Vector<oatpp::Object<HgtFileDto>>::createShared();
    ret->loadedHgtFiles = oatpp::Vector<oatpp::Object<HgtFileDto>>::createShared();
    ret->errorMessage = "";
    ret->resultJson = "";

    QStringList errors;
    QHash<QString, oatpp::Object<HgtFileDto>> filesByTile;
    QDir mountDir(QString::fromLatin1(kFixedHgtMountPath));
    if (mountDir.exists()) {
        const QFileInfoList files = mountDir.entryInfoList(
            QStringList{ QStringLiteral("*.hgt"), QStringLiteral("*.HGT") },
            QDir::Files | QDir::Readable,
            QDir::Name);
        for (const QFileInfo& fileInfo : files) {
            auto file = hgtFileDtoFromFile(fileInfo);
            ret->allHgtFiles->push_back(file);
            if (file && file->tile) {
                filesByTile.insert(QString::fromStdString(file->tile->c_str()).toUpper(), file);
            }
        }
    } else {
        errors.append(QStringLiteral("mount_path_not_found"));
    }

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        errors.append(QStringLiteral("loaded_state_unavailable: ipc_connect_failed"));
    } else {
        ret->envServiceConnected = true;
        const QJsonObject result = client.requestSync(QStringLiteral("queryHgtData"), QJsonObject{}, 5000);
        ret->resultJson = toOatppString(compactJson(result));
        ret->loadedStateAvailable = result.value(QStringLiteral("ok")).toBool(false);

        const QJsonObject diagnostics = result.value(QStringLiteral("diagnostics")).toObject();
        const QString hgtDir = diagnostics.value(QStringLiteral("hgt_dir")).toString();
        const QString fixedHgtDir = diagnostics.value(QStringLiteral("fixed_hgt_dir")).toString();
        if (!hgtDir.isEmpty()) {
            ret->mountPath = toOatppString(hgtDir);
        }
        if (!fixedHgtDir.isEmpty()) {
            ret->fixedMountPath = toOatppString(fixedHgtDir);
        }
        ret->activeCount = diagnostics.value(QStringLiteral("active_tiles")).toInt(0);
        ret->maxLoadedCount = diagnostics.value(QStringLiteral("max_loaded_tiles")).toInt(0);

        const QJsonArray tiles = result.value(QStringLiteral("tiles")).toArray();
        for (const QJsonValue& value : tiles) {
            const QJsonObject tile = value.toObject();
            const QString tileKey = tile.value(QStringLiteral("tile")).toString().toUpper();
            auto file = filesByTile.value(tileKey);
            if (file) {
                applyHgtJsonToDto(file, tile);
            } else {
                file = hgtFileDtoFromJson(tile);
                ret->allHgtFiles->push_back(file);
                if (!tileKey.isEmpty()) {
                    filesByTile.insert(tileKey, file);
                }
            }
            if (tile.value(QStringLiteral("loaded")).toBool(false)) {
                ret->loadedHgtFiles->push_back(file);
            }
        }

        if (!ret->loadedStateAvailable) {
            const QString error = result.value(QStringLiteral("error")).toString();
            errors.append(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
        }
    }

    ret->allCount = static_cast<v_int32>(ret->allHgtFiles->size());
    ret->loadedCount = static_cast<v_int32>(ret->loadedHgtFiles->size());
    ret->ok = mountDir.exists() || ret->loadedStateAvailable;
    if (!errors.isEmpty()) {
        ret->errorMessage = toOatppString(errors.join(QStringLiteral("; ")));
    }
    return ret;
}

void AgentService::setDataCallback(http_receive_callback func)
{
    m_httpreceive_callback = std::move(func);
}
