#ifndef AOSKERNELCOMMON_H
#define AOSKERNELCOMMON_H

#include "aos_kernel_global.h"
#include "rapidjson/pointer.h"
#include "aos_kernel_core_global.h"
#include <armadillo>
#include "aosk_core_export_global.h"
#include "aos_kernel_global_json_suffix.h"

namespace aos {

class AOS_KERNEL_CORE_EXPORT AosKernelException: public std::exception
{
protected:
    QString msg_;
public:
    explicit AosKernelException(const QString& message,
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

    virtual ~AosKernelException() throw (){}
    virtual const char* what() const throw ()
    {
           return msg_.toStdString().c_str();
    }
    const QString what_happened() const throw()
    {
        return msg_;
    }
};

#define THROW_EXCEPTION_INFO(INFO)    \
{ \
    aos::AosKernelCommon::throw_message_error(INFO); \
    aos::AosKernelException excep(INFO, __LINE__, __FUNCTION__, __FILE__); \
    throw excep;\
}

#define CATCH_EXCEPTION_INFO  \
    std::cout \
    << "[ERROR] FATAL ERROR:" \
    << e.what_happened().toStdString() \
    << std::endl; \
    auto path = QString("./appdump/exception_thrown_%1.txt").arg(aos::AosKernelCommon::generate_signature()); \
    aos::AosKernelCommon::write_text_file(path, e.what_happened());

#define PLUGIN_LOADING_FAILURE_INFO \
QString err;\
QTextStream ss(&err);\
ss << QObject::tr("Failed to load plugin: `" )\
   << plugin_path\
   << QObject::tr("` Several reasons might cause this issue: ") << endl\
   << QObject::tr(" (1) Some pure virtual functions might not be implemented in plugin. ") << endl\
   << QObject::tr(" (2) The related JSON file should be meet the RFC 8259 standard as JSON input, format syntax issues may fail the plugin loading. ") << endl\
   << QObject::tr(" (3) Use Dependency Walker to check the plugin for dependencies, some dependant dll might be missing in reachable directory. ") << endl\
   << QObject::tr(" (4) The Plugins and its caller should build with the same build configuration (release/debug, except on Unix-like systems)") << endl\
   << QObject::tr(" (5) The Plugins and its caller should build with the same major version and minor/patch version equal or smaller than application minor/patch version of Qt") << endl\
   << QObject::tr(" (6) You can also set QT_DEBUG_PLUGINS=1 in the launch environment of the application to get more verbose debugging information about plugin loading.") << endl\
   << QObject::tr(" (7) If the caller used an old version of Qt dll/so/dynlib's (e.g. QtCore.dll, QtWidget) of old versions usually after an old Qt deployment, delete the old deployment and retry.") << endl\
    ;\




class AOS_KERNEL_CORE_EXPORT Profiler {
public:
    Profiler(bool silent = false)
        : silent_(silent) {
        timer_.start();
    }
    qint64 tok_in_nanosec() {
        return timer_.nsecsElapsed();
    }
    double freq_in_hz() {
        return 1.0e9 / (static_cast<double>(tok_in_nanosec()));
    }
    ~Profiler(){
        this->elapsed_ = (1.0E9) / static_cast<double>(timer_.nsecsElapsed());
        if (!silent_) {
            std::cout << "Freq:" << this->elapsed_ << "(Hz)" << std::endl;
        }
    }

private:
    static QElapsedTimer timer_;
    qint64 elapsed_;
    bool silent_ = false;
};

//class AOS_KERNEL_CORE_EXPORT CborParcelHelper {

//public:

//    static void build_cbor_parcel(QByteArray& cparcel,
//                                  QByteArray engine_name,
//                                  QByteArrayList frames);

//    static void parse_cbor_parcel(const QByteArray &cparcel,
//                                  QByteArray &engine_name,
//                                  QByteArrayList &frames,
//                                  qint64& timestamp);

//};

class CheckSumBase;
class AOS_KERNEL_CORE_EXPORT AosKernelCommon
{

public:

    AosKernelCommon();

    static void throw_message_error(const QString &errmsg);

    static const QString get_root_dir();
    static const QString get_apps_dir();
    static const QString get_installer_dir();
    static const QString get_aos_kernel_plugin_dir();
    static const QString get_aos_kernel_plugin_path(const QString& plugin_full_name);
    static const QString get_aos_kernel_plugin_json_path(const QString& plugin_full_name);
    static const QJsonObject get_aos_kernel_plugin_json_object(const QString& plugin_full_name);
    static QString get_aos_engine_json_path(const QString& canonical_engine_name);
    static const QJsonObject get_aos_engine_json_object(const QString& canonical_engine_name);
    static const QString get_aos_engine_keyed_name(const QJsonObject& enginejo);

    static void get_aos_refport_key_and_default_value(QString& refportkey, quint16& port);

    /**
     * @brief get_layouts_dir
     * @param subdirname, e.g. callinggroups
     * @return
     */
    static QString get_layouts_dir(const QString& subdirname);

    /**
     * @brief get_layout_path_callinggroups
     * @param layoutname
     * e.g names enumerated in aos_kernel_global_callinggroup_layouts.h
     * @return
     */
//    static QString get_layout_path_callinggroups(const QString& layoutname);

    /**
     * @brief get_engine_path_by_engine_keyed_name
     * 给定engine的关键名称，可能会得到一个engine的路径列表
     * 如果操作符合最佳实践，那么最后典型的返回结果是列表中只有一个元素engine path结果
     * @param engine_keyed_name
     * @return
     */
    static const QStringList get_engine_paths_by_engine_keyed_name(const QString& engine_keyed_name);

    static const QStringList get_aos_plugins_name_list();
    static const QStringList get_aos_plugins_name_list(PluginType mt);
    static const QStringList get_filenames_in_dir(const QString& dir, QStringList filter_extensions);
    static const QStringList get_filenames_in_dir_recursively(const QString& dir, QStringList filter_extensions);
    /**
     * @brief get_directories_in_dir_recursively
     * 获取包含文件扩展名文件所在的路径
     * @param dir
     * @param filter_entensions
     * @return
     */
    static const QStringList get_directories_in_dir_recursively(const QString& dir, QStringList filter_entensions);

    static const QString get_local_hgt_dir();

    static const QJsonObject get_aos_kernel_plugin_config(const QString& plugin_full_name);

    static void replace_string_in_file(const QString& filepath, const QString& one, const QString& another);

    static QString get_canonical_name(QString path, QString extension);

    /**
     * @brief get_filedir_by_filepath
     * e.g.
     * filepath: I:/aOS-kernel/bin/win64/release/installer/oem/oem_settings.json
     * filedir : I:/aOS-kernel/bin/win64/release/installer/oem
     * @param filepath
     * @param ok, if the returned value is a good dir, otherwise false
     * @return filedir
     */
    static QString get_filedir_by_filepath(const QString& filepath, bool& ok);

    static const QString get_functor_state_template_path();
    static const QJsonObject get_functor_state_template_object();

    static const QString get_kernel_template_path();
    static const QJsonObject get_kernel_template_object();

    static const QString get_backend_service_template_path();
    static const QJsonObject get_backend_service_template_object();

    static const QString get_kernel_missions_template_path();
    static const QJsonObject get_kernel_missions_template_object();

    static const QJsonObject get_system_kernel_info_object();
    static const QJsonObject get_system_statepack_object();
    static const QJsonObject get_system_statepack_extras_object();
    static const QJsonObject get_location0_statepack_object();
    static const QJsonObject get_locationn_statepack_object();
    static const QJsonObject get_posatt_rt_statepack_object();

    static const QString get_function_template_path(aos::FunctionTemplateType ftt);
    static const QJsonObject get_function_template_object(aos::FunctionTemplateType ftt);

    static const QString get_calling_plan_default_path();
    static QJsonObject get_calling_plan_default_object();

    static const QString get_calling_dto_default_path();
    static QJsonObject get_calling_dto_default_object();

    static QJsonObject get_calling_sugar_precheck_common_results_object();

    static const QString get_cflx_temporary_template_path();
    static QJsonObject get_cflx_temporary_template_object();

    static const QString get_kernel_configvar_default_template_path();
    static QJsonObject get_kernel_configvar_default_template_object();

    static const QJsonObject get_calling_plan_mode_by_change_object(QStringList state_pack_aliases_as_triggers);
    static const QJsonObject get_calling_plan_mode_by_freq_object();
    static const QJsonObject get_calling_plan_mode_finitely_object();

//    static const QString get_i18n_settings_path();
//    static const QJsonObject get_i18n_settings_object();
//    static void set_i18n_settings_object(QJsonObject i18nobj);

    static const QString get_i18n_settings_dir();
    static const QString get_i18n_settings_filename();

    static const QString shrink_string(QString large_string);

    static QJsonDocument read_json_file(QIODevice *file);
    static QJsonDocument read_json_file(const QString& path);

    static QString json_object_to_string(QJsonObject qjo, bool compact = true);
    static QJsonObject string_to_json_object(QString string);

    static QString json_array_to_string(QJsonArray qja, bool compact = true);
    static QJsonArray string_to_json_array(QString string);

    static QString read_text_file(const QString& path);
    static void write_text_file(const QString& path, const QString& text);

    static QJsonObject read_json_file_object(const QString& path);
    static void write_json_file_object(const QString& path, QJsonObject obj);

    static PluginType get_plugin_type(const QString& plugin_name);
    static const QString get_plugin_type(const PluginType& plugin_name);

    static const QString build_plugin_name(const PluginType plugin_name, const QString& suffix_name);

    static const QString plural_form(const QString source);
    static const QString singular_form(const QString source);

    static QJsonObject load_kernel_app_version_json();
    static void save_kernel_app_version_json(QJsonObject verjo);
    static QString build_kernel_app_version_string();
    static void load_kernel_app_version_data(int& major,
                                              int& minor,
                                              int& patch,
                                              int& build,
                                              QString& build_head);
    static void save_kernel_app_version_data(int major,
                                             int minor,
                                             int patch,
                                             int build);
    static QString build_kernel_app_version_string(const QString& appname);
    static QString build_kernel_product_string();

    static QString generate_signature();
    static QString generate_random_string(const int length);
    static QString generate_random_string_wider(const int length);
    static QString generate_random_string_core(const int length, const QString& possibleCharacters);

    /**
     * @brief reseed_random_engine
     * Under Windows 7, the randomness could not be garanteed, thus reseed another non-repeated integer
     * will improve the randomness
     * @param iseed
     */
    static void reseed_random_engine(uint32_t iseed);
    static qint32 generate_random_positive_integer();
    static bool generate_random_bool();


    static bool match_regex(const QString &qre, const QString &qstr);
    static QStringList extract_all_matches(const QString& qre, const QString& qstr);

    /**
     *
     */
    /**
     * @brief extract_all_match_groups
     *
     * e.g. ^([\w-]+)_(\d+x\d+)\.(\w+)$ has three groups, and will return 4 results,
     * namely:
     * whole match: flight-speed-increment_64x64.png
     *   1st group: flight-speed-increment -- as the canonical name
     *   2nd group: 64x64 -- as the icon size
     *   3rd group: png -- as the icon format extension
     *
     * @param rgx, the regular expression
     * @param sbj, the subject string
     * @return
     */
    static QStringList extract_all_match_groups(const QString& rgx, const QString& sbj);

    static QString get_numeric_regex(bool match_nan = false);

    /**
     * @brief read_numerics extract all numeric values in line
     * @param line
     * @return
     */
    static QVector<double> read_numerics(QString line);

    static QString read_one_line(QTextStream& in, bool& good);
    static QVector<double> read_numeric_vector(QTextStream& in, bool& good);

    /**
     * @brief replace_url 将str中的原有的URL参数更新为url，会考虑127.0.0.1和localhost转换问题
     * @param str
     * @param urlold
     * @param urlnew
     * @return
     */
    static QString replace_url(QString str, QString urlold, QString urlnew);

    /**
     * @brief merge_vec
     * 融合向量，如果不存在则添加
     * @param to
     * @param from
     */
    static void merge_vec(QVector<QByteArray>& to,
                          const QByteArray& from);
    static void merge_vec(QVector<QByteArray>& to,
                          const QVector<QByteArray>& from);
    /**
     * @brief merge_map
     * 融合图数据，可以复写，将from_key/from_value融合到to表示的map中
     * @param to
     * @param from_key
     * @param from_value
     * @param overwrite_value
     */
    static void merge_map(aos::ParameterValueMap& to,
                          const QByteArray& from_key,
                          const QByteArray& from_value,
                          const bool overwrite_value);
    static void merge_map(aos::ParameterValueMap& to,
                          const aos::ParameterValueMap& from,
                          const bool overwrite_value);


    static QString ints_to_string(QList<int> ints);
    static QVector<int> string_to_ints(QString s);

    static QByteArray int_to_bytearray(int i, unsigned width);
    static QByteArray uint_to_bytearray(uint i, unsigned width);
    static QByteArray int64_to_bytearray(qint64 i, unsigned width);
    static QByteArray uint64_to_bytearray(quint64 i, unsigned width);
    static QByteArray float_to_bytearray(float f);
    static QByteArray double_to_bytearray(double d);

    /**
     * @brief bytearray_to_int64
     * 要先验的知道ba就是一个整数，ba不能是浮点数
     * @param ba
     * @return
     */
    static qint64 bytearray_to_int64(QByteArray ba);

    /**
     * @brief bytearray_to_int32
     * 要先验的知道ba就是一个整数，ba不能是浮点数
     * @param ba
     * @return
     */
    static qint32 bytearray_to_int32(QByteArray ba);

    /**
     * @brief bytearray_to_uint64
     * 要先验的知道ba就是一个整数，ba不能是浮点数
     * @param ba
     * @return
     */
    static quint64 bytearray_to_uint64(QByteArray ba);

    /**
     * @brief bytearray_to_uint32
     * 要先验的知道ba就是一个整数，ba不能是浮点数
     * @param ba
     * @return
     */
    static quint32 bytearray_to_uint32(QByteArray ba);

    /**
     * @brief bytearray_to_double
     * 要先验的知道ba就是一个浮点数, double/float皆可，ba不能是整数
     * @param ba
     * @return
     */
    static double bytearray_to_double(QByteArray ba);

    /**
     * @brief bytearray_to_float
     * 要先验的知道ba就是一个浮点数，ba不能是整数
     * @param ba
     * @return
     */
    static float bytearray_to_float(QByteArray ba);

    static QJsonArray stringlist_to_json_array(QStringList sl);
    static QJsonArray ints_to_json_array(QList<int> ints);
    static QList<int> json_array_to_ints(QJsonArray intsja);
    static QByteArray json_array_to_bytearray(QJsonArray ja);
    static QStringList json_array_to_stringlist(QJsonArray ja);

    static int jvd2i(QJsonValue jv, double default_value = 0.0);

    static QJsonArray doubles_to_json_array(QVector<double> doubles);
    static QVector<double> json_array_to_doubles(QJsonArray doublesja);

    static QByteArrayList json_array_to_bytearrayhexlist(QJsonArray ja);
    static QJsonArray bytearrayhexlist_to_json_array(QByteArrayList bal);
    static QStringList bytearraylist_trimmed_to_hexstringlist(QByteArrayList bal);

    static QStringList bytearraylist_to_hexstringlist(QByteArrayList bal);
    static QByteArrayList hexstringlist_to_bytearraylist(QStringList sl);

    static QByteArrayList bytearraylist_to_hexbytearraylist(QByteArrayList bal);
    static QByteArrayList hexbytearraylist_to_bytearraylist(QByteArrayList hbal);

    static QStringList bytearraylist_to_simplestringlist(QByteArrayList bal);
    static QByteArrayList simplestringlist_to_bytearraylist(QStringList sl);
    static QByteArrayList json_array_to_bytearraysimplelist(QJsonArray ja);
    static QJsonArray bytearraysimplelist_to_json_array(QByteArrayList bal);

    static QByteArray reverse_bytearray(QByteArray qba);

    // value to bytearray

    static QByteArray to_bytearray(quint8 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}
    static QByteArray to_bytearray(quint16 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}
    static QByteArray to_bytearray(quint32 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}
    static QByteArray to_bytearray(quint64 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}

    static QByteArray to_bytearray(qint8 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}
    static QByteArray to_bytearray(qint16 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}
    static QByteArray to_bytearray(qint32 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}
    static QByteArray to_bytearray(qint64 i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}

    static QByteArray to_bytearray(bool i) {
        return i ? to_bytearray(static_cast<quint8>(1)) : to_bytearray(static_cast<quint8>(0)) ;
    }

    static QByteArray to_bytearray(float i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}
    static QByteArray to_bytearray(double i) {return QByteArray(reinterpret_cast<char*>(&i), sizeof (i));}

    // bytearray to value
    static quint8 to_valueu8(QByteArray ba) {quint8 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}
    static quint16 to_valueu16(QByteArray ba) {quint16 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}
    static quint32 to_valueu32(QByteArray ba) {quint32 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}
    static quint64 to_valueu64(QByteArray ba) {quint64 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}

    static qint8 to_value8(QByteArray ba) {qint8 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}
    static qint16 to_value16(QByteArray ba) {qint16 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}
    static qint32 to_value32(QByteArray ba) {qint32 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}
    static qint64 to_value64(QByteArray ba) {qint64 i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}

    static quint8 to_valueb(QByteArray ba) {bool i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}

    static float to_valuef(QByteArray ba) {float i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}
    static double to_valued(QByteArray ba) {double i = 0;memcpy(&i, ba.data(), sizeof (i));return i;}

    static double numeric_to_double(QByteArray ba, aos::ParamDataType type);

    static bool hex_equal_number_str(QByteArray hex, QString val_str);
    static bool hex_equal_integer_str(QByteArray hex, QString val_str);

    static bool is_json_object(QString subject);
    static bool is_json_array(QString subject);
    static bool is_json_file(const QString& path, QString& error);

    static void from_url(QUrl url, QString& protocol, QString& host, int& port);
    static QUrl to_url(const QString& scheme, const QString& host, const int& port);

    static QString pointer_to_string(const void* pointer);

    static int recursive_json_count(QJsonValue jv);

    static QString clean_string_escaping(QString s);

    /**
     * @brief start_process_aoskernel
     * @param process, if nullptr then detach start process
     * @param detached
     * @return true if good start, otherwise false
     */
    static bool start_process_aoskernel(QProcess* process);

    /**
     * @brief start_process_aoskernel_detached
     * start aos kernel aos.exe in detached way
     * @return started id;
     */
    static qint64 start_process_aoskernel_detached();

    /**
     * @brief start_process_mantle
     * @param process
     * @param argument
     * @return true if good start, otherwise false
     */
    static bool start_process_mantle(QString argument);

    static void start_process_detached(const QString& app_name, QString argument = aos::EMPTY_STR);

    static void start_process_frama();

    static void start_process_aostage();

    static void start_process_mantler();

    static void start_process_instancebook();

    static void start_process_instancestage(const QString& insbookfilepath);

    static void start_process_npc();

    static void start_process_npcstage(const QString& npcstagefilepath);

    static void start_process_aos();

    static void event_loop_sleep(int msec);

    static aos::InstantiatorType extract_instantiator_type(const QString& name);

    static bool autherized_run();

    /**
     * @brief safe_progress_indicator
     * pgrss_cntr keeps incrementing infinitely, total_workload adjust the overall progressing
     * percentage result quasi-linearly
     * @param pgrss_cntr
     * @param total_workload
     * @return
     */
    static double safe_progress_indicator(int pgrss_cntr, int total_workload);


    /**
     * @brief pagination
     * @param list 要分页的数据列表
     * @param page 第几页（从第1页开始，若小于等于0，则默认为1）
     * @param size 每页多少元素(不得小于10，否则会默认单页50个元素，且翻到第1页)
     * @param pele 当前页面元素数量
     * @param tele 总元素数量
     * @param npgs 总页数
     * @return
     */
    template<typename T>
    static QList<T> pagination(QList<T> list, int& page, int size, int& pele, int& tele, int& npgs) {
        if (size <= 1 || page <= 0) {
            auto page0 = 1;
            auto list0 = pagination<T>(list, page0, 20, pele, tele, npgs);
            page = page0;
            return list0;
        }

        tele = list.size();
        // 所有元素数量小于一个整页，直接返回list
        if(tele <= size) {
            pele = tele;
            npgs = 1;
            return list;
        } else {
            if (tele % size == 0) {
                npgs = tele / size;
            } else {
                npgs = tele / size + 1;
            }
            // 整页大小小于所有元素数量，开始做分页
            if (page * size <= tele) {
                auto start = (page - 1) * size;
                pele = size;
                return list.mid(start, size);
            } else {
                auto newpage = tele / size + 1;
                pele = tele % size;
                auto start = (newpage - 1) * size;
                return list.mid(start, pele);
            }
        }
    }

    /**
     * @brief total_pages
     * @param list 要分页的数据列表
     * @param size 每页多少元素(不得小于10，否则会默认单页50个元素，且翻到第1页)
     * @return 总页数
     */
    template<typename T>
    static int total_pages(QList<T> list, int size) {
        auto nele = list.size();
        if (size <= 1) {
            return nele;
        }
        auto eqxn = nele / size;
        auto mdls = nele % size;
        return mdls == 0 ? eqxn : eqxn + 1;
    }

    static arma::vec stdv2v(const std::vector<double>& v);
    static arma::vec3 stdv2v3(const std::vector<double>& v);
    static std::vector<double> v2stdv(const arma::vec& v);
    static arma::vec3 v2v3(const arma::vec& v);
    static std::vector<double> v32stdv(const arma::vec3& v);
    static arma::vec v32v(const arma::vec3& v);

    /**
     * @brief createMask,
     *
     * reference:
     * https://stackoverflow.com/questions/8011700/how-do-i-extract-specific-n-bits-of-a-32-bit-unsigned-integer-in-c
     * If you want bits 12 to 16, call the function and then simply & (logical AND) r with your number N
     * r = create_bits_mask(12,16);
     * unsigned result = r & N;
     *
     * @param a
     * @param b
     * @return
     */
    static unsigned create_bits_mask(unsigned a, unsigned b)
    {
       unsigned r = 0;
       if (a>b) return r;
       for (unsigned i=a; i<=b; i++)
           r |= 1 << i;
       return r;
    }
    static unsigned create_bit_mask(unsigned a) {
        return create_bits_mask(a, a);
    }

    /**
     * https://www.geeksforgeeks.org/position-of-rightmost-set-bit/
     */
    static int right_most_setbit(int num) {
        int size = sizeof (num) * 8;
        int pos = 1;
        // counting the position of first set bit
        for (int i = 0; i < size; i++) {
            if (!(num & (1 << i)))
                pos++;
            else
                break;
        }
        return pos;
    }

    static quint32 right_most_setbit(quint32 num) {
        int size = sizeof (num) * 8;
        quint32 pos = 1;
        // counting the position of first set bit
        for (int i = 0; i < size; i++) {
            if (!(num & (1 << i)))
                pos++;
            else
                break;
        }
        return pos;
    }

    static quint32 right_most_setbit(quint64 num) {
        int size = sizeof (num) * 8;
        quint32 pos = 1;
        quint64 numberToMove = 1;
        // counting the position of first set bit
        for (int i = 0; i < size; i++) {
            if (!(num & (numberToMove << i)))
                pos++;
            else
                break;
        }
        return pos;
    }

    /**
     * @brief bitmask_extract, 使用bitmask获取整数值
     * @param bitmask，位掩码
     * @param number，从number获取
     * @return
     */
    static int bitmask_extract(int bitmask, int number) {
        int r = bitmask & number;
        int right_most = right_most_setbit(bitmask);
        return r >> (right_most - 1);
    }

    static quint32 bitmask_extract(quint32 bitmask, quint32 number) {
        quint32 r = bitmask & number;
        quint32 right_most = right_most_setbit(bitmask);
        return r >> (right_most - 1);
    }

    static quint64 bitmask_extract(quint64 bitmask, quint64 number) {
        quint64 r = bitmask & number;
        quint64 right_most = right_most_setbit(bitmask);
        return r >> (right_most - 1);
    }

    static int bitmask_extract(QByteArray bitmask, QByteArray number) {
//        Q_ASSERT(bitmask.size() == number.size());
        switch (bitmask.size()) {
        case 1: {
            quint8 u8b = aos::AosKernelCommon::to_valueu8(bitmask);
            quint8 u8v = aos::AosKernelCommon::to_valueu8(number);
            int r = aos::AosKernelCommon::bitmask_extract(u8b, u8v);  // logical AND to extract value
            return r;
        }
        case 2: {
            quint16 u16b = aos::AosKernelCommon::to_valueu16(bitmask);
            quint16 u16v = aos::AosKernelCommon::to_valueu16(number);
            int r = aos::AosKernelCommon::bitmask_extract(u16b, u16v);  // logical AND to extract value
            return r;
        }
        case 3: {
            quint32 u27b = 0; memcpy(&u27b, bitmask.data(), 3);
            quint32 u27v = 0; memcpy(&u27v, number.data(), 3);
//                aos::AosKernelCommon::bit_extracted()
            int r = aos::AosKernelCommon::bitmask_extract(u27b, u27v);  // logical AND to extract value
            return r;
        }
        case 4: {
            quint32 u32b = aos::AosKernelCommon::to_valueu32(bitmask);
            quint32 u32v = aos::AosKernelCommon::to_valueu32(number);
            int r = aos::AosKernelCommon::bitmask_extract(u32b, u32v);  // logical AND to extract value
            return r;
        }
        case 8: {
            quint64 u64b = aos::AosKernelCommon::to_valueu64(bitmask);
            quint64 u64v = aos::AosKernelCommon::to_valueu64(number);
            int r = aos::AosKernelCommon::bitmask_extract(u64b, u64v);
            return r;
        }
        default: {
            // bitmask只接受字节数为1、2、3、4、8的标记位
            THROW_EXCEPTION_INFO(QObject::tr("Bitmask only accept 1, 2, 3, 4 or 8 bytes of mask."))
        }
        }
    }

    /**
     * @brief bitmask_load, 使用bitmask将value的值加载到number上
     * @param number，修改目标值
     * @param bitmask，位掩码
     * @param value，将要加载的值
     * @return
     */
    static int bitmask_load(int number, int bitmask, int value) {
        // load value to bitmask
        int right_most = right_most_setbit(bitmask);
        bitmask = bitmask >> (right_most - 1);
        bitmask = bitmask & value;
        bitmask = bitmask << (right_most - 1);
        // use bitmask to load data to number
        number = number | bitmask;
        return number;
    }

    static QByteArray bitmask_load(QByteArray number, QByteArray bitmask, QByteArray value) {
        Q_ASSERT(number.size() == bitmask.size());
        Q_ASSERT(bitmask.size() == value.size());
        int size = bitmask.size();
        int r = 0;
        switch (size) {
        case 1: {
            quint8 u8b = aos::AosKernelCommon::to_valueu8(bitmask);
            quint8 u8v = aos::AosKernelCommon::to_valueu8(value);
            quint8 u8n = aos::AosKernelCommon::to_valueu8(number);
            r = aos::AosKernelCommon::bitmask_load(u8n, u8b, u8v);
            break;
        }
        case 2: {
            quint16 u16b = aos::AosKernelCommon::to_valueu16(bitmask);
            quint16 u16v = aos::AosKernelCommon::to_valueu16(value);
            quint16 u16n = aos::AosKernelCommon::to_valueu16(number);
            r = aos::AosKernelCommon::bitmask_load(u16n, u16b, u16v);
            break;
        }
        case 3: {
            quint32 u27b = 0; memcpy(&u27b, bitmask.data(), 3);
            quint32 u27v = 0; memcpy(&u27v, value.data(), 3);
            quint32 u27n = 0; memcpy(&u27n, number.data(), 3);
             r = aos::AosKernelCommon::bitmask_load(u27n, u27b, u27v);
             break;
        }
        case 4: {
            quint32 u32b = aos::AosKernelCommon::to_valueu32(bitmask);
            quint32 u32v = aos::AosKernelCommon::to_valueu32(value);
            quint32 u32n = aos::AosKernelCommon::to_valueu32(number);
            r = aos::AosKernelCommon::bitmask_load(u32n, u32b, u32v);
            break;
        }
        case 8: {
            quint64 u64b = aos::AosKernelCommon::to_valueu64(bitmask);
            quint64 u64v = aos::AosKernelCommon::to_valueu64(value);
            quint64 u64n = aos::AosKernelCommon::to_valueu64(number);
            r = aos::AosKernelCommon::bitmask_load(u64n, u64b, u64v);
            break;
        }
        default: {
            // bitmask只接受字节数为1、2、3、4、8的标记位
            THROW_EXCEPTION_INFO(QObject::tr("Bitmask only accept 1, 2, 4 or 8 bytes of mask."))
            break;
        }
        }
        return QByteArray(reinterpret_cast<const char*>(&r), size);
    }

    /**
     * @brief bitspan_mark
     * @param bitmask
     * @param start_index, return the start bit index
     * e.g.
     * 00001110(BE), start_index = 1 return 'bit1~bit3'
     * 00001111(BE), start_index = 0 return 'bit0~bit3'
     * 00001100(BE), start_index = 2 return 'bit2~bit3'
     * 00100000(BE), start_index = 5 return 'bit5'
     * @return bit%1 for 1bit mark, bit%1~bit%2 for multiple bit mark
     */
    static QString bitspan_mark(QByteArray bitmask, int& start_index);

    static QByteArray bits2bytes(const QBitArray bits);

    static QByteArray to_bytearray(qint64 i0, int width) {
        switch (width) {
        case 1: {
            qint8 i = static_cast<qint8>(i0);
            return QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        }
        case 2: {
            qint16 i = static_cast<qint16>(i0);
            return QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        }
        case 3: {
            qint32 i = static_cast<qint32>(i0);
            QByteArray qba(reinterpret_cast<const char*>(&i), 3);
            return qba.rightJustified(width, 0);
        }
        default:
        case 4: {
            qint32 i = static_cast<qint32>(i0);
            return QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        }
        case 5:
        case 6:
        case 7:{
            qint64 i = static_cast<qint64>(i0);
            QByteArray qba(reinterpret_cast<const char*>(&i), width);
            return qba.rightJustified(width, 0);
        }
        case 8: {
            qint64 i = static_cast<qint64>(i0);
            return QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        }
        }
    }

    /**
     * @brief bit_extracted
     *
     * Function to extract k bits from p position
     * and returns the extracted value as integer
     * @param number
     * @param k
     * @param p
     * @return
     */
    static unsigned bit_extracted(unsigned number, unsigned k, unsigned p)
    {
        return (((1 << k) - 1) & (number >> (p - 1)));
    }
    static unsigned bit_masked(unsigned number, unsigned from, unsigned to)
    {
        return bit_extracted(number, to - from  + 1, from);
    }

    /**
     * @brief get_real_index
     * @param index, 可能会是负数，此时需要将索引转换为正确索引
     * @param length
     * @return
     */
    static int get_real_index(const int index, const int length);

    template<typename InterfaceType, typename BaseType>
    static BaseType* get(const QString& plugin_name, QObject* parent)
    {
        const QString plugin_path = get_aos_kernel_plugin_path(plugin_name);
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
                    /*释放 instance 创建的实例，不然一直会存在多一个该插件的实例*/
//                    delete possiblePlugin;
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


    static PluginTypeTypeToName plugin_type_helper();
    static PluginTypeNameToType plugin_type_helper2();

    static QString firmnetwork_settings_to_string(QJsonObject settings);

    /**
     * @brief get_function_backend_settings 获取函数网络配置内容
     * @param function 参考的函数名称、Firmnetwork配置
     * @return func_name, fmnwk plugin, fmnwk settings, lnk plugin, lnk settings (Using BackEndSettingsOrder to index)
     */
    static std::tuple<QString, QString, QJsonObject, QString, QJsonObject> get_function_backend_settings(const QString& function);

private:

    const static QString log_instance_name;

    const static QString APP_NAME_;
    const static QString AOS_PLUGIN_SUFFIX_;
    static PluginTypeTypeToName plugin_type_type_to_name_;
    static PluginTypeNameToType plugin_type_name_to_type_;
    static PluginNextLevelHelper plugin_next_level_helper_;

    static std::default_random_engine rd_generator_;
//    static ParamDataTypeHelper parameter_data_type_helper_;
//    static ParamDataTypeHelper2 parameter_data_type_helper2_;

};

class JsonSuffixIO {

public:

    static QString build_key_jos(QString key) {
        return QString("%1%2").arg(key, json_object_string_suffix);
    }

    static QString build_key_jas(QString key) {
        return QString("%1%2").arg(key, json_array_string_suffix);
    }

    static QString build_key_jvs(QString key) {
        return QString("%1%2").arg(key, json_value_string_suffix);
    }

    /**
     * @brief loadjo
     * @param jo_parent, which may contains `key` like, jo_parent[key]
     * @param key
     * @return
     */
    static QJsonObject loadjo(QJsonObject jo_parent, QString key) {
        if (jo_parent.contains(key)) {
            if (jo_parent[key].isObject()) {
                return jo_parent[key].toObject();
            } else {
                return QJsonObject();
            }
        } else if (jo_parent.contains(build_key_jos(key))) {
            auto jstr = jo_parent[build_key_jos(key)].toString();
            auto jo = aos::AosKernelCommon::string_to_json_object(jstr);
            return jo;
        } else {
            return QJsonObject();
        }
    }

    static QJsonArray loadja(QJsonObject jo_parent, QString key) {
        if (jo_parent.contains(key)) {
            if (jo_parent[key].isArray()) {
                return jo_parent[key].toArray();
            } else {
                return QJsonArray();
            }
        } else if (jo_parent.contains(build_key_jas(key))) {
            auto jstr = jo_parent[build_key_jas(key)].toString();
            auto ja = aos::AosKernelCommon::string_to_json_array(jstr);
            return ja;
        } else {
            return QJsonArray();
        }
    }

    static QJsonValue loadjv(QJsonObject jo_parent, QString key) {
        if (jo_parent.contains(key)) {
            return jo_parent[key];
        } else if (jo_parent.contains(build_key_jvs(key))) {
            auto jstr = jo_parent[build_key_jvs(key)].toString();
            auto jo = aos::AosKernelCommon::string_to_json_object(jstr);
            return jo[aos::json_value_general_key_in_json];
        } else {
            return QJsonValue();
        }
    }

    /**
     * @brief savejo
     * save jo to jo_parent as jo_parent[key] = jo
     * @param jo_parent
     * @param key
     * @param jo
     */
    static void savejo(QJsonObject& jo_parent0, QString key, QJsonObject jo) {
        if (key.trimmed().isEmpty()) {
            return;
        }
        QJsonObject jo_parent = jo_parent0;
        jo_parent[key] = jo;
        jo_parent[build_key_jos(key)] = aos::AosKernelCommon::json_object_to_string(jo);
        jo_parent0 = jo_parent;
    }

    static void saveja(QJsonObject& jo_parent0, QString key, QJsonArray ja) {
        if (key.trimmed().isEmpty()) {
            return;
        }
        QJsonObject jo_parent = jo_parent0;
        jo_parent[key] = ja;
        jo_parent[build_key_jas(key)] = aos::AosKernelCommon::json_array_to_string(ja);
        jo_parent0 = jo_parent;
    }

    static void savejv(QJsonObject& jo_parent0, QString key, QJsonValue jv) {
        if (key.trimmed().isEmpty()) {
            return;
        }
        QJsonObject jo_parent = jo_parent0;
        jo_parent[key] = jv;
        QJsonObject jo;
        jo[aos::json_value_general_key_in_json] = jv;
        jo_parent[build_key_jvs(key)] = aos::AosKernelCommon::json_object_to_string(jo);
        jo_parent0 = jo_parent;
    }
};

// end declaration of AosKernelCommon

//class JsonValidator {

//public:
//    static void validate(ValidationType type, const QJsonValue subject);
//private:
//    static void validate_core(const QString path, const QJsonValue qjv);
//};

class AOS_KERNEL_CORE_EXPORT CallingSugarKeyLabelHelper {

public:

    static QMap<aos::CallingFuncLabel, QString> func_labels();
    static QString func_label_display(aos::CallingFuncLabel cfl);
    static aos::CallingFuncLabel func_label_key(const QString& display);

    static bool is_label_for_arm(aos::CallingFuncLabel cfl);
    static bool is_label_for_disarm(aos::CallingFuncLabel cfl);

private:

    static void init_func_labels_if_empty();

private:

    // func label display
    static QMap<aos::CallingFuncLabel, QString> func_labels_;

    // values below should refere to view in file $(instdir)/data/options/FuncLabels.json
    enum specail_calling_sugar_labels {
        specail_calling_sugar_label_arm = 22,     // arm
        specail_calling_sugar_label_disarm = 23   // disarm
    };

};

class AOS_KERNEL_CORE_EXPORT SensingMediaLabelHelper {

public:

    static QMap<aos::SensingMediaLabelType, QString> sensingmedia_labels();
    static QString sensingmedia_label_display(aos::SensingMediaLabelType cfl);
    static aos::SensingMediaLabelType sensingmedia_label_key(const QString& display);

private:

    static void init_sensingmedia_labels_if_empty();

private:

    // sensingmedia label display
    static QMap<aos::SensingMediaLabelType, QString> sensingmedia_labels_;

};

class AOS_KERNEL_CORE_EXPORT CallingSugarCallingFreqHelper {

public:

    static QMap<aos::CallingSugarCallingFreq, QString> calling_freqs();
    static QString calling_freq_display(aos::CallingSugarCallingFreq cfl);
    static aos::CallingSugarCallingFreq calling_freq_key(const QString& display);

private:

    static void init_calling_freq_if_empty();

private:

    // func label display
    static QMap<aos::CallingSugarCallingFreq, QString> calling_freqs_;

};


}


#endif // AOSKERNELCOMMON_H
