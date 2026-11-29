
#include "AosKernelCommon.h"
//#include <valijson/adapters/qtjson_adapter.hpp>
//#include <valijson/utils/qtjson_utils.hpp>
//#include <valijson/schema.hpp>
//#include <valijson/schema_parser.hpp>
//#include <valijson/validator.hpp>
#include <iomanip>
#include <QLatin1String>
//#include "loggingservice.h"
//#include "loggingservice_global_define.h"
#include "aos_kernel_global_callinggroup_layouts.h"

//qint64 aos::AosKernelCommon::rd_ = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
std::default_random_engine aos::AosKernelCommon::rd_generator_(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
const QString aos::AosKernelCommon::APP_NAME_ = QString("AOS_KERNEL");
const QString aos::AosKernelCommon::AOS_PLUGIN_SUFFIX_ = QString("aosk");
const QString aos::AosKernelCommon::log_instance_name = "aos_kernel_common_log";

aos::PluginTypeTypeToName aos::AosKernelCommon::plugin_type_type_to_name_;
aos::PluginTypeNameToType aos::AosKernelCommon::plugin_type_name_to_type_;

aos::PluginNextLevelHelper aos::AosKernelCommon::plugin_next_level_helper_;

QElapsedTimer aos::Profiler::timer_ = QElapsedTimer();

QMap<aos::CallingFuncLabel, QString> aos::CallingSugarKeyLabelHelper::func_labels_;
QMap<aos::SensingMediaLabelType, QString> aos::SensingMediaLabelHelper::sensingmedia_labels_;
QMap<aos::CallingSugarCallingFreq, QString> aos::CallingSugarCallingFreqHelper::calling_freqs_;

aos::AosKernelCommon::AosKernelCommon()
{
}

void aos::AosKernelCommon::throw_message_error(const QString &errmsg)
{
    //    QMessageBox message_box;
    //    message_box.setModal(true);
    //    message_box.critical(0,"Error",errmsg);
    std::cerr << errmsg.toStdString() << std::endl;
}



const QString aos::AosKernelCommon::get_root_dir()
{
//    const auto installer_anchor_filename = QString("JmSglcXt6JMaWbc1VQOI.anchor");
//    QString root_env = QString(APP_NAME_).append("_ROOT");
//    QString root_dir = qgetenv(root_env.toStdString().c_str()).constData();

//    // might start application in e.g.: bin/win64/debug folder
//    if (root_dir.trimmed().isEmpty() || !QDir(root_dir).exists()) {
//        root_dir = qApp->applicationDirPath();
//    }
//    if (root_dir.trimmed().isEmpty()) {
//        QString err = QObject::tr("The root path is corrupted: ") + root_dir;
////        AOS_KERNEL_LOG_ERROR(err);
//        THROW_EXCEPTION_INFO(err)
//    }

//    auto build_anchor_file_path = [&installer_anchor_filename](const QString &root_dir){
//        return QString("%1/installer/anchor/%2").arg(root_dir).arg(installer_anchor_filename);
//    };

//    if (QFileInfo(build_anchor_file_path(root_dir)).exists()) {
//        return QDir::fromNativeSeparators(root_dir);
//    } else {
//        QString checkdir = root_dir;
//        auto dcheckdir = QDir(checkdir);
//        while(dcheckdir.cdUp()) {
//            auto dir_current = dcheckdir.path();
//            if (QFileInfo(build_anchor_file_path(dir_current)).exists()) {
//                return QDir::fromNativeSeparators(dir_current);
//            }
//        }
//    }

//    QString err = QObject::tr("The root path relocation failed from: ") + root_dir;
////    AOS_KERNEL_LOG_ERROR(err);
//    THROW_EXCEPTION_INFO(err)
    return qApp->applicationDirPath();
}

const QString aos::AosKernelCommon::get_apps_dir()
{
    return QString("%1/%2").arg(get_root_dir()).arg("apps");
}

const QString aos::AosKernelCommon::get_installer_dir()
{
    QString dirstr = get_root_dir() + "/installer";
    return dirstr;
}

const QString aos::AosKernelCommon::get_aos_kernel_plugin_dir()
{
    QString plugin_dir;
#if defined(QT_DEBUG)
    // if defined AOS_KERNEL_ROOT for debug (start debugging app in Qt Creator),
    // plugin_dir below is correct
    plugin_dir = QString("%1%2").arg(get_root_dir()).arg("/bin/win64/debug/plugins");
    if (!QDir(plugin_dir).exists()) {
        plugin_dir = QString("%1%2").arg(get_installer_dir()).arg("/data/plugins");
    }
#else
    // installer/data/plugins
    plugin_dir = get_installer_dir() + "/data/plugins";
#endif
    return plugin_dir;
}

const QString aos::AosKernelCommon::get_aos_kernel_plugin_path(const QString &plugin_full_name)
{
    QString prefix = "";
    QString suffix = ".dll";
#if defined (Q_OS_WIN)
    suffix = ".dll";
#elif defined (Q_OS_MAC)
    prefix = "lib";
    suffix = ".dylib";
#elif defined (Q_OS_LINUX)
    prefix = "lib";
    suffix = ".so";
#else
#error "Current aos-kernel only runnable on Win/Mac/Linux systems."
#endif
    return get_aos_kernel_plugin_dir() + "/" + prefix + plugin_full_name + suffix;
}

const QString aos::AosKernelCommon::get_aos_kernel_plugin_json_path(const QString &plugin_full_name)
{
    return get_aos_kernel_plugin_dir() + "/" + plugin_full_name + ".json";
}

const QJsonObject aos::AosKernelCommon::get_aos_kernel_plugin_json_object(const QString &plugin_full_name)
{
    QString path = aos::AosKernelCommon::get_aos_kernel_plugin_json_path(plugin_full_name);
    QFileInfo qfi(path);
    if (qfi.exists()) {
        return read_json_file_object(path);
    } else {
        return QJsonObject();
    }
}

QString aos::AosKernelCommon::get_aos_engine_json_path(const QString &canonical_engine_name)
{
    QString engine_filename = QString("%1%2")
                                  .arg(canonical_engine_name)
                                  .arg(aos::engine_file_ext);
    QString engine_filepath = QString("%1/%2/%3")
                                  .arg(aos::AosKernelCommon::get_installer_dir())
                                  .arg("frames")
                                  .arg(engine_filename);
    return engine_filepath;
}

const QJsonObject aos::AosKernelCommon::get_aos_engine_json_object(const QString &canonical_engine_name)
{
    auto engine_filepath = get_aos_engine_json_path(canonical_engine_name);
    return aos::AosKernelCommon::read_json_file_object(engine_filepath);
}

const QString aos::AosKernelCommon::get_aos_engine_keyed_name(const QJsonObject &enginejo)
{
    return enginejo[aos::FRAMA_ENGINE_KEYEDNAME].toString(aos::EMPTY_STR);
}

void aos::AosKernelCommon::get_aos_refport_key_and_default_value(QString &refportkey,
                                                                 quint16 &port)
{
    QString filepath = QString("%1/%2")
                           .arg(aos::AosKernelCommon::get_installer_dir())
                           .arg("data/kernel/refport.cfg.json");
    if (!QFileInfo(filepath).exists()) {
        refportkey = aos::refport_key_default;
        port = aos::refport_default_default;
    } else {
        auto jo = aos::AosKernelCommon::read_json_file(filepath);
        refportkey = jo[aos::refport_key].toString(aos::refport_key_default);
        port = static_cast<quint16>(jo[aos::refport_default].toInt(aos::refport_default_default));
    }
}

QString aos::AosKernelCommon::get_layouts_dir(const QString &subdirname)
{
    auto instdir = aos::AosKernelCommon::get_installer_dir();
    auto cgrpdir = QString("%1/%2/%3")
            .arg(instdir)
            .arg("data/layouts")
            .arg(subdirname);
    return cgrpdir;
}

//QString aos::AosKernelCommon::get_layout_path_callinggroups(const QString &layoutname)
//{
//    auto dir = get_layouts_dir(aos::cgrp_lyt_subdir_callinggourps);
//    return QString("%1/%2%3").arg(dir).arg(layoutname).arg(aos::cgrp_lyt_suffix);
//}

const QStringList aos::AosKernelCommon::get_engine_paths_by_engine_keyed_name(const QString &engine_keyed_name)
{
    QStringList result;
    QString base_dir = aos::AosKernelCommon::get_installer_dir() + "/frames/org";
    QStringList engine_paths = aos::AosKernelCommon::get_filenames_in_dir_recursively(base_dir, QStringList() << ("*" + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::engine_file_ext)));
    for (auto engine_path : engine_paths) {
        QJsonObject jo = aos::AosKernelCommon::read_json_file_object(engine_path);
        auto note = jo[aos::FRAMA_ENGINE_NOTE].toString();
        auto name = jo[aos::FRAMA_ENGINE_KEYEDNAME].toString();
        auto canonical = aos::AosKernelCommon::get_canonical_name(engine_path, aos::engine_file_ext);
        if (engine_keyed_name == name) {
            result.append(engine_path);
        }
    }
    return result;
}

const QStringList aos::AosKernelCommon::get_aos_plugins_name_list()
{
    const QString aosk_kernel_plugin_dir = get_aos_kernel_plugin_dir();
    QStringList fileList = get_filenames_in_dir(aosk_kernel_plugin_dir, QStringList() << "*.json");
    const int nfl = fileList.size();
    for (int ifl = 0; ifl<nfl; ++ifl)
    {
        QString& file = fileList[ifl];
        file.remove(QRegularExpression(".json$"));
    }
    return fileList;
}

const QStringList aos::AosKernelCommon::get_aos_plugins_name_list(aos::PluginType mt)
{
    const QStringList full_list = get_aos_plugins_name_list();

    auto find_all_occurrences = [&full_list](const QString& re_str)
    {
        QStringList res;
        for (QString name : full_list) {
            if (aos::AosKernelCommon::match_regex(re_str, name)) {
                res << name;
            }
        }
        return res;
    };

    QString re_str(QString("^aosk_") + aos::AosKernelCommon::plugin_type_type_to_name_[mt] + QString("_\\w+$"));
    return find_all_occurrences(re_str);
}

const QStringList aos::AosKernelCommon::get_filenames_in_dir(const QString &dir_str, QStringList filters)
{
    QDir dir(dir_str);
    dir.setNameFilters(filters);
    QStringList fileList = dir.entryList();
    return fileList;
}

const QStringList aos::AosKernelCommon::get_filenames_in_dir_recursively(const QString &dir, QStringList filter_extensions)
{
    QStringList result;
    QDirIterator it(dir, filter_extensions, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
        result << it.next();
    return result;
}

const QStringList aos::AosKernelCommon::get_directories_in_dir_recursively(const QString &dir, QStringList filter_entensions)
{
    auto filepaths = get_filenames_in_dir_recursively(dir, filter_entensions);
    QStringList dirs;
    for (auto filepath : filepaths) {
        auto abspath = QFileInfo(filepath).absolutePath();
        if (!abspath.trimmed().isEmpty() && !dirs.contains(abspath)) {
            dirs.append(abspath);
        }
    }
    return dirs;
}

const QString aos::AosKernelCommon::get_local_hgt_dir()
{
    return QString("%1/HGT").arg(aos::AosKernelCommon::get_root_dir());
}

const QJsonObject aos::AosKernelCommon::get_aos_kernel_plugin_config(const QString &plugin_full_name)
{
    const QString json_path = get_aos_kernel_plugin_json_path(plugin_full_name);
    QJsonObject plugin_json = read_json_file_object(json_path);
    return plugin_json;
}

//const QString aos::AosKernelCommon::get_plugin_json_schema_path()
//{
//    return get_installer_dir() + "/data/schema/plugin_schema.json";
//}

//const QString aos::AosKernelCommon::get_main_json_schema_path()
//{
//    return get_installer_dir() + "/data/schema/main_schema.json";
//}

void aos::AosKernelCommon::replace_string_in_file(const QString &filepath, const QString &one, const QString &another)
{
    QFileInfo qfi(filepath);
    QFile qf(filepath);
    if (!(qfi.exists() && qfi.isFile() && qf.open(QIODevice::ReadWrite)))
    {
        QString err;
        QTextStream ss(&err);
        ss << QObject::tr("The text file to read ")
           << filepath << QObject::tr(" does not exist or open failed.");
//        AOS_KERNEL_LOG_ERROR(err);
        THROW_EXCEPTION_INFO(err)
    }
    QString text = qf.readAll();
    text = text.replace(one, another);

    qf.seek(0);
    qf.write(text.toUtf8()); // write the new text back to the file

    qf.close(); // close the file handle.
}

QString aos::AosKernelCommon::get_canonical_name(QString path, QString extension)
{
    QString base_install_dir;
    if (extension == aos::kernel_file_ext) {
        base_install_dir = aos::AosKernelCommon::get_installer_dir() + "/kernels";
    } else if (extension == aos::instance_book_file_ext) {
        base_install_dir = aos::AosKernelCommon::get_installer_dir() + "/solutions";
    } else if (extension == aos::npcbook_file_ext) {
        base_install_dir = aos::AosKernelCommon::get_installer_dir() + "/npc";
    } else if (extension == aos::backend_file_ext) {
        base_install_dir = aos::AosKernelCommon::get_installer_dir() + "/backends";
    } else {
        base_install_dir = aos::AosKernelCommon::get_installer_dir() + "/frames";
    }
    base_install_dir = QDir(base_install_dir).canonicalPath();
    QFileInfo qfi(path);
    if (qfi.exists()) {
        path = QDir(path).canonicalPath();
        path = path.remove(0, base_install_dir.size());
        path = path.remove(extension);
        return path;
    } else {
        return aos::EMPTY_STR;
    }
}

QString aos::AosKernelCommon::get_filedir_by_filepath(const QString &filepath, bool &ok)
{
    if (filepath.trimmed().isEmpty() || !QFileInfo(filepath).exists()) {
        ok = false;
        return aos::EMPTY_STR;
    }
    QDir d                = QFileInfo(filepath).absoluteDir();
    QString absolute      = d.absolutePath();
    ok = true;
    return absolute;
}

const QString aos::AosKernelCommon::get_functor_state_template_path()
{
    return get_installer_dir() + "/data/templates/functor.state.json";
}

const QJsonObject aos::AosKernelCommon::get_functor_state_template_object()
{
    return read_json_file_object(get_functor_state_template_path());
}

const QString aos::AosKernelCommon::get_kernel_template_path()
{
    return get_installer_dir() + "/data/templates/kernel.template.json";
}

const QJsonObject aos::AosKernelCommon::get_kernel_template_object()
{
    return read_json_file_object(get_kernel_template_path());
}

const QString aos::AosKernelCommon::get_backend_service_template_path()
{
    return get_installer_dir() + "/data/templates/backend_service.template.json";
}

const QJsonObject aos::AosKernelCommon::get_backend_service_template_object()
{
    return read_json_file_object(get_backend_service_template_path());
}

const QString aos::AosKernelCommon::get_kernel_missions_template_path()
{
    return get_installer_dir() + "/data/templates/kernel.missions.template.json";
}

const QJsonObject aos::AosKernelCommon::get_kernel_missions_template_object()
{
    return read_json_file_object(get_kernel_missions_template_path());
}

const QJsonObject aos::AosKernelCommon::get_system_kernel_info_object()
{
    // data\templates\system.kernelinfo.template.json
    auto path = QString("%1/%2")
                    .arg(get_installer_dir())
                    .arg("data/templates/system.kernelinfo.template.json");
    return read_json_file_object(path);
}

const QJsonObject aos::AosKernelCommon::get_system_statepack_object()
{
    // data\templates\system.statepack.template.json
    auto path = QString("%1/%2")
                    .arg(get_installer_dir())
                    .arg("data/templates/system.statepack.template.json");
    return read_json_file_object(path);
}

const QJsonObject aos::AosKernelCommon::get_system_statepack_extras_object()
{
    // data\templates\system.statepack.extras.template.json
    auto path = QString("%1/%2")
                    .arg(get_installer_dir())
                    .arg("data/templates/system.statepack.extras.template.json");
    return read_json_file_object(path);
}

const QJsonObject aos::AosKernelCommon::get_location0_statepack_object()
{
    auto path = QString("%1/%2")
                    .arg(get_installer_dir())
                    .arg("data/templates/location0.statepack.template.json");
    return read_json_file_object(path);
}

const QJsonObject aos::AosKernelCommon::get_locationn_statepack_object()
{
    auto path = QString("%1/%2")
                    .arg(get_installer_dir())
                    .arg("data/templates/locationn.statepack.template.json");
    return read_json_file_object(path);
}

const QJsonObject aos::AosKernelCommon::get_posatt_rt_statepack_object()
{
    auto path = QString("%1/%2")
                    .arg(get_installer_dir())
                    .arg("data/templates/posattrt.statepack.template.json");
    return read_json_file_object(path);
}

const QString aos::AosKernelCommon::get_function_template_path(aos::FunctionTemplateType ftt)
{
    auto prepath = get_installer_dir();
    switch (ftt) {
    case aos::FuncTmplPlayer: {
        return QString("%1/%2").arg(prepath).arg("/data/templates/function.template.player.json");
    }
    case aos::FuncTmpl1Request0Reply: {
        return QString("%1/%2").arg(prepath).arg("/data/templates/function.template.1req0rep.json");
    }
    case aos::FuncTmpl1Request1Reply: {
        return QString("%1/%2").arg(prepath).arg("/data/templates/function.template.1req1rep.json");
    }
    case aos::FuncTmplnRequestnReply: {
        return QString("%1/%2").arg(prepath).arg("/data/templates/function.template.nreqnrep.json");
    }
    case aos::FuncTmplnRequestnReplyForLoop: {
        return QString("%1/%2").arg(prepath).arg("/data/templates/function.template.nreqnrepforloop.json");
    }
    case aos::FuncTmplRaw:
    default: {
        return QString("%1/%2").arg(prepath).arg("/data/templates/function.template.json");
    }
    }
}

const QJsonObject aos::AosKernelCommon::get_function_template_object(aos::FunctionTemplateType ftt)
{
    return read_json_file_object(get_function_template_path(ftt));
}

const QString aos::AosKernelCommon::get_calling_plan_default_path()
{
    return get_installer_dir() + "/data/templates/calling-plan-default.template.json";
}

QJsonObject aos::AosKernelCommon::get_calling_plan_default_object()
{
    return read_json_file_object(get_calling_plan_default_path());
}

const QString aos::AosKernelCommon::get_calling_dto_default_path()
{
    return get_installer_dir() + "/data/templates/calling-dto-default.template.json";
}

QJsonObject aos::AosKernelCommon::get_calling_dto_default_object()
{
    return read_json_file_object(get_calling_dto_default_path());
}

QJsonObject aos::AosKernelCommon::get_calling_sugar_precheck_common_results_object()
{
    auto path = QString("%1/%2")
                    .arg(get_installer_dir())
                    .arg("data/templates/calling-sugar-precheck-common-results.template.json");
    return read_json_file_object(path);
}

const QString aos::AosKernelCommon::get_cflx_temporary_template_path()
{
    return get_installer_dir() + "/data/templates/cflx.temporary.template.json";
}

QJsonObject aos::AosKernelCommon::get_cflx_temporary_template_object()
{
    return read_json_file_object(get_cflx_temporary_template_path());
}

const QString aos::AosKernelCommon::get_kernel_configvar_default_template_path()
{
    return get_installer_dir() + "/data/templates/configvar.template.json";
}

QJsonObject aos::AosKernelCommon::get_kernel_configvar_default_template_object()
{
    return read_json_file_object(get_kernel_configvar_default_template_path());
}

const QJsonObject aos::AosKernelCommon::get_calling_plan_mode_by_change_object(QStringList state_pack_aliases_as_triggers)
{
    auto path = get_installer_dir() + "/data/templates/calling_plan_mode_by_change.template.json";
    auto jo = read_json_file_object(path);
    auto ja = aos::AosKernelCommon::stringlist_to_json_array(state_pack_aliases_as_triggers);
    jo[aos::kernel_calling_plan_plan_settings_triggers_state_pack_alias] = ja;
    return jo;
}

const QJsonObject aos::AosKernelCommon::get_calling_plan_mode_by_freq_object()
{
    auto path = get_installer_dir() + "/data/templates/calling_plan_mode_by_freq.template.json";
    auto jo = read_json_file_object(path);
    return jo;
}

const QJsonObject aos::AosKernelCommon::get_calling_plan_mode_finitely_object()
{
    auto path = get_installer_dir() + "/data/templates/calling_plan_mode_finitely.template.json";
    auto jo = read_json_file_object(path);
    return jo;
}

const QString aos::AosKernelCommon::get_i18n_settings_dir()
{
    return get_installer_dir() + "/data/i18n";
}

const QString aos::AosKernelCommon::get_i18n_settings_filename()
{
    return "data.i18n.settings";
}

//const QString aos::AosKernelCommon::get_i18n_settings_path()
//{
//    return get_installer_dir() + "/data/i18n/settings.json";
//}

//const QJsonObject aos::AosKernelCommon::get_i18n_settings_object()
//{
//    return read_json_file_object(get_i18n_settings_path());
//}

//void aos::AosKernelCommon::set_i18n_settings_object(QJsonObject i18nobj)
//{
//    write_json_file_object(get_i18n_settings_path(), i18nobj);
//}

const QString aos::AosKernelCommon::shrink_string(QString large_string)
{
    int head = 10;
    if (large_string.size() < 2*head) {
        return large_string;
    } else {
        int len = large_string.size();
        int initial = head - 1;
        int remove_length = len - 2 * initial;
        return large_string.replace(initial, remove_length, ".");
    }
}

QJsonDocument aos::AosKernelCommon::read_json_file(QIODevice *file)
{
    QByteArray qba = file->readAll();
    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(qba, &error);
    if (error.error != QJsonParseError::NoError)
    {
        int char_offset = error.offset;
        QByteArray qba_left = qba.left(char_offset);
        int row = qba_left.count("\n");
        int offset = char_offset - qba_left.lastIndexOf("\n");
        QString err =
                error.errorString()
                + "\n @row: " + QString::number(row) +
                + "\n @offset: " + QString::number(offset);
//        AOS_KERNEL_LOG_ERROR(err);
        THROW_EXCEPTION_INFO(err)
    }
    return document;
}

QJsonDocument aos::AosKernelCommon::read_json_file(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).exists()) {
        QString err =
                QObject::tr("No such json file ")
                + "("+ path + ")";
//        AOS_KERNEL_LOG_ERROR(err);
        THROW_EXCEPTION_INFO(err)
    }
    if (!file.open(QIODevice::ReadOnly))
    {
        QString err =
                QObject::tr("Failed to open json file ")
                + "("+ path + ")";
//        AOS_KERNEL_LOG_ERROR(err);
        THROW_EXCEPTION_INFO(err)
    }
    QJsonDocument doc = read_json_file(&file);
    file.close();
    return doc;
}

bool aos::AosKernelCommon::is_json_file(const QString &path, QString &error)
{
    QFile file(path);
    if (!QFileInfo(path).exists()) {
        error =
            QObject::tr("No such json file ")
            + "("+ path + ")";
        return false;
    }
    if (!file.open(QIODevice::ReadOnly))
    {
        error =
            QObject::tr("Failed to open json file ")
            + "("+ path + ")";
        return false;
    }
    QByteArray qba = file.readAll();
    QJsonParseError e;
    QJsonDocument document = QJsonDocument::fromJson(qba, &e);
    if (e.error != QJsonParseError::NoError)
    {
        int char_offset = e.offset;
        QByteArray qba_left = qba.left(char_offset);
        int row = qba_left.count("\n");
        int offset = char_offset - qba_left.lastIndexOf("\n");
        error =
            e.errorString()
            + "\n @row: " + QString::number(row) +
            + "\n @offset: " + QString::number(offset);
        return false;
    }
    return true;
}

QString aos::AosKernelCommon::json_object_to_string(QJsonObject qjo, bool compact)
{
    QJsonDocument doc(qjo);
    if (compact) {
        return QString(doc.toJson(QJsonDocument::Compact));
    } else {
        return QString(doc.toJson(QJsonDocument::Indented));
    }
}

QJsonObject aos::AosKernelCommon::string_to_json_object(QString in)
{
    QJsonObject obj;
    QJsonDocument doc = QJsonDocument::fromJson(in.toUtf8());

    // check validity of the document
    if(!doc.isNull())
    {
        if(doc.isObject())
        {
            obj = doc.object();
        }
        else
        {
            return obj;
        }
    }
    else
    {
        return obj;
    }
    return obj;
}

QString aos::AosKernelCommon::json_array_to_string(QJsonArray qja, bool compact)
{
    QJsonDocument doc(qja);
    if (compact) {
        return QString(doc.toJson(QJsonDocument::Compact));
    } else {
        return QString(doc.toJson(QJsonDocument::Indented));
    }
}

QJsonArray aos::AosKernelCommon::string_to_json_array(QString in)
{
    QJsonArray array;
    QJsonDocument doc = QJsonDocument::fromJson(in.toUtf8());

    // check validity of the document
    if(!doc.isNull())
    {
        if(doc.isArray())
        {
            array = doc.array();
        }
        else
        {
            return array;
        }
    }
    else
    {
        return array;
    }
    return array;
}

QString aos::AosKernelCommon::read_text_file(const QString &path)
{
    QFile f(path);
    if (!f.open(QFile::ReadOnly | QFile::Text)) {
        return aos::EMPTY_STR;
    }
    QTextStream in(&f);
    return in.readAll();
}

void aos::AosKernelCommon::write_text_file(const QString &path, const QString &text)
{
    QFile file(path);
    if(file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QTextStream stream(&file);
        stream << text;
        file.close();
    }
}

QJsonObject aos::AosKernelCommon::read_json_file_object(const QString &path)
{
    QJsonDocument doc = read_json_file(path);
    if (!doc.isObject())
    {
        QString s;
        QTextStream ss(&s);
        ss << QObject::tr("The document is invalid json object.");
//        AOS_KERNEL_LOG_ERROR(s);
        THROW_EXCEPTION_INFO(s)
    }
    return doc.object();
}

void aos::AosKernelCommon::write_json_file_object(const QString &path, QJsonObject obj)
{
    QJsonDocument doc;
    doc.setObject(obj);
    QFile file(path);
    if (file.open(QFile::WriteOnly))
    {
        file.write(doc.toJson());
        file.flush();
    }
}

aos::PluginType aos::AosKernelCommon::get_plugin_type(const QString &plugin_name)
{
    return plugin_type_name_to_type_[plugin_name];
}

const QString aos::AosKernelCommon::get_plugin_type(const aos::PluginType &plugin_name)
{
    return plugin_type_type_to_name_[plugin_name];
}

const QString aos::AosKernelCommon::build_plugin_name(const aos::PluginType plugin_type, const QString &suffix_name)
{
    QStringList path;
    path << AOS_PLUGIN_SUFFIX_ << plugin_type_type_to_name_[plugin_type] << suffix_name;
    return path.join("_");
}

const QString aos::AosKernelCommon::plural_form(const QString source)
{
    return source + "s";
}

const QString aos::AosKernelCommon::singular_form(const QString source)
{
    if(source.endsWith("s")) {
        int pos = source.lastIndexOf(QChar('s'));
        return source.left(pos);
    } else {
        return source;
    }
}

QJsonObject aos::AosKernelCommon::load_kernel_app_version_json()
{
    const QString version_path = QString("%1/%2/%3").arg(get_installer_dir()).arg("data").arg("version.json");

    QFileInfo qfi_ver(version_path);
    // version.json
    auto appsjo = read_json_file_object(version_path);
    auto verjo = appsjo[aos::KERNEL_GENERAL_APPNAME].toObject();
    return verjo;
}

void aos::AosKernelCommon::save_kernel_app_version_json(QJsonObject verjo)
{
    const QString version_path = QString("%1/%2/%3").arg(get_installer_dir()).arg("data").arg("version.json");
    QJsonObject appsjo;
    appsjo[aos::KERNEL_GENERAL_APPNAME] = verjo;
    write_json_file_object(version_path, appsjo);
}

QString aos::AosKernelCommon::build_kernel_app_version_string()
{
    int major, minor, patch, build;
    QString build_head_string;
    load_kernel_app_version_data(major, minor, patch, build, build_head_string);

    auto build_version_str = QString("V(%1.%2.%3.%4-build(%5)")
                                 .arg(major)
                                 .arg(minor)
                                 .arg(patch)
                                 .arg(build)
                                 .arg(build_head_string);
    return build_version_str;
}

void aos::AosKernelCommon::load_kernel_app_version_data(int &major,
                                                         int &minor,
                                                         int &patch,
                                                         int& build,
                                                         QString &build_head)
{
    auto verjo = load_kernel_app_version_json();

    QJsonObject obj_ver = verjo["version"].toObject();
    major = int(obj_ver["major"].toDouble());
    minor = int(obj_ver["minor"].toDouble());
    patch = int(obj_ver["patch"].toDouble());
    build = int(obj_ver["build"].toDouble());

    // build_head
    const QString data_dir = get_installer_dir() + "/data";
    const QString HEAD_path = data_dir + "/build_head";
    QFile qf_head(HEAD_path);
    if (qf_head.open(QIODevice::ReadOnly))
    {
        QTextStream in(&qf_head);
        QString line = in.readLine();  // only get the first line
        if (!line.isEmpty())
        {
            QTextStream ss(&build_head);
            ss << "build(" << line.left(6) << ")";
        }
    }
    else
    {
        build_head = QString("build(ffffff)");
    }
}

void aos::AosKernelCommon::save_kernel_app_version_data(int major, int minor, int patch, int build)
{
    QJsonObject verjo;
    QJsonObject objjo;
    objjo["major"] = major;
    objjo["minor"] = minor;
    objjo["patch"] = patch;
    objjo["build"] = build;
    verjo["version"] = objjo;

    save_kernel_app_version_json(verjo);
}

QString aos::AosKernelCommon::build_kernel_app_version_string(const QString& appname)
{
    const QString version_path = QString("%1/%2/%3").arg(get_installer_dir()).arg("data").arg("version.json");

    QFileInfo qfi_ver(version_path);
    // version.json
    auto appsjo = read_json_file_object(version_path);
    if (appsjo.contains(appname)) {
        auto appjo = appsjo[appname].toObject();
        return build_kernel_app_version_string();
    } else {
        auto appjo = appsjo[aos::KERNEL_GENERAL_APPNAME].toObject();
        return build_kernel_app_version_string();
    }
}

QString aos::AosKernelCommon::build_kernel_product_string()
{
    return QString("aOS-Kernel").append("/").append(build_kernel_app_version_string("aOS"));
}

QString aos::AosKernelCommon::generate_signature()
{
    return generate_random_string(SIGNATURE_WIDTH);
}

QString aos::AosKernelCommon::generate_random_string(const int length)
{
    // 36 characters
    return generate_random_string_core(length, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
}

QString aos::AosKernelCommon::generate_random_string_wider(const int length)
{
    return generate_random_string_core(length, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789");
}

QString aos::AosKernelCommon::generate_random_string_core(const int length,
                                                          const QString& possibleCharacters)
{
    QString randomString;
    for(int i=0; i<length; ++i)
    {
        auto random = generate_random_positive_integer();
        auto index =  random % possibleCharacters.length();
        QChar nextChar = possibleCharacters.at(index);
        randomString.append(nextChar);
    }
    return randomString;
}

void aos::AosKernelCommon::reseed_random_engine(uint32_t iseed)
{
    rd_generator_.seed(iseed);
}

qint32 aos::AosKernelCommon::generate_random_positive_integer()
{
    std::uniform_int_distribution<qint32> u(0, INT32_MAX);
    return u(rd_generator_);
}

bool aos::AosKernelCommon::generate_random_bool()
{
    std::uniform_int_distribution<quint16> u(0, 1);
    return static_cast<bool>(u(rd_generator_));
}

bool aos::AosKernelCommon::match_regex(const QString &qre, const QString &qstr)
{
    QRegularExpression re(qre);
    QRegularExpressionMatch match = re.match(qstr);
    return match.hasMatch();
}

QStringList aos::AosKernelCommon::extract_all_matches(const QString &qre, const QString &qstr)
{
    QStringList result;
    QRegularExpression reA(qre);
    QRegularExpressionMatchIterator i = reA.globalMatch(qstr);
    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        if (match.hasMatch()) {
            result << match.captured(0);
        }
    }
    return result;
}

QStringList aos::AosKernelCommon::extract_all_match_groups(const QString &rgx, const QString &sbj)
{
    QStringList result;
    QRegularExpression reA(rgx);
    QRegularExpressionMatchIterator i = reA.globalMatch(sbj);
    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        if (match.hasMatch()) {
            result << match.capturedTexts();
        }
    }
    return result;
}

QString aos::AosKernelCommon::get_numeric_regex(bool match_nan)
{
    // All occurrences matches below
    //    +000.45
    //    -1102
    //    00143
    //    1.
    //    -.2
    //    3.14
    //    5e6
    //    5e-6
    //    5E+6
    //    7.e8
    //    -9.0E-10
    //    .11e12
    //
    //  5 matches : ab$c1.1?d-2.2ef#ghi+3.3%(123.456)!&*-7.89E+12@^=
    //                  ^    ^         ^     ^          ^
    //                  1    2         3     4          5
    //
    //  10 matches: a 1^bc,0023| def?gh(4567ijk)-89 10l,m$n-op+123r@st+3u v*w2y56yz+00.45
    //                ^    ^            ^       ^   ^         ^       ^      ^ ^    ^
    //                1    2            3       4   5         5       6      7 8    9
    //
    if (match_nan)
    {return QString("[+-]?(([0]+)?([0-9][0-9]*\\.?[0-9]*)((#IND[0]*)|(#INF[0]*)|(#QNAN[0]*))?|(\\.[0-9]+))([Ee][+-]?[0-9]+)?|(\\b[Qq]*[Nn][Aa][Nn]\\b)|(\\b[+-]?[Qq]*[Ii][Nn][Ff]\\b)");}
    else
    {return QString("[+-]?(([0]+)?([0-9][0-9]*\\.?[0-9]*)|(\\.[0-9]+))([Ee][+-]?[0-9]+)?");}
}

QVector<double> aos::AosKernelCommon::read_numerics(QString line)
{
    QVector<double> result;
    QRegularExpression rx(get_numeric_regex());
    QRegularExpressionMatchIterator matches = rx.globalMatch(line);
    while (matches.hasNext()) {
        QRegularExpressionMatch match = matches.next();
//        qDebug() << match.captured(0);
        auto str = match.captured(0);
        result.push_back(str.toDouble());
    }
    return result;
}

QString aos::AosKernelCommon::read_one_line(QTextStream &in, bool &good)
{
    if (!in.atEnd()) {
        QString line = in.readLine();
        good = true;
        return line;
    } else {
        good = false;
        return aos::EMPTY_STR;
    }
}

QVector<double> aos::AosKernelCommon::read_numeric_vector(QTextStream &in, bool &good)
{
    if (!in.atEnd()) {
        QString line = in.readLine();
        QVector<double> values = aos::AosKernelCommon::read_numerics(line);
        good = true;
        return values;
    } else {
        good = false;
        return QVector<double>();
    }
}

QString aos::AosKernelCommon::replace_url(QString str, QString urlold, QString urlnew)
{
    auto urlold0 = urlold.replace(aos::self_loop_back_localhost, aos::self_loop_back_127_0_0_1);
    auto urlnew0 = urlnew.replace(aos::self_loop_back_localhost, aos::self_loop_back_127_0_0_1);
    auto str0 = str.replace(aos::self_loop_back_localhost, aos::self_loop_back_127_0_0_1);
    return str0.replace(urlold0, urlnew0);
}

void aos::AosKernelCommon::merge_vec(QVector<QByteArray> &to,
                                     const QVector<QByteArray> &from)
{
    QVectorIterator<QByteArray> iter(from);
    while (iter.hasNext()) {
        QByteArray name = iter.next();
        merge_vec(to, name);
    }
}

void aos::AosKernelCommon::merge_map(aos::ParameterValueMap &to,
                                     const aos::ParameterValueMap &from,
                                     const bool overwrite_value)
{
    aos::ParameterValueMapIterator iter(from);
    while (iter.hasNext()) {
        iter.next();
        merge_map(to, iter.key(), iter.value(), overwrite_value);
    }
}

void aos::AosKernelCommon::merge_vec(QVector<QByteArray> &to,
                                     const QByteArray &from)
{
    if (!to.contains(from)) {
        to.append(from);
    }
}

void aos::AosKernelCommon::merge_map(aos::ParameterValueMap &to,
                                     const QByteArray &from_key,
                                     const QByteArray &from_value,
                                     const bool overwrite_value)
{
    if (overwrite_value || !to.contains(from_key)) {
        to.insert(from_key, from_value);
    }
}

QString aos::AosKernelCommon::ints_to_string(QList<int> ints)
{
    QStringList qsl;
    for (int i = 0, n = ints.size(); i < n; ++i) {
        QString qs = QString::number(ints[i]);
        qsl << qs;
    }
    return qsl.join(aos::indices_seperator);
}

QVector<int> aos::AosKernelCommon::string_to_ints(QString s)
{
    QStringList qsl = s.split(aos::indices_seperator, QString::SkipEmptyParts);
    if (s.trimmed().isEmpty()) {
        qsl.clear();
    }
    QVector<int> ints;
    for (QString qs : qsl) {
        ints << qs.toInt();
    }
    return ints;
}

QByteArray aos::AosKernelCommon::int_to_bytearray(int i0, unsigned width)
{
    QByteArray qba;
    switch (width) {
    case 1: {
        qint8 i = static_cast<qint8>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 2: {
        qint16 i = static_cast<qint16>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 4: {
        qint32 i = static_cast<qint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 8: {
        qint64 i = static_cast<qint64>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    default: {
        qint32 i = static_cast<qint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    }
    return qba;
}

QByteArray aos::AosKernelCommon::uint_to_bytearray(uint i0, unsigned width)
{
    QByteArray qba;
    switch (width) {
    case 1: {
        quint8 i = static_cast<quint8>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 2: {
        quint16 i = static_cast<quint16>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 4: {
        quint32 i = static_cast<quint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 8: {
        quint64 i = static_cast<quint64>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    default: {
        quint32 i = static_cast<quint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    }
    return qba;
}

QByteArray aos::AosKernelCommon::int64_to_bytearray(qint64 i0, unsigned width)
{
    QByteArray qba;
    switch (width) {
    case 1: {
        qint8 i = static_cast<qint8>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 2: {
        qint16 i = static_cast<qint16>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 4: {
        qint32 i = static_cast<qint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 8: {
        qint64 i = static_cast<qint64>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    default: {
        qint32 i = static_cast<qint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    }
    return qba;
}

QByteArray aos::AosKernelCommon::uint64_to_bytearray(quint64 i0, unsigned width)
{
    QByteArray qba;
    switch (width) {
    case 1: {
        quint8 i = static_cast<quint8>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 2: {
        quint16 i = static_cast<quint16>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 4: {
        quint32 i = static_cast<quint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 8: {
        quint64 i = static_cast<quint64>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    default: {
        quint32 i = static_cast<quint32>(i0);
        qba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    }
    return qba;
}

QByteArray aos::AosKernelCommon::float_to_bytearray(float f)
{
    return QByteArray(reinterpret_cast<const char*>(&f), sizeof (f));
}

QByteArray aos::AosKernelCommon::double_to_bytearray(double d)
{
    return QByteArray(reinterpret_cast<const char*>(&d), sizeof (d));
}

qint64 aos::AosKernelCommon::bytearray_to_int64(QByteArray ba)
{
    int width = ba.size();
    qint64 resulti = 0;
    switch (width) {
    case 1: {
        qint8 i= 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<qint32>(i);
        break;
    }
    case 2: {
        qint16 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<qint32>(i);
        break;
    }
    case 3:
    case 4: {
        qint32 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<qint32>(i);
        break;
    }
    case 5:
    case 6:
    case 7:
    case 8: {
        qint64 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<qint64>(i);
        break;
    }
    case 0:
    default: {
        //        memcpy(&i, ba.data(), sizeof(qint64));
        //        break;
        return 0;
    }
    }
    return resulti;
}

qint32 aos::AosKernelCommon::bytearray_to_int32(QByteArray ba)
{
    int width = ba.size();
    qint32 resulti = 0;
    switch (width) {
    case 1: {
        qint8 i= 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<qint32>(i);
        break;
    }
    case 2: {
        qint16 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<qint32>(i);
        break;
    }
    case 3:
    case 4: {
        qint32 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<qint32>(i);
        break;
    }
    default: {
        //        memcpy(&i, ba.data(), sizeof(qint32));
        //        break;
        return 0;
    }
    }
    return resulti;
}

quint64 aos::AosKernelCommon::bytearray_to_uint64(QByteArray ba)
{
    int width = ba.size();
    quint64 resulti = 0;
    switch (width) {
    case 1: {
        quint8 i= 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<quint32>(i);
        break;
    }
    case 2: {
        quint16 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<quint32>(i);
        break;
    }
    case 3:
    case 4: {
        quint32 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<quint32>(i);
        break;
    }
    case 5:
    case 6:
    case 7:
    case 8: {
        quint64 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<quint64>(i);
        break;
    }
    case 0:
    default: {
        //        memcpy(&i, ba.data(), sizeof(qint64));
        //        break;
        return 0;
    }
    }
    return resulti;
}

quint32 aos::AosKernelCommon::bytearray_to_uint32(QByteArray ba)
{
    int width = ba.size();
    quint32 resulti = 0;
    switch (width) {
    case 1: {
        quint8 i= 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<quint32>(i);
        break;
    }
    case 2: {
        quint16 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<quint32>(i);
        break;
    }
    case 3:
    case 4: {
        quint32 i = 0;
        memcpy(&i, ba.data(), width);
        resulti = static_cast<quint32>(i);
        break;
    }
    default: {
        //        memcpy(&i, ba.data(), sizeof(qint32));
        //        break;
        return 0;
    }
    }
    return resulti;
}

double aos::AosKernelCommon::bytearray_to_double(QByteArray ba)
{
    int width = ba.size();
    double r = 0;
    switch (width) {
    case 8: {
        memcpy(&r, ba.data(), 8);
        break;
    }
    case 4: {
        float f = 0.0;
        memcpy(&f, ba.data(), 4);
        r = static_cast<double>(f);
        break;
    }
    default: {
        break;
    }
    }
    return r;
}

float aos::AosKernelCommon::bytearray_to_float(QByteArray ba)
{
    int width = ba.size();
    float r = 0;
    switch (width) {
    case 8: {
        double d = 0.0;
        // use double to contain
        memcpy(&d, ba.data(), 8);
        r = static_cast<float>(d);
        break;
    }
    case 4: {
        memcpy(&r, ba.data(), 4);
        break;
    }
    default: {
        break;
    }
    }
    return r;
}

QJsonArray aos::AosKernelCommon::stringlist_to_json_array(QStringList sl)
{
    QJsonArray ja;
    for (int i = 0, n = sl.size(); i < n; ++i) {
        ja.append(sl[i]);
    }
    return ja;
}

QJsonArray aos::AosKernelCommon::ints_to_json_array(QList<int> ints)
{
    QJsonArray ja;
    for (int i = 0, n = ints.size(); i < n; ++i) {
        ja.append(ints[i]);
    }
    return ja;
}

QList<int> aos::AosKernelCommon::json_array_to_ints(QJsonArray intsja)
{
    QList<int> ints;
    for (int ija = 0, nja = intsja.size(); ija < nja; ++ija) {
        ints.append(aos::AosKernelCommon::jvd2i(intsja[ija]));
    }
    return ints;
}

QByteArray aos::AosKernelCommon::json_array_to_bytearray(QJsonArray ja)
{
    return QJsonDocument(ja).toJson();
}

QStringList aos::AosKernelCommon::json_array_to_stringlist(QJsonArray ja)
{
    QStringList list;
    for (int ija = 0, nja = ja.size(); ija < nja; ++ija) {
        QString ba = ja[ija].toString();
        list.append(ba);
    }
    return list;
}

int aos::AosKernelCommon::jvd2i(QJsonValue jv, double default_value)
{
    return static_cast<int>(jv.toDouble(default_value));
}

QJsonArray aos::AosKernelCommon::doubles_to_json_array(QVector<double> doubles)
{
    QJsonArray ja;
    for (int i = 0, n = doubles.size(); i < n; ++i) {
        ja.append(doubles[i]);
    }
    return ja;
}

QVector<double> aos::AosKernelCommon::json_array_to_doubles(QJsonArray doublesja)
{
    QVector<double> doubles;
    for (int ija = 0, nja = doublesja.size(); ija < nja; ++ija) {
        doubles.append(doublesja[ija].toDouble());
    }
    return doubles;
}

QByteArrayList aos::AosKernelCommon::json_array_to_bytearrayhexlist(QJsonArray ja)
{
    QByteArrayList bal;
    for (int ija = 0, nja = ja.size(); ija < nja; ++ija) {
        QByteArray ba = QByteArray::fromHex(ja[ija].toString().toUtf8());
        bal.append(ba);
    }
    return bal;
}

QJsonArray aos::AosKernelCommon::bytearrayhexlist_to_json_array(QByteArrayList bal)
{
    QJsonArray ja;
    for (QByteArray ba : bal) {
        QString a(ba.toHex());
        ja.append(a);
    }
    return ja;
}

QByteArrayList aos::AosKernelCommon::json_array_to_bytearraysimplelist(QJsonArray ja)
{
    QByteArrayList bal;
    for (int ija = 0, nja = ja.size(); ija < nja; ++ija) {
        QByteArray ba = ja[ija].toString().toUtf8();
        bal.append(ba);
    }
    return bal;
}

QJsonArray aos::AosKernelCommon::bytearraysimplelist_to_json_array(QByteArrayList bal)
{
    QJsonArray ja;
    for (QByteArray ba : bal) {
        QString a(ba);
        ja.append(a);
    }
    return ja;
}

QStringList aos::AosKernelCommon::bytearraylist_trimmed_to_hexstringlist(QByteArrayList bal)
{
    QStringList sl;
    for (QByteArray ba : bal) {
        QString a(ba.toHex());
        sl.append(a);
    }
    return sl;
}

QStringList aos::AosKernelCommon::bytearraylist_to_hexstringlist(QByteArrayList bal)
{
    QStringList sl;
    for (QByteArray ba : bal) {
        QString a(ba.toHex());
        sl.append(a);
    }
    return sl;
}

QByteArrayList aos::AosKernelCommon::hexstringlist_to_bytearraylist(QStringList sl)
{
    QByteArrayList bal;
    for (QString s : sl) {
        QByteArray ba = QByteArray::fromHex(s.toUtf8());
        bal.append(ba);
    }
    return bal;
}

QByteArrayList aos::AosKernelCommon::bytearraylist_to_hexbytearraylist(QByteArrayList bal)
{
    QByteArrayList hbal;
    for (auto ba : bal) {
        auto hba = QByteArray::fromHex(ba);
        hbal.append(hba);
    }
    return hbal;
}

QByteArrayList aos::AosKernelCommon::hexbytearraylist_to_bytearraylist(QByteArrayList hbal)
{
    QByteArrayList bal;
    for (auto hba : hbal) {
        auto ba = hba.toHex();
        bal.append(ba);
    }
    return bal;
}



QStringList aos::AosKernelCommon::bytearraylist_to_simplestringlist(QByteArrayList bal)
{
    QStringList sl;
    for (QByteArray ba : bal) {
        QString a(ba);
        sl.append(a);
    }
    return sl;
}

QByteArrayList aos::AosKernelCommon::simplestringlist_to_bytearraylist(QStringList sl)
{
    QByteArrayList bal;
    for (QString s : sl) {
        QByteArray ba = s.toUtf8();
        bal.append(ba);
    }
    return bal;
}



QByteArray aos::AosKernelCommon::reverse_bytearray(QByteArray qba)
{
    QByteArray rvs;
    for (QByteArray::const_reverse_iterator iter = qba.crbegin(); iter != qba.crend(); ++iter) {
        rvs.append(*iter);
    }
    return rvs;
}

double aos::AosKernelCommon::numeric_to_double(QByteArray value, aos::ParamDataType type)
{
    double result = 0.0;
    switch (type) {
    case aos::ParamDataINT8:{
        qint8 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataINT16:{
        qint16 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataLONG32:{
        qint32 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataLONGLONG64: {
        qint64 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataUINT8: {
        quint8 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataUINT16: {
        quint16 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataULONG32: {
        quint32 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataULONGLONG64: {
        quint64 i = 0;
        if (!value.isEmpty()) {
            memcpy(&i, value.data(), sizeof(i));
        }
        result = static_cast<double>(i);
        break;
    }
    case aos::ParamDataFLOAT32:
    {
        float f = 0.0;
        if (!value.isEmpty()) {
            memcpy(&f, value.data(), sizeof(f));
        }
        result = static_cast<double>(f);
        break;
    }
    case aos::ParamDataDOUBLE64:
    {
        double d = 0.0;
        if (!value.isEmpty()) {
            memcpy(&d, value.data(), sizeof(d));
        }
        result = static_cast<double>(d);
        break;
    }
    default: {
        break;
    }
    }
    return result;
}

bool aos::AosKernelCommon::hex_equal_number_str(QByteArray hex, QString val_str)
{
    bool ok = false;
    if (hex.size() == sizeof (float)) {
        float val = val_str.toFloat(&ok);
        if (!ok) {
            return false;
        }
        return aos::AosKernelCommon::to_bytearray(val) == hex;
    } else if (hex.size() == sizeof (double)) {
        double val = val_str.toDouble(&ok);
        if (!ok) {
            return false;
        }
        return aos::AosKernelCommon::to_bytearray(val) == hex;
    } else {
        return false;
    }
}

bool aos::AosKernelCommon::hex_equal_integer_str(QByteArray hex, QString val_str)
{
    bool ok = false;
    int val = val_str.toInt(&ok);
    if (!ok) {
        return false;
    }
    switch (hex.size()) {
    case 1: {
        qint8 i8 = static_cast<qint8>(val);
        return aos::AosKernelCommon::to_bytearray(i8) == hex;
    }
    case 2: {
        qint16 i16 = static_cast<qint16>(val);
        return aos::AosKernelCommon::to_bytearray(i16) == hex;
    }
    case 3: {
        qint32 i32 = static_cast<qint32>(val);
        QByteArray hex0 = hex.leftJustified(4, 0);
        return aos::AosKernelCommon::to_bytearray(i32) == hex0;
    }
    case 4: {
        qint32 i32 = static_cast<qint32>(val);
        return aos::AosKernelCommon::to_bytearray(i32) == hex;
    }
    default:
    case 5:
    case 6:
    case 7: {
        qint64 i64 = static_cast<qint64>(val);
        QByteArray hex0 = hex.leftJustified(8, 0);
        return aos::AosKernelCommon::to_bytearray(i64) == hex0;
    }
    case 8: {
        qint64 i64 = static_cast<qint64>(val);
        return aos::AosKernelCommon::to_bytearray(i64) == hex;
    }
    }
}

bool aos::AosKernelCommon::is_json_object(QString subject)
{
    QJsonDocument doc = QJsonDocument::fromJson(subject.toUtf8());
    return doc.isObject();
}

bool aos::AosKernelCommon::is_json_array(QString subject)
{
    QJsonDocument doc = QJsonDocument::fromJson(subject.toUtf8());
    return doc.isArray();
}

void aos::AosKernelCommon::from_url(QUrl url, QString &protocol, QString &host, int &port)
{
    protocol = url.scheme();
    host = url.host();
    port = url.port();
}

QUrl aos::AosKernelCommon::to_url(const QString &scheme, const QString &host, const int &port)
{
    return QUrl(QString(scheme)
                    .append("://")
                    .append(host)
                    .append(":")
                .append(QString::number(port)));
}

QString aos::AosKernelCommon::pointer_to_string(const void *pointer)
{
    std::stringstream ss;
    ss.str("");
    ss.clear();
    ss << pointer;
    return QString::fromStdString(ss.str());
}

int aos::AosKernelCommon::recursive_json_count(QJsonValue jv)
{
    auto result = 0;
    switch (jv.type()) {
    case QJsonValue::Null: {
        return result + 1;
    }
    case QJsonValue::Object: {
        auto jo = jv.toObject();
        auto keys = jo.keys();
        for (auto key : keys) {
            result += recursive_json_count(jo[key]);
        }
        return result;
    }
    case QJsonValue::Array: {
        auto ja = jv.toArray();
        for (auto ija = 0, nja = ja.size(); ija < nja; ++ija) {
            result += recursive_json_count(ja[ija]);
        }
        return result;
    }
    default: {
        return result + 1;
    }
    }
}

QString aos::AosKernelCommon::clean_string_escaping(QString s)
{
    // e.g. R"("[{\"createdBy\":\"\",\"createdOn\":\"\",\"deleted\":false,\"overview\":\"\",\"stage\":{\"createdBy\":\"\",\"createdOn\":\"\",\"ctrlGeomSet\":[{\"ctrlGeomComment\":\"备注信息\",\"ctrlGeomGeoJSON\":\"像控点geojson，导入csv文件后解析出来的\",\"ctrlGeomIndex\":0,\"ctrlGeomSig\":\"CTRLGEOM_ji5ju460i5\",\"ctrlType\":0}],\"deleted\":false,\"layeredGeometies\":[{\"layerGeoJSON\":\"{\\\"type\\\": \\\"FeatureCollection\\\",\\\"features\\\": [{\\\"type\\\": \\\"Feature\\\",\\\"geometry\\\":{\\\"type\\\":\\\"Polygon\\\", \\\"coordinates\\\":[[[104.0582190607432, 30.56844237762263, 0.0], [104.0628477817722, 30.5685654633951, 0.0], [104.0626739997333, 30.57316491864169, 0.0], [104.0579510405685, 30.57319444984558, 0.0], [104.0582190607432, 30.56844237762263, 0.0]]]}, \\\"properties\\\": {}}]}\",\"layerName\":\"\",\"layerNote\":\"\",\"layerSignature\":\"LAYERED_yMb2u0MTEM\"}],\"missionSet\":[{\"createdBy\":\"管理员\",\"createdOn\":\"Fri Oct 29 14:39:10 CST 2021\",\"deleted\":false,\"layerSignatureSelected\":\"LAYERED_yMb2u0MTEM\",\"performances\":[{\"cloud\":\"cloud多余的字段json\",\"confluxSignature\":\"\",\"createdBy\":\"\",\"createdOn\":\"\",\"deleted\":false,\"missionFruit\":{\"uri\":\"http://cloud.dev.aossci.com/singularity-storage/file-storage/flyLogUpload\"},\"missionType\":0,\"performSignature\":\"\",\"updatedBy\":\"\",\"updatedOn\":\"\"}],\"updatedBy\":\"管理员\",\"updatedOn\":\"Fri Oct 29 14:39:10 CST 2021\"}],\"originalGeoJSON\":\"{\\\"type\\\": \\\"FeatureCollection\\\",\\\"features\\\": [{\\\"type\\\": \\\"Feature\\\",\\\"geometry\\\":{\\\"type\\\":\\\"Polygon\\\", \\\"coordinates\\":[[[104.0582190607432, 30.56844237762263, 0.0], [104.0628477817722, 30.5685654633951, 0.0], [104.0626739997333, 30.57316491864169, 0.0], [104.0579510405685, 30.57319444984558, 0.0], [104.0582190607432, 30.56844237762263, 0.0]]]}, \\\"properties\\\": {}}]}\",\"proposals\":[{\"proposedEntitySigs\":[\"{\\\"dataLink\\\":\\\"ENTITY_41zafy3kll\\\",\\\"uav\\\":{\\\"pod\\\":[\\\"ENTITY_9djzapp967\\\"],\\\"uavsigs\\\":\\\"ENTITY_hgiqfz5kzf\\\"}}\"],\"proposedNote\":\"备注信息\",\"proposedPerformers\":[],\"proposedTime\":1635436800000}],\"updatedBy\":\"\",\"updatedOn\":\"\"},\"updatedBy\":\"\",\"updatedOn\":\"\"}]")";
    s = s.replace(QRegularExpression(R"(\\")"), R"(")");
    s = s.replace(QRegularExpression(R"(\\\\")"), R"(\")");
    return s;
}

bool aos::AosKernelCommon::start_process_aoskernel(QProcess *process)
{
#if defined (QT_DEBUG )
    QString working_dir = QString("%1%2").arg(aos::AosKernelCommon::get_root_dir()).arg(""); //.arg("/bin/win64/debug");
#else
    QString working_dir = aos::AosKernelCommon::get_root_dir();
#endif

    QString aos_app_path;
#if defined (Q_OS_WINDOWS)
    aos_app_path = working_dir + "/aos.exe";
#elif defined (Q_OS_LINUX) || defined(Q_OS_MAC)
    aos_app_path = working_dir + "/aos";
#endif
    QFileInfo qfi(aos_app_path);
    if (qfi.exists()) {
        if (process == nullptr) {
            auto d = QProcess::startDetached(aos_app_path);
            if (!d) {
                std::cout << "Aos Kernel (Detached) Failed to start." << std::endl;
                return false;
            } else {
                return true;
            }
        } else {
            if(process->state() == QProcess::NotRunning) {

//                process->setProcessChannelMode(QProcess::MergedChannels);
                process->start(aos_app_path);

                std::cout << "Aos Kernel Started." << std::endl;
                return true;

            } else {
                std::cout << "Aos Kernel Failed to start." << std::endl;
                return false;
            }
        }
    } else {
        std::cout << "Failed to locate aos kernel executable. @" << aos_app_path.toStdString() << std::endl;
        return false;
    }
}

qint64 aos::AosKernelCommon::start_process_aoskernel_detached()
{
#if defined (QT_DEBUG )
    QString working_dir = QString("%1%2").arg(aos::AosKernelCommon::get_root_dir()).arg(""); //.arg("/bin/win64/debug");
#else
    QString working_dir = aos::AosKernelCommon::get_root_dir();
#endif

    QString aos_app_path;
#if defined (Q_OS_WINDOWS)
    aos_app_path = working_dir + "/aos.exe";
#elif defined (Q_OS_LINUX) || defined(Q_OS_MAC)
    aos_app_path = working_dir + "/aos";
#endif
    QFileInfo qfi(aos_app_path);
    if (qfi.exists()) {
        QProcess p;
        p.setProgram(aos_app_path);
        qint64 pid = 0;
        auto d = p.startDetached(&pid);
        if (!d) {
            std::cout << "Aos Kernel (Detached) Failed to start." << std::endl;
            return aos::invalid_process_id;
        } else {
            return pid;
        }
    } else {
        std::cout << "Failed to locate aos kernel executable. @" << aos_app_path.toStdString() << std::endl;
        return false;
    }
}

bool aos::AosKernelCommon::start_process_mantle(QString argument)
{
#if defined (QT_DEBUG )
    QString working_dir = QString("%1%2").arg(aos::AosKernelCommon::get_root_dir()).arg(""); //.arg("/bin/win64/debug");
#else
    QString working_dir = aos::AosKernelCommon::get_root_dir();
#endif

    QString mantle_app_path;
#if defined (Q_OS_WINDOWS)
    mantle_app_path = working_dir + "/mantle.exe";
#elif defined (Q_OS_LINUX) || defined(Q_OS_MAC)
    mantle_app_path = working_dir + "/mantle";
#endif
    QFileInfo qfi(mantle_app_path);
    if (qfi.exists()) {
//        if(process->state() == QProcess::NotRunning) {

////            process->setProcessChannelMode(QProcess::MergedChannels);
////            process->setArguments(QStringList() << argument);
////            process->start(mantle_app_path);

//            QProcess::startDetached(mantle_app_path, QStringList() << argument);

//            std::cout << "Mantle Service Started." << std::endl;
//            return true;

//        } else {
//            std::cout << "Mantle Service Failed to start." << std::endl;
//            return false;
//        }

        QProcess::startDetached(mantle_app_path, QStringList() << argument);

        return true;
    } else {
        std::cout << "Failed to locate Mantle Service executable. @" << mantle_app_path.toStdString() << std::endl;
        return false;
    }
}

void aos::AosKernelCommon::start_process_detached(const QString &app_name, QString argument)
{
#if defined (QT_DEBUG )
    QString working_dir = QString("%1%2").arg(aos::AosKernelCommon::get_root_dir()).arg(""); //.arg("/bin/win64/debug");
#else
    QString working_dir = aos::AosKernelCommon::get_root_dir();
#endif
    QString app_path;
#if defined (Q_OS_WINDOWS)
    app_path = QString("%1%2%3%4").arg(working_dir).arg("/").arg(app_name).arg(".exe");
#elif defined (Q_OS_LINUX) || defined(Q_OS_MAC)
    app_path = QString("%1%2%3").arg(working_dir).arg("/").arg(app_name);
#endif
    QFileInfo qfi(app_path);
    if (qfi.exists()) {
        qint64 pid;
        QStringList arguments;
        if (!argument.trimmed().isEmpty()) {
            arguments << argument;
        }
        if(QProcess::startDetached(app_path, arguments, working_dir, &pid)) {
            std::cout << QString("%1%2").arg(app_name).arg(" Started.").toStdString()  << std::endl;
        } else {
            std::cout << QString("%1%2").arg(app_name).arg(" Failed to start.").toStdString() << std::endl;
        }
    } else {
        std::cout << QString("%1%2").arg(app_name).arg(" failed to locate executable. @").toStdString() << app_path.toStdString() << std::endl;
    }
}

void aos::AosKernelCommon::start_process_frama()
{
    start_process_detached("Frama");
}

void aos::AosKernelCommon::start_process_aostage()
{
    start_process_detached("AoStage");
}

void aos::AosKernelCommon::start_process_mantler()
{
    start_process_detached("Mantler");
}

void aos::AosKernelCommon::start_process_instancebook()
{
    start_process_detached("instancebook");
}

void aos::AosKernelCommon::start_process_instancestage(const QString& insbookfilepath)
{
    start_process_detached("InstanceStage", insbookfilepath);
}

void aos::AosKernelCommon::start_process_npc()
{
    start_process_detached("npc");
}

void aos::AosKernelCommon::start_process_npcstage(const QString &npcstagefilepath)
{
    start_process_detached("NpcStage", npcstagefilepath);
}

void aos::AosKernelCommon::start_process_aos()
{
    start_process_detached("aos");
}

void aos::AosKernelCommon::event_loop_sleep(int msec)
{
    QTimer timer;
    timer.setSingleShot(true);
    QEventLoop eventLoop;
    QObject::connect( &timer, &QTimer::timeout, &eventLoop, &QEventLoop::quit );
    timer.start(msec);
    eventLoop.exec();
}

aos::InstantiatorType aos::AosKernelCommon::extract_instantiator_type(const QString &name)
{
    // separate guide reference source by name
    if (name == aos::kernel_instantiator_aoskernel) {
        return aos::InstantiatorType::InstTypeKernel;
    } else if (aos::AosKernelCommon::match_regex(aos::kernel_instantiator_fmnwk_regex, name)) {
        return aos::InstantiatorType::InstTypeFmnwk;
    } else if (aos::AosKernelCommon::match_regex(aos::kernel_instantiator_runner_regex, name)) {
        return aos::InstantiatorType::InstTypeRunner;
    } else {
        return aos::InstantiatorType::InstTypeOtherTypes;
    }
}

bool aos::AosKernelCommon::autherized_run()
{
    // reference time from: https://www.epochconverter.com/
    /*const double now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    const double origin = 1593351758;
    const double one_month_secs = 2629743;
    return (fabs(now - origin) < one_month_secs * 2);*/
    return true;
}

double aos::AosKernelCommon::safe_progress_indicator(int pgrss_cntr, int total_workload)
{
    // progressing range linearly
    // start from (0,0) point
    // end   with (0.991, total_workload) point
    auto max_value = 0.991;
    total_workload  = total_workload <= 1.0 ? 1.0 : total_workload;
    auto slope = max_value / total_workload;
    auto y = slope * pgrss_cntr;
    if (y > 0.991) {
        y = 0.991;
    }
    return y;
}

arma::vec aos::AosKernelCommon::stdv2v(const std::vector<double> &v)
{
    return arma::conv_to<arma::vec>::from(v);
}

arma::vec3 aos::AosKernelCommon::stdv2v3(const std::vector<double> &v)
{
    arma::vec3 result;
    result.zeros();
    switch (v.size()) {
    default:
    case 0: {
        return result;
    }
    case 1: {
        result(0) = v[0];
        return result;
    }
    case 2: {
        result(0) = v[0];
        result(1) = v[1];
        return result;
    }
    case 3: {
        result(0) = v[0];
        result(1) = v[1];
        result(2) = v[2];
        return result;
    }
    }
}

std::vector<double> aos::AosKernelCommon::v2stdv(const arma::vec &v)
{
    return arma::conv_to<std::vector<double>>::from(v);
}

arma::vec3 aos::AosKernelCommon::v2v3(const arma::vec &v)
{
    arma::vec3 result;
    result.zeros();
    switch (v.size()) {
    default:
    case 0: {
        return result;
    }
    case 1: {
        result(0) = v[0];
        return result;
    }
    case 2: {
        result(0) = v[0];
        result(1) = v[1];
        return result;
    }
    case 3: {
        result(0) = v[0];
        result(1) = v[1];
        result(2) = v[2];
        return result;
    }
    }
}

std::vector<double> aos::AosKernelCommon::v32stdv(const arma::vec3 &v)
{
    return arma::conv_to<std::vector<double>>::from(v);
}

arma::vec aos::AosKernelCommon::v32v(const arma::vec3 &v)
{
    arma::vec result(3);
    result(0) = v(0);
    result(1) = v(1);
    result(2) = v(2);
    return result;
}

QString aos::AosKernelCommon::bitspan_mark(QByteArray bitmask, int &start_index)
{
    auto bytes2bits = [](QByteArray bytes){
        QBitArray bits(bytes.count() * 8);
        for (auto i = 0, n = bytes.count(); i < n; ++i) {
            for (auto b = 0; b < 8; ++b) {
                // little endianness
                bits.setBit(i * 8 + b, bytes.at(i) & (1 << b));
            }
        }
        return bits;
    };

    // convert to bits
    auto bits = bytes2bits(bitmask);
    auto start_bit = 0;
    auto end_bit_nxt = 0;

    // find start bit index;
    for (auto ib = 0, nb = bits.size(); ib < nb; ++ib) {
        if (bits.at(ib)) {
            start_bit = ib;
            break;
        }
    }

    // find end bit index
    if (bits.at(bits.size() - 1)) {
        end_bit_nxt = bits.size();
    } else {
        for (auto ib = start_bit + 1, nb = bits.size(); ib < nb; ++ib) {
            if (!bits.at(ib)) {
                end_bit_nxt = ib;
                break;
            }
        }
    }

    // build bitspan note
    auto bit_span = end_bit_nxt - start_bit;
    start_index = start_bit;
    if (bit_span == 1) {
        return QString("bit%1").arg(start_bit);
    } else {
        return QString("bit%1~bit%2").arg(start_bit).arg(end_bit_nxt - 1);
    }
}

QByteArray aos::AosKernelCommon::bits2bytes(const QBitArray bits)
{
    QByteArray bytes;
    int size = bits.count() /8;
    int mod = bits.count() % 8;
    if (mod != 0) {
        size = size + 1;
    }
    bytes.resize(size);
    bytes.fill(0);
    // Convert from QBitArray to QByteArray
    for(int b=0; b<bits.count(); ++b)
        bytes[b/8] = ( bytes.at(b/8) | ((bits[b]?1:0)<<(b%8)));
    return bytes;
}


int aos::AosKernelCommon::get_real_index(const int index, const int length)
{
    return index >= 0 ? index : length + index;
}

aos::PluginTypeNameToType aos::AosKernelCommon::plugin_type_helper2()
{
    return plugin_type_name_to_type_;
}

QString aos::AosKernelCommon::firmnetwork_settings_to_string(QJsonObject settings)
{
    QString settings_string = aos::AosKernelCommon::json_object_to_string(settings);
    settings_string = settings_string.replace(aos::self_loop_back_localhost, aos::self_loop_back_127_0_0_1);
    return settings_string;
}

std::tuple<QString, QString, QJsonObject, QString, QJsonObject> aos::AosKernelCommon::get_function_backend_settings(const QString &filepath)
{
    auto funcjo = aos::AosKernelCommon::read_json_file_object(filepath);
    auto function = funcjo[aos::FRAMA_FUNCTION_NAME].toString();
    auto fctrsja = funcjo[aos::FRAMA_FUNCTION_FUNCTORS].toArray();
    for (auto ifj = 0, nfj = fctrsja.size(); ifj < nfj; ++ifj) {
        auto fctrjo = fctrsja[ifj].toObject();
        if (fctrjo.isEmpty()) continue;
        auto bklnkjo = fctrjo[aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK].toObject();
        if (bklnkjo.isEmpty()) continue;

        auto fmnwkjo = bklnkjo[aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK].toObject();
        if (fmnwkjo.isEmpty()) continue;
//        auto fmnwk_settingsjo = fmnwkjo[aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_SETTINGS].toObject();
        auto fmnwk_settingsjo = aos::JsonSuffixIO::loadjo(fmnwkjo, aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_SETTINGS);
        if (fmnwk_settingsjo.isEmpty()) continue;
        auto fmnwk_name = fmnwkjo[aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_NAME].toString();
        if (fmnwk_name == aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_DEFAULT) continue;

        auto lnkjo = bklnkjo[aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_LINK].toObject();
        if(lnkjo.isEmpty()) continue;
//        auto lnk_settingsjo = lnkjo[aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_SETTINGS].toObject();
        auto lnk_settingsjo = aos::JsonSuffixIO::loadjo(lnkjo, aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_SETTINGS);
        auto lnk_name = lnkjo[aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_NAME].toString();
        if (lnk_name == aos::FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_DEFAULT) continue;

        return std::make_tuple(function, fmnwk_name, fmnwk_settingsjo, lnk_name, lnk_settingsjo);
    }
    return std::make_tuple(function, aos::EMPTY_STR, QJsonObject(), aos::EMPTY_STR, QJsonObject());
}



//QByteArray aos::AosKernelCommon::hexStr2ba(const QString &str)
//{
//    bool ok;
//    const unsigned int parsedValue = str.toUpper().toUInt(&ok, HEX_BASE);
//    if (!ok) {
//        THROW_EXCEPTION_INFO(QObject::tr("Failed to convert hex-str to hex, check the str: ") + str);
//    }
//    return QByteArray::number(parsedValue, HEX_BASE);
//}

//QString aos::AosKernelCommon::ba2hexStr(const QByteArray& ba)
//{
//    bool ok;
//    uint u = ba.toUpper().toUInt(&ok, HEX_BASE);
//    if (!ok) {
//        THROW_EXCEPTION_INFO(QObject::tr("Failed to convert hex to hex-str, check the ba: ") + ba);
//    }
//    return QString::number(u);
//}

aos::PluginTypeTypeToName aos::AosKernelCommon::plugin_type_helper()
{
    return plugin_type_type_to_name_;
}

//void aos::JsonValidator::validate(aos::ValidationType type, const QJsonValue subject)
//{
    
//    switch (type) {
//    case aos::ValidationType::PluginConfigValidation: {
//        QString path = aos::AosKernelCommon::get_plugin_json_schema_path();
//        validate_core(path, subject);
//        break;
//    }
//    case aos::ValidationType::MainConfigValidation: {
//        QString path = aos::AosKernelCommon::get_main_json_schema_path();
//        validate_core(path, subject);
//        break;
//    }
//    default: {
//        QString err = QObject::tr("Illegal validator type detected when making validation.");
////        AOS_KERNEL_LOG_ERROR(err);
//        THROW_EXCEPTION_INFO(err)
//    }
//    }

//}

//void aos::JsonValidator::validate_core(const QString path, const QJsonValue subject)
//{
//    QJsonValue qjv;
//    if (!valijson::utils::loadDocument(path.toStdString(), qjv)) {
//        QString err = QObject::tr("Failed to load");
////        AOS_KERNEL_LOG_ERROR(err);
//        THROW_EXCEPTION_INFO(err)
//    }
//    valijson::Schema schema;
//    valijson::SchemaParser parser;
//    valijson::adapters::QtJsonAdapter schemaAdapter(qjv);
//    try {
//        parser.populateSchema(schemaAdapter, schema);
//    } catch (std::exception &e) {
//        std::cerr << "Failed to parse schema " << e.what() << std::endl;
//    }
//    valijson::Validator validator;
//    valijson::ValidationResults results;
//    valijson::adapters::QtJsonAdapter subjectAdapter(subject);
//    if (!validator.validate(schema, subjectAdapter, &results)) {
//        valijson::ValidationResults::Error error;
//        //        std::runtime_error("Validation failed.");
//        unsigned int errorNum = 1;
//        while (results.popError(error)) {
//            std::string context;
//            std::vector<std::string>::iterator itr = error.context.begin();
//            for (; itr != error.context.end(); itr++) {
//                context += *itr;
//            }
//            std::cerr << "Error #" << errorNum << std::endl
//                      << "  context: " << context << std::endl
//                      << "  desc:    " << error.description << std::endl;
//            ++errorNum;
//        }
//    }
//}

QMap<aos::CallingFuncLabel, QString> aos::CallingSugarKeyLabelHelper::func_labels()
{
    init_func_labels_if_empty();
    return func_labels_;
}

QString aos::CallingSugarKeyLabelHelper::func_label_display(aos::CallingFuncLabel cfl)
{
    init_func_labels_if_empty();
    if (func_labels_.contains(cfl)) {
        return func_labels_[cfl];
    } else {
        return func_labels_[aos::FuncLabelUndefined];
    }
}

aos::CallingFuncLabel aos::CallingSugarKeyLabelHelper::func_label_key(const QString &display)
{
    auto keys = func_labels_.keys(display);
    if (keys.isEmpty()) {
        return aos::FuncLabelUndefined;
    } else {
        return keys.first();
    }
}

bool aos::CallingSugarKeyLabelHelper::is_label_for_arm(aos::CallingFuncLabel cfl)
{
    return cfl == aos::CallingSugarKeyLabelHelper::specail_calling_sugar_label_arm;
}

bool aos::CallingSugarKeyLabelHelper::is_label_for_disarm(aos::CallingFuncLabel cfl)
{
    return cfl == aos::CallingSugarKeyLabelHelper::specail_calling_sugar_label_disarm;
}

void aos::CallingSugarKeyLabelHelper::init_func_labels_if_empty()
{
    if (func_labels_.isEmpty()) {
        auto kcfgpath = QString("%1/%2").arg(aos::AosKernelCommon::get_installer_dir()).arg("data/options/FuncLabels.json");
        auto kcfgjson = aos::AosKernelCommon::read_json_file_object(kcfgpath);
        auto funclabelsja = kcfgjson[aos::calling_func_labels].toArray();
        for (auto ifj = 0, nfj = funclabelsja.size(); ifj < nfj; ++ifj) {
            auto funclabeljo = funclabelsja[ifj].toObject();
            auto value = funclabeljo[aos::calling_func_label_value].toInt();
            auto display = funclabeljo[aos::calling_func_label_display].toString();
            if (!func_labels_.contains(value)) {
                func_labels_.insert(value, display);
            }
        }
    }
}

QMap<aos::CallingSugarCallingFreq, QString> aos::CallingSugarCallingFreqHelper::calling_freqs()
{
    init_calling_freq_if_empty();
    return calling_freqs_;
}

QString aos::CallingSugarCallingFreqHelper::calling_freq_display(aos::CallingSugarCallingFreq cfl)
{
    init_calling_freq_if_empty();
    if (calling_freqs_.contains(cfl)) {
        return calling_freqs_[cfl];
    } else {
        return calling_freqs_[aos::CallingFreqUndefined];
    }
}

aos::CallingSugarCallingFreq aos::CallingSugarCallingFreqHelper::calling_freq_key(const QString &display)
{
    auto keys = calling_freqs_.keys(display);
    if (keys.isEmpty()) {
        return aos::CallingFreqUndefined;
    } else {
        return keys.first();
    }
}

void aos::CallingSugarCallingFreqHelper::init_calling_freq_if_empty()
{
    if (calling_freqs_.isEmpty()) {
        // data\options\CallingSugarCallingFreq.json
        auto kcfgpath = QString("%1/%2").arg(aos::AosKernelCommon::get_installer_dir()).arg("data/options/CallingSugarCallingFreq.json");
        auto kcfgjson = aos::AosKernelCommon::read_json_file_object(kcfgpath);
        auto callfreqsja = kcfgjson[aos::calling_sugar_calling_freqs].toArray();
        for (auto icfj = 0, ncfj = callfreqsja.size(); icfj < ncfj; ++icfj) {
            auto callingfreqjo = callfreqsja[icfj].toObject();
            auto value = callingfreqjo[aos::calling_sugar_calling_freq_value].toInt();
            auto name = callingfreqjo[aos::calling_sugar_calling_freq_name].toString();
            if (!calling_freqs_.contains(value)) {
                calling_freqs_.insert(value, name);
            }
        }
    }
}

QMap<aos::SensingMediaLabelType, QString> aos::SensingMediaLabelHelper::sensingmedia_labels()
{
    init_sensingmedia_labels_if_empty();
    return sensingmedia_labels_;
}

QString aos::SensingMediaLabelHelper::sensingmedia_label_display(aos::SensingMediaLabelType smlt)
{
    init_sensingmedia_labels_if_empty();
    if (sensingmedia_labels_.contains(smlt)) {
        return sensingmedia_labels_[smlt];
    } else {
        return sensingmedia_labels_[aos::SMS_SensingMedia_Undefined];
    }
}

aos::SensingMediaLabelType aos::SensingMediaLabelHelper::sensingmedia_label_key(const QString &display)
{
    auto keys = sensingmedia_labels_.keys(display);
    if (keys.isEmpty()) {
        return aos::SMS_SensingMedia_Undefined;
    } else {
        return keys.first();
    }
}

void aos::SensingMediaLabelHelper::init_sensingmedia_labels_if_empty()
{
    if (sensingmedia_labels_.isEmpty()) {
        // data\options\SensingMediaLabels
        auto kcfgpath = QString("%1/%2").arg(aos::AosKernelCommon::get_installer_dir()).arg("data/options/SensingMediaLabels.json");
        auto kcfgjson = aos::AosKernelCommon::read_json_file_object(kcfgpath);
        auto funclabelsja = kcfgjson[aos::sensingmedia_labels].toArray();
        for (auto ifj = 0, nfj = funclabelsja.size(); ifj < nfj; ++ifj) {
            auto funclabeljo = funclabelsja[ifj].toObject();
            auto value = funclabeljo[aos::sensingmedia_label_value].toInt();
            auto display = funclabeljo[aos::sensingmedia_label_display].toString();
            if (!sensingmedia_labels_.contains(value)) {
                sensingmedia_labels_.insert(value, display);
            }
        }
    }
}
