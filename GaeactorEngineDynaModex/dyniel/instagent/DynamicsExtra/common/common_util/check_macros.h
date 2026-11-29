#pragma once

#include <cstdlib> // for std::exit
#include <iostream>


#define CHECK(condition)                                                       \
    do                                                                         \
    {                                                                          \
        if (!(condition))                                                      \
        {                                                                      \
            std::cerr << "CHECK failed: " #condition " at " << __FILE__ << ":" \
                      << __LINE__ << std::endl;                                \
            std::exit(EXIT_FAILURE);                                           \
        }                                                                      \
    } while (0)


#define CHECK_GE(val1, val2) CHECK((val1) >= (val2))


#define CHECK_GT(val1, val2) CHECK((val1) > (val2))


#define CHECK_NOTNULL(val)                                                     \
    do                                                                         \
    {                                                                          \
        if ((val) == nullptr)                                                  \
        {                                                                      \
            std::cerr << "CHECK failed: " #val " must not be null at "         \
                      << __FILE__ << ":" << __LINE__ << std::endl;             \
            std::exit(EXIT_FAILURE);                                           \
        }                                                                      \
    } while (0)


#define CHECK_EQ(val1, val2) CHECK((val1) == (val2))
