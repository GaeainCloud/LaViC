#include "iagnt_dynamics_satclient.h"
#include "InstagentWaypointPack.h"
#include <QJsonDocument>
#include <QThread>

iagnt_dynamics_satclient::iagnt_dynamics_satclient(QObject *parent)
    : iagnt::DynamicsBase(parent)
    , m_webSocket(new QWebSocket("", QWebSocketProtocol::VersionLatest))
    , m_reconnectTimer(new QTimer())
{
    load_config_from_json(this->native_plugin_name_);

    m_reconnectThread = new QThread();

    // connect websocket signals
    connect(m_webSocket, &QWebSocket::connected, this, &iagnt_dynamics_satclient::onConnected, Qt::UniqueConnection);
    connect(m_webSocket, &QWebSocket::disconnected, this, &iagnt_dynamics_satclient::onDisconnected, Qt::UniqueConnection);
    connect(m_webSocket, &QWebSocket::textMessageReceived, this, &iagnt_dynamics_satclient::onTextMessageReceived, Qt::UniqueConnection);
    connect(m_webSocket, &QWebSocket::binaryMessageReceived, this, &iagnt_dynamics_satclient::onBinaryMessageReceived, Qt::UniqueConnection);


    connect(this, &iagnt_dynamics_satclient::trigger_send_spee_changed_sig, this, &iagnt_dynamics_satclient::trigger_send_spee_changed_slot, Qt::QueuedConnection);

    // connect reconnection timer
    connect(m_reconnectTimer, &QTimer::timeout, this, &iagnt_dynamics_satclient::reconnect);

    // 创建一个定时器，并将其移动到工作线程
    this->moveToThread(m_reconnectThread);
    m_webSocket->moveToThread(m_reconnectThread);
    m_reconnectTimer->moveToThread(m_reconnectThread);

    m_reconnectTimer->setInterval(5000);
    connect(m_reconnectThread, &QThread::started, [&](){
        qDebug() << "m_reconnectThread started...";

        m_webSocket->open(QUrl(this->ws_url_));
        m_reconnectTimer->start();

    });
}

iagnt_dynamics_satclient::~iagnt_dynamics_satclient()
{
    if(m_webSocket)
    {
        m_webSocket->deleteLater();
    }

    if(m_reconnectTimer)
    {
        m_reconnectTimer->deleteLater();
    }

    if(m_reconnectThread)
    {
        m_reconnectThread->deleteLater();
    }
}

iagnt::DynamicsBase *iagnt_dynamics_satclient::create_plugin(QObject *parent)
{
    iagnt_dynamics_satclient* t(new iagnt_dynamics_satclient(parent));
    return t;
}

void iagnt_dynamics_satclient::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_satclient::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

    qDebug()<<" "<<this->plugin_default_settings();
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();
    this->ws_url_ = dynSettings["serverUrl"].toString();
    this->sat_keyedname_ = dynSettings["satKeyedName"].toString();
    this->sat_inst_id_ = dynSettings["satInstanceId"].toString();
    this->sat_timestamp = dynSettings["satTimestamp"].toString();


    this->query_json["messagecode"] = 1;
    this->query_json["satKeyedName"] = this->sat_keyedname_;
    this->query_json["satInstanceId"] = this->sat_inst_id_;
    this->query_json["satTimestamp"] = this->sat_timestamp;

    // open websocket connection
    m_reconnectThread->start();
//    qDebug() << "iagnt_dynamics_satclient initalize "<<this->ws_url_<<" "<<this->sat_keyedname_;
}

void iagnt_dynamics_satclient::finalize()
{
    iagnt::DynamicsBase::finalize();
}

void iagnt_dynamics_satclient::onConnected()
{
    m_reconnectTimer->stop();

    // convert the query json object to string
    QJsonDocument doc(this->query_json);
    auto query_str = doc.toJson(QJsonDocument::Compact);
    qDebug() << "WebSocket connected to send query str"<<query_str;
    // send the query string to the server
    m_webSocket->sendTextMessage(query_str);
}

void iagnt_dynamics_satclient::onDisconnected()
{
    qDebug() << "WebSocket disconnected";
    m_reconnectTimer->start();
}

void iagnt_dynamics_satclient::onTextMessageReceived(QString message)
{
    // qDebug() << "Message received:" << message;
    // e.g. format
    // ["satkeyedname", lon, lat, alt]
    // convert the message to json array
    auto msg = QJsonDocument::fromJson(message.toUtf8()).array();
    if (msg.size() < 4) {
        qDebug() << "Invalid message format `" << message << "`";
        return;
    }
    // get the satkeyedname
    auto satkeyedname = msg.at(0).toString();
    if (satkeyedname != this->sat_keyedname_) {
        qDebug() << "Mismatched satkeyedname received" << satkeyedname << " vs " << this->sat_keyedname_;
        return;
    }

    this->lon_prev_ = this->sat_lon_;
    this->lat_prev_ = this->sat_lat_;
    this->hgt_prev_ = this->sat_alt_;

    // get the lon, lat, alt
    this->sat_lon_ = msg.at(1).toDouble();
    this->sat_lat_ = msg.at(2).toDouble();
    this->sat_alt_ = msg.at(3).toDouble();
}

void iagnt_dynamics_satclient::onBinaryMessageReceived(QByteArray message)
{
    // qDebug() << "Binary Message received:" << message;
}

void iagnt_dynamics_satclient::reconnect()
{
    m_webSocket->open(QUrl(this->ws_url_));
    qDebug() << "iagnt_dynamics_satclient Reconnecting "<<this->ws_url_<<" "<<this->sat_keyedname_;
}

void iagnt_dynamics_satclient::trigger_send_spee_changed_slot()
{
    QJsonObject speed_json;
    speed_json["messagecode"] = 2;
    speed_json["speed_dt"] = (INT32)this->m_one_second_sim_step_second;
    speed_json["speed_freq_interval"] = (INT32)this->m_step_interval;
    speed_json["dt"] = this->agent()->runtime_delta_t();

    // convert the query json object to string
    QJsonDocument doc(speed_json);
    auto speed_json_str = doc.toJson(QJsonDocument::Compact);
    qDebug() << "WebSocket send speed changed"<<speed_json_str;
    // send the query string to the server
    m_webSocket->sendTextMessage(speed_json_str);
}

QJsonObject iagnt_dynamics_satclient::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_satclient::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

//    Q_UNUSED(wpkjo);
//    auto lon_corr = 0.0;
//    auto lat_corr = 0.0;
//    auto hgt_corr = 0.0;

//    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

//    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
//        auto wpjo0 = wpja.at(j).toObject();
//        iagnt::InstagentWaypointEx wp;
//        wp.from_json_object(wpjo0);

//        if (use_correction) {
//            // 使用修正量
//            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
//        }

//    }

}

void iagnt_dynamics_satclient::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_satclient::step(double &lon,
                                    double &lat,
                                    double &hgt,
                                    int &ref,
                                    double &roll,
                                    double &pitch,
                                    double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();

    uint64_t cur_one_second_sim_step_second = this->agent()->one_second_sim_step_second();
    if(cur_one_second_sim_step_second != m_one_second_sim_step_second)
    {
        m_one_second_sim_step_second = cur_one_second_sim_step_second;
        m_step_interval = this->agent()->step_interval();
        emit trigger_send_spee_changed_sig();
    }
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" "<<std::endl;
    }
    Q_UNUSED(dt);

//    Q_UNUSED(lon);
//    Q_UNUSED(lat);
//    Q_UNUSED(hgt);
//    Q_UNUSED(ref);

    lon = this->sat_lon_;
    lat = this->sat_lat_;
    hgt = this->sat_alt_;
    ref = 0;

    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}

void iagnt_dynamics_satclient::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->sat_lon_;
    lat = this->sat_lat_;
    hgt = this->sat_alt_;
    ref = 0;
}

void iagnt_dynamics_satclient::attitude(double &roll, double &pitch, double &azimuth)
{
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}

void iagnt_dynamics_satclient::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->lon_prev_;
    lat = this->lat_prev_;
    hgt = this->hgt_prev_;
    ref = 0;
}

void iagnt_dynamics_satclient::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    Q_UNUSED(roll);
    Q_UNUSED(pitch);
    Q_UNUSED(azimuth);
}

void iagnt_dynamics_satclient::quit()
{
}
