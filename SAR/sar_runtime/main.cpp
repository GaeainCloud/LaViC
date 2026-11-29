#include <QCoreApplication>
#include "settingsconfig.h"
#include "gaeactor_comm_interface.h"
#include "loghelper.h"
#include "GaeaComm.h"

#include "SARRuntimeService.h"

int main(int argc, char *argv[])
{

    QCoreApplication a(argc, argv);

    // int i;
    // std::cin >> i;

    log_service::LogHelper::instance("MPAR-Service")->initLog("MPAR-Service");
#if 0
    QString groupname ="default";
    QString commservicename = QCoreApplication::applicationName();
    commservicename += "_"+groupname;

    SettingsConfig::getInstance().setGroupname(groupname);
    gaeactorcomm::GaeactorComm::getInstance().init(commservicename.toStdString().c_str());
#else

    QString groupname="default";
    switch (argc)
    {
    case 2:
    {
        groupname = a.arguments().at(1);
    }
    break;
    default:
        break;
    }

    SettingsConfig::getInstance().setGroupname(groupname);
    gaeactorcomm::GaeactorComm::getInstance().init(SettingsConfig::getInstance().getCommserviceName().c_str());

    auto get_redis_base_log_dir_channel=[]()
    {
        return "gaeactor_hub_manager_"+SettingsConfig::getInstance().getTopicChannelFormat("base_log_dir");
    };
    std::string redis_base_log_dir;
    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),redis_base_log_dir) && !redis_base_log_dir.empty())
    {
        std::stringstream ss;
        ss<<SettingsConfig::getInstance().getCommserviceName()<<" get from redis update base_log_dir "<<redis_base_log_dir<<"\n";
        TRACE_LOG_PRINT_EX2(ss);
        std::cout<<ss.str();
        SettingsConfig::getInstance().set_base_log_dir(QString::fromStdString(redis_base_log_dir));
    }
#endif


    SARRuntimeService sar_runtime_se;
    sar_runtime_se.init_service();


    sar_runtime_se.set_base_dir(QString::fromStdString(redis_base_log_dir));

    // sar::SARCore sar;
    // sar.init();

    // // 卫星高度视为景中心距离
    // double sar_hgt = 600000.0; // km

    // // // 构造目标列表
    // std::vector<arma::vec3> targets;
    // targets.push_back(arma::vec3{-50, 0, 1});
    // targets.push_back(arma::vec3{-50, +1000, 1});
    // targets.push_back(arma::vec3{+100, +100, 1});
    // targets.push_back(arma::vec3{0, 0, 1});
    // arma::mat arleighburker;
    // // arleighburker.load("ArleighBurkeClassDestroyer_diffraction_projection_points.txt", arma::raw_ascii);

    // sar.update(sar_hgt, targets, arleighburker);

    // std::cout << "test sar exec.\n";
    // 读取： ArleighBurkeClassDestroyer_diffraction_projection_points.txt
    // 每一行都是一个偏移量x和y，以及散射点

    // 需要填满targets数组
//    std::vector<arma::vec3> targets;
//    std::ifstream f("ArleighBurkeClassDestroyer_diffraction_projection_points.txt");
//    if (f.is_open()) {
//        std::string line;
//        while (std::getline(f, line)) {
//            std::istringstream iss(line);
//            double x, y, z;
//            if (!(iss >> x >> y >> z)) { break; } // error
//            targets.push_back(arma::vec3{x, y, z});
//        }
//        f.close();
//        sar.update(sar_hgt, targets);
//    }


    return a.exec();
}
