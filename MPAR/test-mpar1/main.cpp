#include <QCoreApplication>
#include <iostream>

#include "ParameterSettings/MPARParam.h"

#include "libduckdb-windows-amd64/duckdb.hpp"
#include <chrono>

int main(int argc, char *argv[])
{

    int i;
    std::cin >> i;

//    QCoreApplication a(argc, argv);

//    mpar::MPARParam mpar(&a);
//    mpar.initialize();

    try
    {

        // Initialize DuckDB and create a database connection
        duckdb::DuckDB db("duckinsert-test.db"); // Passing nullptr creates an in-memory database
        duckdb::Connection con(db);

        // Create a table
        con.Query("DROP TABLE IF EXISTS locations;");
        con.Query("CREATE TABLE IF NOT EXISTS locations (lon INTEGER, lat INTEGER, hgt INTEGER);");

        // Prepare an insert statement
        auto prepared = con.Prepare("INSERT INTO locations (lon, lat, hgt) VALUES (?, ?, ?);");


        // use time stamp to measure the write data interval
        // start time
        auto start = std::chrono::high_resolution_clock::now();
        // Execute the prepared statement with example data
        for (auto i = 0; i < 10000; i++)
        {
            prepared->Execute(1031234567, 301234567, 310);
        }
        // end time
        auto end = std::chrono::high_resolution_clock::now();

        // calculate the time interval for each interval in ms
        std::chrono::duration<double, std::milli> elapsed = end - start;
        std::cout << "Time taken to write 10000 data points: " << elapsed.count() / 10000 << " ms" << std::endl;

        start = std::chrono::high_resolution_clock::now();
        // Optionally, query and print the inserted data
        auto result = con.Query("SELECT * FROM locations;");
        duckdb::idx_t columnCount = result->ColumnCount();

        auto accum_count = 0;
        while(true && result && result.get()) {
            auto chunk = result->Fetch();
            if (chunk == nullptr || chunk.get() == nullptr || chunk->size() == 0)
            {
                std::cout << "Chunk processed: " << accum_count << std::endl;
                break;
            }
            std::cout << "1 Chunk processing: " << chunk->size() << std::endl;
            accum_count += chunk->size();
            for (duckdb::idx_t row_idx = 0; row_idx < chunk->size(); row_idx++)
            {
                for (duckdb::idx_t col_idx = 0; col_idx < columnCount; col_idx++)
                {
                    //                std::cout <<
                    chunk->GetValue(col_idx, row_idx).ToString();
                    //                          << " ";
                }
                //            std::cout << std::endl;
            }
            std::cout << "Reading " << chunk->size() << std::endl;
        }

        end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsedx = end - start;
        std::cout << "Time taken to read data points: " << elapsedx.count() /accum_count << " ms" << std::endl;

    }
    catch (std::exception &e)
    {
        std::cerr << "An error occurred: " << e.what() << std::endl;
        return 1;
    }

    return 0; //a.exec();
}
