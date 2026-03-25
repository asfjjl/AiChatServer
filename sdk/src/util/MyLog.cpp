#include"../../include/util/MyLog.h"
#include<memory>
namespace util
{
        std::shared_ptr<spdlog::logger> logger::_logger = nullptr;
        std::mutex logger::_mutex;

    logger::logger()
    {}
    void logger::initlogger(const std::string& loggerName,const std::string& loggerFile,spdlog::level::level_enum logLevel)
    {
        if(_logger==nullptr)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            //双重检查机制,确保只有第一个创建锁的线程会创建日志器
            //第二个线程获得锁时如果不再次检查，就会重复创建对象，破坏单例的唯一性
            if(_logger==nullptr)
            {
                //设置全局自动刷新级别，当日志级别>=loglevel时，日志会被立即刷新到文件
                spdlog::flush_on(logLevel);
                //启用异步日志，将日志信息存放队列中，由后台线程负责写入
                //参数1.队列大小。参数2.后台线程数量
                spdlog::init_thread_pool(1048576,1);

                if("stdout"==loggerFile)
                {
                    //创建一个带颜色的输出到控制台的日志器
                    _logger = spdlog::stdout_color_mt(loggerName);
                }
                else
                {
                    //创建一个文件输出的日志器，日志会被写入到指定文件中
                    _logger = spdlog::basic_logger_mt<spdlog::async_factory>(loggerName,loggerFile);
                }
            }
            //格式设置
            //[%H:%M:%S] 时分秒
            //[%n] 日志器名称
            //[%-7l] 日志级别
            //[%v] 日志消息
            _logger->set_pattern("[%H:%M:%S][%n][%-7l] %v");
            //设置日志器的日志级别
            _logger->set_level(logLevel);
        }
    }
    std::shared_ptr<spdlog::logger> logger::getlogger()
    {
        return _logger;
    }

    
}
