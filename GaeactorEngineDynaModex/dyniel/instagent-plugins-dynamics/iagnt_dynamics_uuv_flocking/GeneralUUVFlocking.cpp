#include "GeneralUUVFlocking.h"
#include <QDebug>

GeneralUUVFlocking::GeneralUUVFlocking(QObject *parent)
    : QObject{parent}
{
    m_global_timer = std::make_shared<QTimer>();
    connect(m_global_timer.get(), &QTimer::timeout, this, &GeneralUUVFlocking::slot_global_timeout);
}

void GeneralUUVFlocking::init(int flock_num)
{
    Cu = {0.9759, 0.0008, 0.0011, 0.4987};
    Cv = {0.9668, -0.0002, -0.0032, 0.1688};
    Cr = {0.9783, 0.00001, 0.0038, -0.1064};

    flocking_num = flock_num;
    // this->total_step = 6000;
    this->deltaT = 0.1;

    this->d = 2000;
    this->radius = 900;
    this->flockweight1 = 2000;
    this->flockweight2 = 100;
    this->flockNormMax = 120;
    this->tanNorMax = 80;
    this->NormMax = 280000;
    this->ChaseMax = 100;
#if (defined(_WIN32)||defined(_WIN64)) /* WINDOWS */
    this->Center = {{1500}, {7000}};
#else /* UNIX */
    this->Center = arma::mat(2, 1);
    this->Center(0, 0) = 1500;
    this->Center(1, 0) = 7000;
#endif
    this->XSIZE = 10;
    this->YSIZE = 10;

    this->radiuserror = arma::zeros<arma::vec>(flock_num);
    this->sumradiuserror = arma::zeros<arma::vec>(flock_num);
    this->radiuskp = 0.1;
    this->radiuski = 0;

    this->speed = arma::zeros<arma::vec>(flock_num);
    this->dangle = arma::zeros<arma::vec>(flock_num);
    this->taou = arma::zeros<arma::vec>(flock_num);
    this->taor = arma::zeros<arma::vec>(flock_num);

    this->outu = arma::zeros<arma::vec>(flock_num);
    this->outv = arma::zeros<arma::vec>(flock_num);
    this->outr = arma::zeros<arma::vec>(flock_num);

    this->outphi = {74.87, 29.88, 134.75, 148.61};
    this->first_outphi = outphi;

    this->realu = arma::zeros<arma::vec>(flock_num);
    this->realv = arma::zeros<arma::vec>(flock_num);
    this->realr = arma::zeros<arma::vec>(flock_num);
    this->realphi = arma::zeros<arma::vec>(flock_num);
    this->realvx = arma::zeros<arma::vec>(flock_num);
    this->realvy = arma::zeros<arma::vec>(flock_num);

    // int n = total_step;
    // this->datau = arma::zeros<arma::mat>(flock_num, n);
    // this->datav = arma::zeros<arma::mat>(flock_num, n);
    // this->datar = arma::zeros<arma::mat>(flock_num, n);
    // this->dataphi = arma::zeros<arma::mat>(flock_num, n);
    // this->dataspeed = arma::zeros<arma::mat>(flock_num, n);
    // this->datadangle = arma::zeros<arma::mat>(flock_num, n);
    // this->inRu = arma::zeros<arma::mat>(flock_num, n);
    // this->inRp = arma::zeros<arma::mat>(flock_num, n);

    this->Position = (arma::randu<arma::mat>(2, flock_num) - 0.5) * 1500 - 3000;
    // this->Position = {{-1500}, {-1500}};  // {{-2500, -2550, -2600}, {-3000, -3000, -3000}};
    // this->AllPos = arma::zeros<arma::mat>(2*flock_num, n);

    this->Velocity = arma::zeros<arma::mat>(2, flock_num);
    this->CirVel = arma::zeros<arma::mat>(2, flock_num);
    this->NorVel = arma::zeros<arma::mat>(2, flock_num);
    this->FlockVel = arma::zeros<arma::mat>(2, flock_num);
    this->ChaseVel = arma::zeros<arma::mat>(2, flock_num);
    this->posdirection = arma::zeros<arma::vec>(flock_num);
    this->nowradius = arma::zeros<arma::vec>(flock_num);
    // this->allradius = arma::zeros<arma::mat>(3, n);

    this->randnum = 0.5;
    this->ukp = 90;
    this->uki = 2.5;
    this->ukd = 0;
    this->umaxsum = 1000;
    this->rkp = 8;
    this->rki = 0;
    this->rkd = 200;
    this->rmaxsum = 1000;

    this->uolderr = arma::zeros<arma::vec>(flock_num);
    this->uerr = arma::zeros<arma::vec>(flock_num);
    this->usumerr = arma::zeros<arma::vec>(flock_num);
    this->rolderr = arma::zeros<arma::vec>(flock_num);
    this->rerr = arma::zeros<arma::vec>(flock_num);
    this->rsumerr = arma::zeros<arma::vec>(flock_num);

    this->addnum = 3;
    // this->AllGaplength = arma::zeros<arma::mat>(6, n);

    // m_global_timer->start(10);
}

void GeneralUUVFlocking::init_first_position(const arma::mat &fposition)
{
    this->Position = fposition;
}

void GeneralUUVFlocking::update_center_position(double x, double y)
{
    this->Center(0, 0) = x;
    this->Center(1, 0) = y;
}

void GeneralUUVFlocking::step(int& i)
{
    // if(i == 60){
    //     i = 60;
    //     // 有啥用呢？
    // }
    for(int j = 0; j < flocking_num; j++){
        arma::mat vel0(2,1);
        for(int k = 0; k < flocking_num; k++){
            if(j == k) continue;

            arma::mat x = Position.col(k) - Position.col(j);
            double d1 = this->d;
            double y1 = 0, y2 = 0;
            double normx = arma::norm(x);

            if(normx <= d1){
                y1 = std::pow((normx-d1)/d1, 2);
            }
            if(normx <= 2*d1){
                y2 = std::pow((normx-2*d1)/(2*d1), 2);
            }

            double y = flockweight1*y1+flockweight2*y2;
            vel0 = vel0 - y*x/normx;
        }

        this->FlockVel.col(j) = vel0;
        arma::mat positionerr = Center - Position.col(j);
        this->nowradius(j) = arma::norm(positionerr);
        arma::mat tmpperr(2,1);
        tmpperr(0,0)=positionerr(1,0);
        tmpperr(1,0)=-positionerr(0,0);
        this->CirVel.col(j)=tmpperr*tanNorMax/arma::norm(positionerr);

        static double radius1=0;
        if(j%2==1){

        } else {
            radius1 = this->radius;
        }
        this->radiuserror(j) = this->nowradius(j) - radius1;
        double radiusvel = this->radiuserror(j) * this->radiuskp;
        if(radiusvel > NormMax){
            radiusvel = NormMax;
        } else if(radiusvel < -NormMax){
            radiusvel = -NormMax;
        }

        this->NorVel.col(j) = positionerr*radiusvel/arma::norm(positionerr);
        this->ChaseVel.col(j) = this->CirVel.col(j) + this->NorVel.col(j);
        double normchase = arma::norm(ChaseVel.col(j));
        if(normchase > this->ChaseMax){
            this->ChaseVel.col(j) = this->ChaseMax*ChaseVel.col(j)/normchase;
        }
        this->Velocity.col(j) = this->ChaseVel.col(j) + this->FlockVel.col(j);

        arma::mat targetv = this->Velocity.col(j);
        double targetphi = std::atan(targetv(1,0)/targetv(0,0));
        if(targetv(0,0) < 0){
            targetphi=targetphi+arma::datum::pi;
        } else if(targetv(0,0) > 0 && targetv(1, 0) < 0){
            targetphi=targetphi+2*arma::datum::pi;
        }

        targetphi = targetphi*180/arma::datum::pi;
        double targetu0=arma::norm(targetv);
        double errphiu=std::abs(targetphi-this->realphi(j));

        if(errphiu > 180){
            errphiu=errphiu-360;
        } else if(errphiu < -180){
            errphiu=errphiu+360;
        }

        double targetu=targetu0*std::abs(180-std::abs(errphiu))/180;
        this->uerr(j) = targetu - this->realu(j);
        this->usumerr(j) = this->usumerr(j) + this->uerr(j);
        if(this->usumerr(j) > this->umaxsum){
            this->usumerr(j) = this->umaxsum;
        } else if(this->usumerr(j) < -this->umaxsum){
            this->usumerr(j) = -this->umaxsum;
        }

        if(this->realphi(j) > 340){
            this->realphi(j) = realphi(j);
            // ?
        }
        this->speed(j)=ukp*uerr(j)+uki*usumerr(j)+ukd*(uerr(j)-uolderr(j));
        uolderr(j)=uerr(j);

        if(this->speed(j) <= 0){
            speed(j)=0;
        }else if(this->speed(j) >= 2500){
            speed(j) = 2500;
        }

        this->rerr(j) = targetphi-realphi(j);
        if(rerr(j)>180){
            rerr(j)=rerr(j)-360;
        } else if(rerr(j)<-180){
            rerr(j)=rerr(j)+360;
        }

        this->rsumerr(j) = rsumerr(j)+rerr(j);
        if(rsumerr(j)>rmaxsum){
            rsumerr(j)=rmaxsum;
        } else if(rsumerr(j)<-rmaxsum){
            rsumerr(j)=-rmaxsum;
        }

        this->dangle(j) = rkp*rerr(j)+rki*rsumerr(j)+rkd*(rerr(j)-rolderr(j));
        rolderr(j)=rerr(j);
        if(dangle(j)<-218){
            dangle(j)=-218;
        } else if(dangle(j)>218){
            dangle(j)=218;
        }

        this->taou(j)=speed(j);
        this->taor(j)=dangle(j);

        this->outu(j)=Cu(0)*outu(j)+Cu(1)*outv(j)*outr(j)+Cu(2)*taou(j);
        this->outv(j)=Cv(0)*outv(j)+Cv(1)*outu(j)*outr(j)+Cv(2)*taor(j);
        this->outr(j)=Cr(0)*outr(j)+Cr(1)*outu(j)*outv(j)+Cr(2)*taor(j);

        this->outphi(j)=outphi(j)+deltaT*outr(j);
        if(outphi(j)>=360){
            outphi(j)=outphi(j)-360;
        } else if(outphi(j) <=-360){
            outphi(j)=outphi(j)+360;
        }

        arma::mat tmprandu = arma::randu(1,1);
        this->realu(j)=outu(j)+(tmprandu(0,0)-0.5)*randnum;
        arma::mat tmprandv = arma::randu(1,1);
        this->realv(j)=outv(j)+(tmprandv(0,0)-0.5)*randnum;
        arma::mat tmprandr = arma::randu(1,1);
        this->realr(j)=outr(j)+(tmprandr(0,0)-0.5)*randnum;

        arma::mat tmprand = arma::randu(1,1);
        this->realphi(j)=outphi(j) +(tmprand(0,0)-0.5)*randnum*0.5;
        if(realphi(j)>=360){
            realphi(j)=realphi(j)-360;
        } else if(realphi(j)<0){
            realphi(j)=realphi(j)+360;
        }

        this->realvx(j)=outu(j)*std::cos(outphi(j)*arma::datum::pi/180)-outv(j)*sin(outphi(j)*arma::datum::pi/180);
        this->realvy(j)=outu(j)*std::sin(outphi(j)*arma::datum::pi/180)+outv(j)*cos(outphi(j)*arma::datum::pi/180);

        arma::mat tmprealv(2,1);
        tmprealv(0,0)=realvx(j);
        tmprealv(1,0)=realvy(j);

        tmprand = arma::randu(2,1);
        arma::mat tt = tmprealv*deltaT; //+(tmprand-0.5)*randnum;
        this->Position.col(j)=Position.col(j)+tt;
    }
    i++;
}

arma::vec GeneralUUVFlocking::get_target_position(int idx)
{
    arma::vec result(3);
    if(this->Position.n_cols > idx && this->realphi.size() > idx){
        result(0) = this->Position(0, idx);
        result(1) = this->Position(1, idx);
        // unclockwise to clockwise
        double angle = this->realphi(idx);
        if(angle <= 90){
            angle = 90 - angle;
        } else if(angle > 90 && angle <= 360){
            angle = 450 - angle;
        }
        result(2) = angle;
    }
    return result;
}

double GeneralUUVFlocking::get_target_speed(int idx)
{
    // double vx = this->realvx(idx);
    // double vy = this->realvy(idx);
    // return std::sqrt(vx * vx + vy * vy);
    return this->speed(idx) / 100;
}

void GeneralUUVFlocking::slot_global_timeout()
{
    static int idx = 0;
    // if(idx < total_step)
    {
        step(idx);
    }
}
