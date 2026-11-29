#ifndef COMMCONNECTIONGRAPH_H
#define COMMCONNECTIONGRAPH_H

#include <QObject>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include "sqlite_orm/sqlite_orm.h"
#include <iostream>
#include "gaeacomm_export_global.h"

namespace gaeacomm {

struct CommConnection {

    int id_;                   // comm connection id as primary key

    std::string commsndaid_;   // comm sending agent A id
    std::string commrcvbid_;   // comm receiving agent B id
    std::string modsig_;       // comm modsig

    double frqmean_;
    double frqvarn_;
    int    frqdist_;
    double wavescale_;
    uint8_t frqusage_;  // usage enums as uint8_t
    uint8_t sndrcvtype_;

    std::vector<char> modulationblob_;  //  binary format

    CommConnection();

    CommConnection(const std::string& aid,
                   const std::string& bid,
                   const std::string modsig,
                   double frqmean,
                   double frqvarn,
                   int frqdist,
                   double wavescale,
                   uint8_t frqusage,
                   uint8_t sndrcvtype);

};


auto makeCommStorage = [](){

    using namespace sqlite_orm;

    auto storage = make_storage(
        //        "comm_aab.aabdb",
        ":memory:",
        sqlite_orm::make_index("idx_comm_aab",
                               &CommConnection::commsndaid_,
                               &CommConnection::commrcvbid_,
                               &CommConnection::modsig_),
        make_table("comm_aab",
                   make_column("id", &CommConnection::id_, primary_key()),
                   make_column("commsndaid", &CommConnection::commsndaid_),
                   make_column("commrcvbid", &CommConnection::commrcvbid_),
                   make_column("modsig", &CommConnection::modsig_),
                   make_column("frqmean", &CommConnection::frqmean_),
                   make_column("frqvarn", &CommConnection::frqvarn_),
                   make_column("frqdist", &CommConnection::frqdist_),
                   make_column("wavescale", &CommConnection::wavescale_),
                   make_column("frqusage", &CommConnection::frqusage_),
                   make_column("sndrcvtype", &CommConnection::sndrcvtype_),
                   make_column("modulationblob", &CommConnection::modulationblob_)
                   )
        );

    storage.sync_schema();
    storage.remove_all<CommConnection>();
    std::cout << "create com_aabdb" << std::endl;

    auto cconn_id = storage.insert(CommConnection("oMMVJGljac",
                                                  "REx29spEMm",
                                                  "dfTv3NUfNK",
                                                  280000000.0,
                                                  3.0,
                                                  0,
                                                  25.0,
                                                  254,
                                                  2
                                                  ));

    std::cout << "cconn = " << storage.dump(storage.get<CommConnection>(cconn_id)) << std::endl;

    // profile the select query
    {
        auto tic = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < 1000; ++i) {
            auto cconns = storage.get_all<CommConnection>(where(
                c(&CommConnection::commsndaid_) == "oMMVJGljac"
                and c(&CommConnection::commrcvbid_) == "REx29spEMm"
                and c(&CommConnection::modsig_) == "dfTv3NUfNK"));
        }
        auto toc = std::chrono::high_resolution_clock::now();
        std::cout << "[triple select] select query time = " << std::chrono::duration_cast<std::chrono::milliseconds>(toc - tic).count() << "ms" << std::endl;
    }

    {
        auto tic = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < 1000; ++i) {
            auto cconns = storage.get_all<CommConnection>(where(c(&CommConnection::commrcvbid_) == "REx29spEMm"));
        }
        auto toc = std::chrono::high_resolution_clock::now();
        std::cout << "[single select] select query time = " << std::chrono::duration_cast<std::chrono::milliseconds>(toc - tic).count() << "ms" << std::endl;
    }

    return storage;
};

class GAEACOMM_EXPORT CommConnectionGraph : public QObject
{
    Q_OBJECT
public:
    explicit CommConnectionGraph(QObject *parent = nullptr);

    ~CommConnectionGraph();

    // use CommonConnectionGraph to get the graph
    // the graph is a list of connections containing the following information:
    // 1. the wave sending source
    // 2. the information held in the wave
    // 3. the wave receiving destination

    // the graph initialization is done in the constructor
    // the graph is updated each time the wave updated by the backend Gaeactor(TM)

    void updateGraph(QString src, QString info, QString dst);

private:
    using CommStorageType = decltype(gaeacomm::makeCommStorage());
    CommStorageType gaeacomm_commstorage_;

};



}

#endif // COMMCONNECTIONGRAPH_H
