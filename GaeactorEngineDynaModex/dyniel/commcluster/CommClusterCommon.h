#ifndef COMMCLUSTERCOMMON_H
#define COMMCLUSTERCOMMON_H

#include <QString>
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

#include "commcluster_export_globals.h"

#define CMMCLSTR_PLUGIN_LOADING_FAILURE_INFO \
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

#define CMMCLSTR_THROW_EXCEPTION_INFO(INFO)    \
{ \
        cmmstk::CommClusterCommon::throw_message_error(INFO); \
        cmmstk::CommClusterExcpetion excep(INFO, __LINE__, __FUNCTION__, __FILE__); \
        throw excep;\
} \
 \



namespace cmmstk {


class COMMCLUSTER_EXPORT CommClusterExcpetion: public std::exception
{
protected:
    QString msg_;
public:
    explicit CommClusterExcpetion(const QString& message,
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
    }

    virtual ~CommClusterExcpetion() throw (){}
    virtual const char* what() const throw ()
    {
        return msg_.toStdString().c_str();
    }
    const QString what_happened() const throw()
    {
        return msg_;
    }
};

class COMMCLUSTER_EXPORT CommClusterCommon
{
public:

    static void bytearray2intbits(const QByteArray& ba, std::vector<int>& intbits);
    static void intbits2bytearray(const std::vector<int>& intbits, QByteArray& ba);
    
    static void intbits_copy(const std::vector<int>& from_int_bits, std::vector<int>& to_int_bits);
    static void floatbits_copy(const std::vector<float>& from_float_bits, std::vector<float>& to_float_bits);

    /**
     * @brief sum_snr
     * sum up all snrs/sinrs
     * @param snrs
     */
    static double sum_snrs(const std::vector<double>& snrs);
    static double sum_sinrs(const std::vector<double>& sinrs);

    /**
     * the snr should be greater than 30
     * if the snr is greater than 30, the correction is a random number between 20~30
    */
    static double canonical_snr_correction(const double& snr);

    static void resize_intbits_if_not_equal_size(const std::size_t& n, std::vector<int>& ref_bits);
    static void resize_floatbits_if_not_equal_size(const std::size_t& n, std::vector<float>& ref_bits);

    static QString get_plugins_dir(const QString& plugin_category_name);
    static QString get_plugins_path(const QString &plugin_full_name);
    static QString get_plugins_json_path(const QString &plugin_full_name);
    static QString get_plugin_type(const QString &plugin_full_name);

    static QJsonObject read_json_file_object(const QString& path);
    static void write_json_file_object(const QString& path, QJsonObject obj);

    static QString jsonobject_to_string(const QJsonObject& jo);
    static QJsonObject string_to_jsonobject(const QString& str);

    static void throw_message_error(const QString &errmsg);

    template<typename InterfaceType, typename BaseType>
    static BaseType* get(const QString& plugin_name, QObject* parent)
    {
        const QString plugin_path = get_plugins_path(plugin_name);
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
                    CMMCLSTR_THROW_EXCEPTION_INFO(err)
                }
            }
            else
            {
                CMMCLSTR_PLUGIN_LOADING_FAILURE_INFO
                CMMCLSTR_THROW_EXCEPTION_INFO(err)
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
            CMMCLSTR_THROW_EXCEPTION_INFO(err)
        }
    }
};

}



#endif // COMMCLUSTERCOMMON_H
