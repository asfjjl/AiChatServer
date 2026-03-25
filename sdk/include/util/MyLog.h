#pragma once
#include<spdlog/spdlog.h>
#include<spdlog/logger.h>
#include <spdlog/async.h>              // 异步支持
#include <spdlog/sinks/stdout_color_sinks.h>   // 控制台彩色输出
#include <spdlog/sinks/basic_file_sink.h>      // 文件输出
namespace util
{

    class logger
    {
        public:
        static void initlogger(const std::string& loggername,const std::string& loggerFile,spdlog::level::level_enum loglevel=spdlog::level::info);
        static std::shared_ptr<spdlog::logger> getlogger();
        private:
        logger();
        logger(const logger&) = delete;
        logger& operator=(const logger&) = delete;  
        
    private:
        static std::shared_ptr<spdlog::logger> _logger;
        static std::mutex _mutex;
    };
#define TRACE(format,...) util::logger::getlogger()->trace(std::string("[{:>10s}:{:<4d}]")+format,__FILE__,__LINE__,##__VA_ARGS__)
#define DBG(format,...) util::logger::getlogger()->debug(std::string("[{:>10s}:{:<4d}]")+format,__FILE__,__LINE__,##__VA_ARGS__)
#define INFO(format,...) util::logger::getlogger()->info(std::string("[{:>10s}:{:<4d}]")+format,__FILE__,__LINE__,##__VA_ARGS__)
#define WRN(format,...) util::logger::getlogger()->warn(std::string("[{:>10s}:{:<4d}]")+format,__FILE__,__LINE__,##__VA_ARGS__)
#define ERR(format,...) util::logger::getlogger()->error(std::string("[{:>10s}:{:<4d}]")+format,__FILE__,__LINE__,##__VA_ARGS__)
#define CRIT(format,...) util::logger::getlogger()->critical(std::string("[{:>10s}:{:<4d}]")+format,__FILE__,__LINE__,##__VA_ARGS__)
};
