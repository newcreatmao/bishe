#include "logger.hpp"
#include <fstream>
#include <ctime>
#include <mutex>
#include <sys/stat.h>

static const char* LOG_FILE = "robot.log";
static const size_t MAX_LOG_SIZE = 5 * 1024 * 1024; // 5MB
static std::mutex log_mutex;

// 每 N 条日志检查一次文件大小，避免频繁 stat
static const int LOG_CHECK_INTERVAL = 100;

// 日志等级简化输出
static const char* level_to_str(LogLevel level)
{
    switch(level)
    {
        case LOG_INFO:  return "I";
        case LOG_WARN:  return "W";
        case LOG_ERROR: return "E";
    }
    return "?";
}

// 检查文件大小，超过上限截断
static void check_log_size()
{
    struct stat st;
    if(stat(LOG_FILE,&st) == 0)
    {
        if(st.st_size > MAX_LOG_SIZE)
        {
            std::ofstream log(LOG_FILE,std::ios::trunc);
            log << "Log truncated\n";
        }
    }
}

void log_write(LogLevel level,
               const std::string& module,
               const std::string& msg)
{
    static int counter = 0;
    counter++;

    if(counter % LOG_CHECK_INTERVAL == 0)
        check_log_size();

    std::lock_guard<std::mutex> lock(log_mutex);

    std::ofstream log(LOG_FILE,std::ios::app);
    if(!log.is_open())
        return;

    // 时间只保留 HH:MM:SS，精简
    std::time_t t = std::time(nullptr);
    char timebuf[16];
    std::strftime(timebuf, sizeof(timebuf), "%H:%M:%S", std::localtime(&t));

    log << timebuf
        << " [" << module << "]"
        << " [" << level_to_str(level) << "] "
        << msg << "\n";
}

void log_info(const std::string& module,const std::string& msg)
{
    log_write(LOG_INFO,module,msg);
}

void log_warn(const std::string& module,const std::string& msg)
{
    log_write(LOG_WARN,module,msg);
}

void log_error(const std::string& module,const std::string& msg)
{
    log_write(LOG_ERROR,module,msg);
}