#ifndef HeightEventCOMMON_H
#define HeightEventCOMMON_H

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

#include "HeightEvent_export_globals.h"

#define HeightEvent_PLUGIN_LOADING_FAILURE_INFO \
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

#define HeightEvent_THROW_EXCEPTION_INFO(INFO)    \
{ \
        hgtevt::HeightEventCommon::throw_message_error(INFO); \
        hgtevt::HeightEventExcpetion excep(INFO, __LINE__, __FUNCTION__, __FILE__); \
        throw excep;\
} \
 \



namespace hgtevt {


class HeightEvent_EXPORT HeightEventExcpetion: public std::exception
{
protected:
    QString msg_;
public:
    explicit HeightEventExcpetion(const QString& message,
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

    virtual ~HeightEventExcpetion() throw (){}
    virtual const char* what() const throw ()
    {
        return msg_.toStdString().c_str();
    }
    const QString what_happened() const throw()
    {
        return msg_;
    }
};

class HeightEvent_EXPORT HeightEventCommon
{
public:

    static QString get_plugins_absolute_dir();
    static QString get_plugins_dir(const QString& plugin_category_name);
    static QString get_plugins_path(const QString &plugin_full_name);
    static QString get_HeightEvent_json_path(const QString &plugin_full_name);

    static QJsonObject read_json_file_object(const QString& path);
    static void write_json_file_object(const QString& path, QJsonObject obj);

    static QJsonObject string_to_json_object(QString s);
    static QString json_object_to_string(QJsonObject jo, bool compact);
    static QJsonArray string_to_json_array(QString string);
    static QString json_array_to_string(QJsonArray qja, bool compact = true);

    /**
     * @brief compute_bigcircle_distance
     * @param lon1, in degree
     * @param lat1, in degree
     * @param lon2, in degree
     * @param lat2, in degree
     * @return distance in meters
     */
    static double compute_bigcircle_distance_in_meters(double lon1, double lat1, double lon2, double lat2);

    static double compute_geo_distance(double lon1, double lat1, double alt1, double lon2, double lat2, double alt2);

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
                    HeightEvent_THROW_EXCEPTION_INFO(err)
                }
            }
            else
            {
                HeightEvent_PLUGIN_LOADING_FAILURE_INFO
                HeightEvent_THROW_EXCEPTION_INFO(err)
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
            HeightEvent_THROW_EXCEPTION_INFO(err)
        }
    }
};

}



#endif // HeightEventCOMMON_H
