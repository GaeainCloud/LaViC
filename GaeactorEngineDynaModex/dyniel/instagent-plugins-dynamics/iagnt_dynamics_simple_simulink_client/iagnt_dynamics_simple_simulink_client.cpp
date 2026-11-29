#include "iagnt_dynamics_simple_simulink_client.h"
#include "InstagentWaypointPack.h"
#include <QHostAddress>

iagnt_dynamics_simple_simulink_client::iagnt_dynamics_simple_simulink_client(QObject *parent)
    : iagnt::DynamicsBase(parent)
    , tcpSocket_(new QTcpSocket(this))
    , serverPort_(0)
{
    load_config_from_json(this->native_plugin_name_);
    
    connect(tcpSocket_, &QTcpSocket::connected, this, [this]() {
        qDebug() << "Connected to server";
    });
    
    connect(tcpSocket_, &QTcpSocket::disconnected, this, [this]() {
        qDebug() << "Disconnected from server";
    });
    
    connect(tcpSocket_, &QTcpSocket::readyRead, this, [this]() {
        QByteArray data = tcpSocket_->readAll();
        processReceivedData(data);
    });
    
    connect(tcpSocket_, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::errorOccurred),
            this, [this](QAbstractSocket::SocketError error) {
        qDebug() << "Socket error:" << error << tcpSocket_->errorString();
    });
}

iagnt_dynamics_simple_simulink_client::~iagnt_dynamics_simple_simulink_client()
{
    disconnectFromServer();
    delete tcpSocket_;
}

iagnt::DynamicsBase *iagnt_dynamics_simple_simulink_client::create_plugin(QObject *parent)
{
    iagnt_dynamics_simple_simulink_client* t(new iagnt_dynamics_simple_simulink_client(parent));
    return t;
}

void iagnt_dynamics_simple_simulink_client::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_simple_simulink_client::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();
    
    // Read TCP server configuration
    serverAddress_ = dynSettings["tcpServer"].toString();
    serverPort_ = dynSettings["tcpPort"].toInt();
    
    if (!serverAddress_.isEmpty() && serverPort_ > 0) {
        connectToServer();
    }
}

void iagnt_dynamics_simple_simulink_client::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_simple_simulink_client::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_simple_simulink_client::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);

        if (use_correction) {
            // 使用修正量
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }

    }

}

void iagnt_dynamics_simple_simulink_client::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_simple_simulink_client::step(double &lon,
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
    double yawt = 0.0;

    this->prev_lon_ = this->current_lon_;
    this->prev_lat_ = this->current_lat_;
    this->prev_hgt_ = this->current_hgt_;
    this->prev_ref_ = this->current_ref_;

    this->prev_roll_ = this->current_roll_;
    this->prev_pitch_ = this->current_pitch_;
    this->prev_azimuth_ = this->current_azimuth_;

//    some_model.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);
//    this->agent()->set_speed(some_model.get_speed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_simple_simulink_client::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_simple_simulink_client::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_simple_simulink_client::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_simple_simulink_client::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_simple_simulink_client::quit()
{
    disconnectFromServer();
}

void iagnt_dynamics_simple_simulink_client::connectToServer()
{
    if (tcpSocket_->state() == QAbstractSocket::ConnectedState) {
        return;
    }
    
    if (serverAddress_.isEmpty() || serverPort_ == 0) {
        qWarning() << "Server address or port not set";
        return;
    }
    
    tcpSocket_->connectToHost(serverAddress_, serverPort_);
}

void iagnt_dynamics_simple_simulink_client::disconnectFromServer()
{
    if (tcpSocket_->state() == QAbstractSocket::ConnectedState) {
        tcpSocket_->disconnectFromHost();
    }
}

void iagnt_dynamics_simple_simulink_client::sendCommand(const QByteArray& command)
{
    if (tcpSocket_->state() != QAbstractSocket::ConnectedState) {
        qWarning() << "Not connected to server";
        return;
    }
    
    tcpSocket_->write(command);
    tcpSocket_->flush();
}

void iagnt_dynamics_simple_simulink_client::processReceivedData(const QByteArray& data)
{
    if (data.size() % sizeof(double) != 0) {
        qWarning() << "Invalid double array data size";
        return;
    }
    
    const double* doubleData = reinterpret_cast<const double*>(data.constData());
    int count = data.size() / sizeof(double);
    
    // QVector<double> receivedDoubles(count);
    // for (int i = 0; i < count; ++i) {
    //     receivedDoubles[i] = doubleData[i];
    // }

    if(count >= 9){
        this->current_lon_ = doubleData[0];
        this->current_lat_ = doubleData[1];
        this->current_hgt_ = doubleData[2];

        this->current_pitch_ = doubleData[6];
        this->current_roll_ = doubleData[7];
        this->current_azimuth_ = doubleData[8];
    }
    
    // qDebug() << "Received double array:" << receivedDoubles;
}

void iagnt_dynamics_simple_simulink_client::sendDoubleArray(const QVector<double>& data)
{
    if (tcpSocket_->state() != QAbstractSocket::ConnectedState) {
        qWarning() << "Not connected to server";
        return;
    }
    
    const char* rawData = reinterpret_cast<const char*>(data.constData());
    int byteSize = data.size() * sizeof(double);
    
    tcpSocket_->write(rawData, byteSize);
    tcpSocket_->flush();
}

void iagnt_dynamics_simple_simulink_client::testDoubleArrayCommunication()
{
    QVector<double> testData = {1.1, 2.2, 3.3, 4.4, 5.5};
    qDebug() << "Sending test double array:" << testData;
    sendDoubleArray(testData);
}


QList<int> iagnt_dynamics_simple_simulink_client::get_modes() const
{
    /**
     *
    enum WorkingMode
    {
        EjectTakeOff = 0,
        ReturnCarrier = 1,
        Loitering = 2,
        GoAround = 3,
        NewHeading = 20,
        NewHeadings = 21,
        PolygonHeadings = 22,
        ChangePlatformParams = 31,
        AttachedIdle = 999
    };

     *
     */
    QList<int> r;
    r << 0
      << 1
      << 2
      << 3
      << 20
      << 21
      << 22
      << 31
      << 32
      << 999;
    return r;
}

bool iagnt_dynamics_simple_simulink_client::prepare_mode(int mode, QJsonObject pjo)
{
    auto extract_params_in_pjo = [](QJsonObject pjo) -> std::vector<double> {
        std::vector<double> r;
        auto paramsja = pjo["params"].toArray();
        for (auto j = 0, nj = paramsja.size(); j < nj; ++j) {
            r.push_back(paramsja.at(j).toDouble());
        }
        return r;
    };

    auto extract_perform_rightnow = [](QJsonObject pjo) -> bool {
        auto immd = pjo["immediately"].toBool(false);
        return immd;
    };

    if (get_modes().contains(mode)) {

        // 获得参数列表
        auto params = extract_params_in_pjo(pjo);
        auto immd = extract_perform_rightnow(pjo);
        {
            QVector<double> vertices;
            for(auto param: params){
                vertices.append(param);
            }
            sendDoubleArray(vertices);
        }
        auto ret = 0;  // <some-model>.shiftMode(mode, params, immd); // cbaircraft_.shiftMode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_simple_simulink_client::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_simple_simulink_client::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_simple_simulink_client::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_simple_simulink_client::get_current_mode()
{
    return 0;//<some-model>.getMode(); // ;cbaircraft_.getMode();
}
