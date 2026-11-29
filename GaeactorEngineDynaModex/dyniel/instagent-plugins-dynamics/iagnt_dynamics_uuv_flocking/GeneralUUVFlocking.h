#ifndef GENERALUUVFLOCKING_H
#define GENERALUUVFLOCKING_H

#include <QObject>
#include <QTimer>
#include <armadillo>
#include <memory>


class GeneralUUVFlocking : public QObject
{
    Q_OBJECT
public:
    explicit GeneralUUVFlocking(QObject *parent = nullptr);
    void init(int flock_num);
    void init_first_position(const arma::mat& fposition);
    void update_center_position(double x, double y);

    void step(int& i);

    arma::vec get_target_position(int idx);
    double get_target_speed(int idx);
signals:

private slots:
    void slot_global_timeout();

private:
    std::shared_ptr<QTimer> m_global_timer;

    arma::vec Cu;
    arma::vec Cv;
    arma::vec Cr;

    int flocking_num;

    int d;
    double radius;
    int flockweight1;
    int flockweight2;
    int flockNormMax;
    int tanNorMax;
    int NormMax;
    int ChaseMax;
    arma::mat Center;
    int XSIZE;
    int YSIZE;

    arma::vec radiuserror;
    arma::vec sumradiuserror;

    double radiuskp;
    double radiuski;

    arma::vec speed;
    arma::vec dangle;
    arma::vec taou;
    arma::vec taor;

    arma::vec outu;
    arma::vec outv;
    arma::vec outr;

    arma::vec outphi;

    arma::vec first_outphi;

    arma::vec realu;
    arma::vec realv;
    arma::vec realr;
    arma::vec realphi;
    arma::vec realvx;
    arma::vec realvy;

    arma::mat Position;

    arma::mat Velocity;
    arma::mat CirVel;
    arma::mat NorVel;
    arma::mat FlockVel;
    arma::mat ChaseVel;
    arma::vec posdirection;
    arma::vec nowradius;

    double randnum;
    double ukp;
    double uki;
    double ukd;
    int umaxsum;

    double rkp;
    double rki;
    double rkd;
    int rmaxsum;

    arma::vec uolderr;
    arma::vec uerr;
    arma::vec usumerr;
    arma::vec rolderr;
    arma::vec rerr;
    arma::vec rsumerr;

    int addnum;

    // tmp
    // int total_step;
    double deltaT;

};

#endif // GENERALUUVFLOCKING_H
