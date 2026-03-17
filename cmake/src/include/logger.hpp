#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>

enum LogLevel
{
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
};

void log_write(LogLevel level,
               const std::string& module,
               const std::string& msg);

void log_info(const std::string& module,
              const std::string& msg);

void log_warn(const std::string& module,
              const std::string& msg);

void log_error(const std::string& module,
               const std::string& msg);

#endif