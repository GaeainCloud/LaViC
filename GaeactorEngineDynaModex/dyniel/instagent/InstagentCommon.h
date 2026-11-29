#ifndef INSTAGENTCOMMON_H
#define INSTAGENTCOMMON_H

#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>
#include <QFileInfo>
#include <QPluginLoader>
#include <QTextStream>

#include <random>
#include <chrono>
#include <sstream>

#include <QCoreApplication>

#include "instagent_export_globals.h"

#define PLUGIN_LOADING_FAILURE_INFO \
QString err;\
    QTextStream ss(&err);\
    ss << QObject::tr("Failed to load plugin: `" )\
    << plugin_path\
    << QObject::tr("` Several reasons might cause this issue: \n") << endl\
    << QObject::tr(" (1) Some pure virtual functions might not be implemented in plugin.  \n") << endl\
    << QObject::tr(" (2) The related JSON file should be meet the RFC 8259 standard as JSON input, format syntax issues may fail the plugin loading.  \n") << endl\
    << QObject::tr(" (3) Use Dependency Walker to check the plugin for dependencies, some dependant dll might be missing in reachable directory.  \n") << endl\
    << QObject::tr(" (4) The Plugins and its caller should build with the same build configuration (release/debug, except on Unix-like systems) \n") << endl\
    << QObject::tr(" (5) The Plugins and its caller should build with the same major version and minor/patch version equal or smaller than application minor/patch version of Qt \n") << endl\
    << QObject::tr(" (6) You can also set QT_DEBUG_PLUGINS=1 in the launch environment of the application to get more verbose debugging information about plugin loading. \n") << endl\
    << QObject::tr(" (7) If the caller used an old version of Qt dll/so/dynlib's (e.g. QtCore.dll, QtWidget) of old versions usually after an old Qt deployment, delete the old deployment and retry. \n") << endl\
    << QObject::tr(" (8) Make sure that QCoreApplication app(argc, argv); added to the main() function.") << endl \
    ;\
 \

#define THROW_EXCEPTION_INFO(INFO)    \
{ \
        iagnt::InstagentCommon::throw_message_error(INFO); \
        iagnt::InstagentExcpetion excep(INFO, __LINE__, __FUNCTION__, __FILE__); \
        throw excep;\
} \
 \




namespace iagnt {

class INSTAGENT_EXPORT InstagentExcpetion: public std::exception
{
protected:
    QString msg_;
    std::string msg_cache_;
public:
    explicit InstagentExcpetion(const QString& message,
                                const int line_number,
                                const QString& function,
                                const QString& file_name)
        : msg_(message)
    {
        std::stringstream ss;
        ss << line_number;
        QString alertHtml = "<p style=\"font-family:Courier New; color:RED; font-size: 14px;\"><b>";
        QString endHtml = "</b></p>";
        msg_ = /*alertHtml +*/ msg_
               + "\n at line: " + QString::fromStdString(ss.str())
               + "\n in func: " + function
#ifdef QT_DEBUG
               + "\n in file: " + file_name + endHtml;
#else
               + endHtml;
        Q_UNUSED(file_name)
#endif
        msg_cache_ = msg_.toStdString();
    }

    virtual ~InstagentExcpetion() throw (){}
    virtual const char* what() const throw ()
    {
        return msg_cache_.c_str();
    }
    const QString what_happened() const throw()
    {
        return msg_;
    }
};

class INSTAGENT_EXPORT InstagentCommon
{
public:

    static void throw_message_error(const QString &errmsg);

    static QStringList json_array_to_stringlist(const QJsonArray &ja);
    static QJsonArray stringlist_to_json_array(const QStringList &sl);

    static QString json_array_to_string(const QJsonArray& qja, bool compact = true);
    static QJsonArray string_to_json_array(const QString& string);

    static QByteArray uint64_to_id_bytearray(uint64_t id);
    static uint64_t id_bytearray_to_uint64(const QByteArray& by);

    static QString uint64_to_id_qstring(uint64_t id);
    static uint64_t id_qstring_to_uint64(const QString& qs);

    static QByteArray generate_random_64bit_id();
    static quint64 generate_random_positive_uint64();

    static QString generate_random_string();

    static QString get_home_dir();

    /**
     * @brief extract_key_number
     * given a key in format "key_1234567890", return 1234567890
     * @param key
     * @return
     */
    static quint64 extract_key_number(const QString& key);

    /**
     * @brief get_plugins_dir
     * @param plugin_category_name e.g. dynamics/rscheduler/vardecorator
     * @return
     */
    static QString get_plugins_dir(const QString& plugin_category_name);
    static QString get_plugins_path(const QString &plugin_full_name);

    // get where the dynamics plugins location directory
    static QString get_dynamics_plugins_dir();
    static QString get_dynamics_plugin_path(const QString& plugin_full_name);
    static QString get_dynamics_plugin_json_path(const QString& plugin_full_name);

    static QString get_rscheduler_plugins_dir();
    static QString get_rscheduler_plugin_path(const QString& plugin_full_name);
    static QString get_rscheduler_plugin_json_path(const QString& plugin_full_name);

    static QString get_vardecorator_plugins_dir();
    static QString get_vardecorator_plugin_path(const QString& plugin_full_name);
    static QString get_vardecorator_plugin_json_path(const QString& plugin_full_name);

    static QJsonObject read_json_file_object(const QString& path);
    static void write_json_file_object(const QString& path, QJsonObject obj);

    static QString json_object_to_string(QJsonObject qjo, bool compact = true);
    static QJsonObject string_to_json_object(QString string);

    static bool is_json_object(QString subject);
    static bool is_json_array(QString subject);
    static bool is_json_file(const QString& path, QString& error);

public:

    template<typename InterfaceType, typename BaseType>
    static BaseType* get(const QString& plugin_name, QObject* parent)
    {
        QString plugin_name_ex = plugin_name;
#if defined(QT_DEBUG) || defined(_DEBUG)
        if (!plugin_name_ex.endsWith("d"))
        {
            const QString debug_candidate = plugin_name_ex + "d";
            const QString debug_candidate_path = get_plugins_path(debug_candidate);
            QFileInfo debug_qfi(debug_candidate_path);
            if (debug_qfi.exists() && debug_qfi.isFile())
            {
                plugin_name_ex = debug_candidate;
            }
        }
#endif

        const QString plugin_path = get_plugins_path(plugin_name_ex);
        QFileInfo qfi(plugin_path);
        if (qfi.exists() && qfi.isFile())
        {
            QPluginLoader loader(plugin_path);
            QObject * possiblePlugin = loader.instance();
            if(possiblePlugin)
            {
                InterfaceType* plugin = qobject_cast<InterfaceType*>(possiblePlugin);
                if(plugin)
                {
                    BaseType* ptr = plugin->create_plugin(parent);
                    return ptr;
                }
                else
                {
                    QString err;
                    QTextStream ss(&err);
                    ss <<  "Not a plugin: "<< loader.errorString();
                    THROW_EXCEPTION_INFO(err)
                }
            }
            else
            {
                PLUGIN_LOADING_FAILURE_INFO
                THROW_EXCEPTION_INFO(err)
            }
        }
        else
        {
            QString err;
            QTextStream ss(&err);
            ss <<  QObject::tr("Plugin ")<< plugin_path << QObject::tr(" not found. \n");
            ss << QObject::tr(" Representative problems:\n")
               << QObject::tr(" (1) The plugin is not located in the right directory, check directory. \n")
               << QObject::tr(" (2) The plugin is not generated before use, the user should make sure the proper built type (debug/release) is chosen.\n");
            THROW_EXCEPTION_INFO(err)
        }
    }

private:

    /**
     * @brief get_dynamodex_assets_root_dir
     * @return path where file dynamodex_root_anchor_a580999553368079 located.
     */
    static QString get_dynamodex_assets_root_dir();

private:

    static int SIGNATURE_WIDTH;
    static std::default_random_engine rd_generator_;
};

}



#endif // INSTAGENTCOMMON_H
