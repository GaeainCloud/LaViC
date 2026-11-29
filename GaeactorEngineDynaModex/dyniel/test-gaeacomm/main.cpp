//#include <QCoreApplication>
//#include "GaeaComm.h"
//#include "ConnectionGraph.h"


//using namespace sqlite_orm;

//using std::cout;
//using std::endl;

//struct RapArtist {
//    int id;
//    std::string name;
//};


//auto storage = make_storage(":memory:",
//                                   make_table("rap_artists",
//                                              make_column("id", &RapArtist::id, primary_key()),
//                                              make_column("name", &RapArtist::name)));


////auto getStorageinstance(){


////    static auto storage = make_storage(":memory:",
////                                make_table("rap_artists",
////                                           make_column("id", &RapArtist::id, primary_key()),
////                                           make_column("name", &RapArtist::name)));
////    cout << "in memory db opened" << endl;
////    storage.sync_schema();

////    return storage;
////};

//int main(int argc, char *argv[])
//{
//    QCoreApplication a(argc, argv);

//#ifdef USE_FASTRTPS_DDS
//    // Connect signals to slots (or lambda functions)
//    QObject::connect(&gaeaComm, &gaeacomm::GaeaComm::stringDataReceived,
//                     [](const QString& data) {
//                         qDebug() << "String Data Received:" << data;
//                     });

//    QObject::connect(&gaeaComm, &gaeacomm::GaeaComm::doubleDataReceived,
//                     [](double data) {
//                         qDebug() << "Double Data Received:" << data;
//                     });

//    // Initialize DDS
//    gaeaComm.initializeDDS();

//    // Example usage of commSend
//    gaeaComm.commSend("Agent1", "Agent2", "ExampleTopic", "Subtopic", "Hello World");
//    gaeaComm.commSend("Agent1", "Agent2", "ExampleTopic", "Subtopic", 42.0);
//#endif




//    // Get the instance of GaeaComm
//    gaeacomm::GaeaComm& gaeacomm = gaeacomm::GaeaComm::getInstance();

//    gaeacomm::ConnectionGraph ccgraph;

////    auto storage = make_storage(":memory:",
////                                make_table("rap_artists",
////                                           make_column("id", &RapArtist::id, primary_key()),
////                                           make_column("name", &RapArtist::name)));
////    cout << "in memory db opened" << endl;
////    storage.sync_schema();

//    storage.sync_schema();
////    auto storage = getStorageinstance();

//    assert(!storage.count<RapArtist>());

////    storage.insert(RapArtist{-1, "The Weeknd"});

////    storage.transaction([&] {
////        storage.insert(RapArtist{-1, "Drake"});
////        return true;
////    });

////    cout << "rap artists count = " << storage.count<RapArtist>() << endl;

////    //  transaction also work in memory..
////    storage.transaction([&] {
////        storage.insert(RapArtist{-1, "Kanye West"});
////        return false;
////    });

//    cout << "rap artists count = " << storage.count<RapArtist>() << " (no Kanye)" << endl;


//    return a.exec();
//}


#include <sqlite3.h>
#include <iostream>
#include <QCoreApplication>

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    sqlite3 *db;
    char *zErrMsg = 0;
    int rc;

    // 打开一个内存数据库
    rc = sqlite3_open("111.db", &db);

    if (rc) {
        std::cerr << "failed open database: " << sqlite3_errmsg(db) << std::endl;
            return(0);
    } else {
        std::cout << "successed open database" << std::endl;
    }

    // 在内存数据库中创建一个表
    const char *sql = "CREATE TABLE COMPANY("
                      "ID INT PRIMARY KEY     NOT NULL,"
                      "NAME           TEXT    NOT NULL,"
                      "AGE            INT     NOT NULL,"
                      "ADDRESS        CHAR(50),"
                      "SALARY         REAL );";

    rc = sqlite3_exec(db, sql, 0, 0, &zErrMsg);

    if (rc != SQLITE_OK) {
        std::cerr << "SQL error: " << zErrMsg << std::endl;
                sqlite3_free(zErrMsg);
    } else {
        std::cout << "table create successed" << std::endl;
    }

    // 关闭数据库连接
    sqlite3_close(db);

    return app.exec();
}
