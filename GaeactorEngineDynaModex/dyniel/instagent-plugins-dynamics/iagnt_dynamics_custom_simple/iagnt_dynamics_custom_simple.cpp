#include "iagnt_dynamics_custom_simple.h"
#include "InstagentWaypointPack.h"
#include <AosKernelCommon.h>
#include <QJsonDocument>
#include <QThread>

iagnt_dynamics_custom_simple::iagnt_dynamics_custom_simple(QObject *parent)
    : iagnt::DynamicsBase(parent)
    , m_webSocket(new QWebSocket("", QWebSocketProtocol::VersionLatest))
    , m_reconnectTimer(new QTimer())
{
    load_config_from_json(this->native_plugin_name_);

    m_reconnectThread = new QThread();

    // connect websocket signals
    connect(m_webSocket, &QWebSocket::connected, this, &iagnt_dynamics_custom_simple::onConnected, Qt::UniqueConnection);
    connect(m_webSocket, &QWebSocket::disconnected, this, &iagnt_dynamics_custom_simple::onDisconnected, Qt::UniqueConnection);
    connect(m_webSocket, &QWebSocket::textMessageReceived, this, &iagnt_dynamics_custom_simple::onTextMessageReceived, Qt::UniqueConnection);
    connect(m_webSocket, &QWebSocket::binaryMessageReceived, this, &iagnt_dynamics_custom_simple::onBinaryMessageReceived, Qt::UniqueConnection);


    //connect(this, &iagnt_dynamics_custom_simple::trigger_send_spee_changed_sig, this, &iagnt_dynamics_custom_simple::trigger_send_spee_changed_slot, Qt::QueuedConnection);

    // connect reconnection timer
    connect(m_reconnectTimer, &QTimer::timeout, this, &iagnt_dynamics_custom_simple::reconnect);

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

iagnt_dynamics_custom_simple::~iagnt_dynamics_custom_simple()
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

iagnt::DynamicsBase *iagnt_dynamics_custom_simple::create_plugin(QObject *parent)
{
    iagnt_dynamics_custom_simple* t(new iagnt_dynamics_custom_simple(parent));
    return t;
}

void iagnt_dynamics_custom_simple::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_custom_simple::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

    qDebug()<<" "<<this->plugin_default_settings();
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();
    this->ws_url_ = dynSettings["serverUrl"].toString();

    auto initpos = dynSettings["initpos"].toArray();

    if(initpos.size() == 6)
    {
        this->cur_lon_ = initpos.at(0).toDouble();
        this->cur_lat_ = initpos.at(1).toDouble();
        this->cur_alt_ = initpos.at(2).toDouble();

        this->cur_roll_ = initpos.at(3).toDouble();
        this->cur_pitch_ = initpos.at(4).toDouble();
        this->cur_azimuth_ = initpos.at(5).toDouble();
    }


    // open websocket connection
    m_reconnectThread->start();
    //    qDebug() << "iagnt_dynamics_custom_simple initalize "<<this->ws_url_<<" "<<this->sat_keyedname_;
}

void iagnt_dynamics_custom_simple::finalize()
{
    iagnt::DynamicsBase::finalize();
}

void iagnt_dynamics_custom_simple::onConnected()
{
    m_reconnectTimer->stop();

    // convert the query json object to string

    QJsonArray js;
    js.append(this->cur_lon_.load());
    js.append(this->cur_lat_.load());
    js.append(this->cur_alt_.load());
    js.append(this->cur_roll_.load());
    js.append(this->cur_pitch_.load());
    js.append(this->cur_azimuth_.load());
    QJsonObject posobj;
    posobj.insert("position",js);
    // convert the query json object to string
    QJsonDocument doc(posobj);
    auto query_str = doc.toJson(QJsonDocument::Compact);
    qDebug() << "WebSocket connected to send position str"<<query_str;
    // send the query string to the server
    m_webSocket->sendTextMessage(query_str);
}

void iagnt_dynamics_custom_simple::onDisconnected()
{
    qDebug() << "WebSocket disconnected";
    m_reconnectTimer->start();
}

void iagnt_dynamics_custom_simple::onTextMessageReceived(QString message)
{
    // e.g. format
    // ["satkeyedname", lon, lat, alt,roll,pitch,yaw]
    // convert the message to json array
    QString messagetmp = message.remove(QRegExp("\\s+"));

    auto obj = aos::AosKernelCommon::string_to_json_object(message);
    //qDebug() << "Message received:" << message <<" | "<<messagetmp<<" | "<<obj;
    if(obj.contains("val") && obj.value("val").isArray())
    {
        auto msg = obj.value("val").toArray();
        if (msg.size() < 6) {
            qDebug() << "Invalid Text message format " << message;
            return;
        }

        this->lon_prev_.store(this->cur_lon_);
        this->lat_prev_.store(this->cur_lat_);
        this->hgt_prev_.store(this->cur_alt_);

        this->roll_prev_.store(this->cur_roll_);
        this->pitch_prev_.store(this->cur_pitch_);
        this->azimuth_prev_.store(this->cur_azimuth_);

        // get the lon, lat, alt
        this->cur_lon_ = msg.at(0).toDouble();
        this->cur_lat_ = msg.at(1).toDouble();
        this->cur_alt_ = msg.at(2).toDouble();

        this->cur_roll_ = msg.at(3).toDouble();
        this->cur_pitch_ = msg.at(4).toDouble();
        this->cur_azimuth_ = msg.at(5).toDouble();
    }
    else
    {
        qDebug() << "Invalid Text message format " << message << "";
    }
}

void iagnt_dynamics_custom_simple::onBinaryMessageReceived(QByteArray message)
{
    qDebug() << "Binary Message received:" << message;
    if (message.size() < sizeof(double)*6) {
        qDebug() << "Invalid Binary message format `" << message << "`";
        return;
    }
    char* by = message.data();
    double * dptr = reinterpret_cast<double *>(by);

    this->lon_prev_.store(this->cur_lon_);
    this->lat_prev_.store(this->cur_lat_);
    this->hgt_prev_.store(this->cur_alt_);

    this->roll_prev_.store(this->cur_roll_);
    this->pitch_prev_.store(this->cur_pitch_);
    this->azimuth_prev_.store(this->cur_azimuth_);

    // get the lon, lat, alt
    this->cur_lon_ = *(dptr++);
    this->cur_lat_ = *(dptr++);
    this->cur_alt_ = *(dptr++);

    this->cur_roll_ = *(dptr++);
    this->cur_pitch_ = *(dptr++);
    this->cur_azimuth_ = *(dptr++);

}

void iagnt_dynamics_custom_simple::reconnect()
{
    m_webSocket->open(QUrl(this->ws_url_));
    qDebug() << "iagnt_dynamics_custom_simple Reconnecting "<<this->ws_url_;
}

void iagnt_dynamics_custom_simple::trigger_send_spee_changed_slot()
{

}

QJsonObject iagnt_dynamics_custom_simple::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_custom_simple::update_runtime_major_waypoints(const QJsonObject &wpkjo)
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

void iagnt_dynamics_custom_simple::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_custom_simple::step(double &lon,
                                        double &lat,
                                        double &hgt,
                                        int &ref,
                                        double &roll,
                                        double &pitch,
                                        double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" "<<std::endl;
    }

    lon = this->cur_lon_;
    lat = this->cur_lat_;
    hgt = this->cur_alt_;
    ref = 0;


    roll = this->cur_roll_;
    pitch = this->cur_pitch_;
    azimuth = this->cur_azimuth_;
}

void iagnt_dynamics_custom_simple::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->cur_lon_;
    lat = this->cur_lat_;
    hgt = this->cur_alt_;
    ref = 0;
}

void iagnt_dynamics_custom_simple::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->cur_roll_;
    pitch = this->cur_pitch_;
    azimuth = this->cur_azimuth_;
}

void iagnt_dynamics_custom_simple::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->lon_prev_;
    lat = this->lat_prev_;
    hgt = this->hgt_prev_;
    ref = 0;
}

void iagnt_dynamics_custom_simple::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->roll_prev_;
    pitch = this->pitch_prev_;
    azimuth = this->azimuth_prev_;
}

void iagnt_dynamics_custom_simple::quit()
{
}
