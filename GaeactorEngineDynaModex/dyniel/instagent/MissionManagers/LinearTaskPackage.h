#ifndef LINEARTASKPACKAGE_H
#define LINEARTASKPACKAGE_H

#include "instagent_export_globals.h"
#include "InstagentWaypoint.h"
#include "TaskPackageBase.h"

namespace iagnt {

class INSTAGENT_EXPORT LinearTaskPackage : public TaskPackageBase
{
    Q_OBJECT
public:
    explicit LinearTaskPackage(QObject* parent);

    LinearTaskPackage(const LinearTaskPackage& other);
    LinearTaskPackage& operator=(const LinearTaskPackage& other);

    virtual void prepare(QJsonObject settingsjo = QJsonObject()) override;

    virtual void step(const double& v,
                      const double& dt,
                      double& lon,
                      double& lat,
                      double&hgt,
                      int& ref,
                      double& roll,
                      double& pitch,
                      double& azimuth) override;

    virtual void step_prev(double& lon,
                      double& lat,
                      double&hgt,
                      int& ref,
                      double& roll,
                      double& pitch,
                      double& azimuth) override;

    virtual void prestep(const double& abss,
                         double& lon,
                         double& lat,
                         double&hgt,
                         int& ref) override;

    virtual void position(double& lon, double& lat, double& hgt, int& ref) override;
    virtual void position_and_extended(double& lon, double& lat, double& hgt, int& ref,
                                       double& lonx, double& latx, double& hgtx, int& refx) override;

    /**
     * @brief position_and_preenter
     * interpolate -0.005, -0.001 returned values
     * @param lonprv
     * @param latprv
     * @param hgtprv
     * @param refprv
     * @param lon0
     * @param lat0
     * @param hgt0
     * @param ref0
     */
    virtual void position_and_preenter(double& lonprv, double& latprv, double& hgtprv, int& refprv,
                                       double& lon0, double& lat0, double& hgt0, int& ref0) override;

    double typical_turning_radius() const;
    void set_typical_turning_radius(double newTypical_turning_radius);

    static void refine_corners(const QJsonArray& wpja,
                               QJsonArray& rwpja);


private:


    arma::vec linear_t_;

};

}

#endif // LINEARTASKPACKAGE_H
