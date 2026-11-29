// #pragma once

// #include <cstddef>    // for __FILE__ and __LINE__
// #include <functional> // for std::function
// #include <iostream>

// // ANSI Escape Code for colors
// #define RED "\033[31m"
// #define GREEN "\033[32m"
// #define YELLOW "\033[33m"
// #define RESET "\033[0m"

// // Macro to create a logger function
// #define CREATE_LOGGER(stream, color, level) \
//     std::cout << "\n" \
//               << color << "[" << __FILE__ << ":" << __LINE__ << "] [" \
//               << __func__ << "][" << level << "]"

// // Logger macros
// #define ERROR_LOG CREATE_LOGGER(std::cerr, RED, "ERROR")
// #define INFO_LOG CREATE_LOGGER(std::cout, GREEN, "INFO")
// #define DEBUG_LOG CREATE_LOGGER(std::cout, RESET, "DEBUG")

// #pragma once

// #include <iostream>
// #include <string>
// #include "instagent_export_globals.h"

// // ANSI Escape Code for colors
// #define RED "\033[31m"
// #define YELLOW "\033[33m"
// #define GREEN "\033[38;5;2m"
// #define GRAY "\033[90m"
// #define RESET "\033[0m"

// namespace {

// inline std::string GetFileName(const char* filePath){
//     std::string::size_type pos = std::string(filePath).find_last_of("/\\");
//     return pos != std::string::npos ? std::string(filePath).substr(pos + 1)
//                                     : std::string(filePath);
// }
// } // namespace

// class Logger
// {
// public:
//     Logger(const std::string& color, const std::string& level, const char* file,
//            int line, const char* func, bool logging_enabled)
//         : color_(color), level_(level), file_(file), line_(line), func_(func),
//           logging_enabled_(logging_enabled)
//     {
//         if (logging_enabled_)
//         {
//             std::cout << color_ << "[" << GetFileName(file_) << ":" << line_
//                       << "][" << func_ << "][" << level_ << "]";
//         }
//     }


//     template <typename T> Logger& operator<<(const T& message)
//     {
//         if (logging_enabled_)
//         {
//             std::cout << message;
//         }
//         return *this;
//     }

//     ~Logger()
//     {
//         if (logging_enabled_)
//         {
//             std::cout << RESET << std::endl; // 在析构时添加换行符
//         }
//     }

// private:
//     std::string color_;
//     std::string level_;
//     const char* file_;
//     int line_;
//     const char* func_;
//     bool logging_enabled_;
// };


// #define CREATE_LOGGER(color, level, switch)                                    \
//     Logger(color, level, __FILE__, __LINE__, __func__, switch)

// #define ERROR_LOG CREATE_LOGGER(RED, "ERROR", false)
// #define WARNING_LOG CREATE_LOGGER(YELLOW, "WARNING", false)
// #define INFO_LOG CREATE_LOGGER(GREEN, "INFO", false)
// #define DEBUG_LOG CREATE_LOGGER(GRAY, "DEBUG", false)

// Usage
// ERROR_LOG << "This is an error message" << std::endl;
// INFO_LOG << "This is an info message" << std::endl;
// DEBUG_LOG << "This is a debug message" << std::endl;
