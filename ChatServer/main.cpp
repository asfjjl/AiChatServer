#include <iostream>
#include <string>
#include <map>
#include <gflags/gflags.h>
#include <thread>
#include <atomic>
#include <csignal>
#include <chrono>
#include "ChatServer.h"
#include<spdlog/common.h>
// #include <ai_chat_sdk/common.h>
#include "../sdk/include/ChatSDK.h"
#include <ai_chat_sdk/util/MyLog.h>

using namespace util;

// 全局变量，用于控制服务器线程的运行
std::atomic<bool> server_running(true);

// 定义命令行参数
//gflags库会自动将这些DEFINE_宏展开为全局变量，变量名格式为 FLAGS_ 前缀加上定义时的名称
DEFINE_string(server_address, "0.0.0.0", "服务器绑定地址");
DEFINE_int32(server_port, 8088, "服务器绑定端口");
DEFINE_string(log_level, "INFO", "日志级别");
DEFINE_double(temperature, 0.7, "温度值");
DEFINE_int32(max_tokens, 2048, "最大token数");
DEFINE_string(config_file, "ChatServer.conf", "配置文件路径");
DEFINE_string(ollama_server, "http://localhost:11434", "Ollama服务器地址");
DEFINE_string(ollama_model, "deepseek-r1:1.5b", "Ollama接入模型名称");
DEFINE_string(ollama_model_desc, "本地部署deepseek-r1:1.5b模型,专注于文本交流", "Ollama模型描述页");
    
// 版本号
const std::string VERSION = "1.0.0";

// 信号处理函数，用于捕获Ctrl+C信号
void signal_handler(int signal) {
    if (signal == SIGINT) {
        INFO("收到停止信号，正在停止服务器...");
        server_running = false;
    }
}

// 从环境变量获取API密钥
std::string get_api_key(const std::string& model_name) {
    const char* value = std::getenv(model_name.c_str());
    return value ? value : "";
}

// 检查参数有效性
bool validate_parameters() {
    // 检查温度值范围
    if (FLAGS_temperature < 0 || FLAGS_temperature > 2) {
        ERR("错误: 温度值必须在0到2之间");
        return false;
    }
    
    // 检查最大token数
    if (FLAGS_max_tokens <= 0) {
        ERR("错误: 最大token数必须为正数");
        return false;
    }
    
    // 检查Ollama参数
    if (FLAGS_ollama_server.empty()) {
        ERR("错误: Ollama服务器地址不能为空");
        return false;
    }
    
    if (FLAGS_ollama_model.empty()) {
        ERR("错误: Ollama接入模型名称不能为空");
        return false;
    }
    
    if (FLAGS_ollama_model_desc.empty()) {
        ERR("错误: Ollama模型描述页不能为空");
        return false;
    }
    
    // 检查至少有一个API密钥不为空
    std::map<std::string, std::string> api_keys = {
        {"deepseek", get_api_key("deepseek_api_key")},
        {"chatgpt", get_api_key("OPENAI_API_KEY")},
        {"gemini", get_api_key("GEMINI_API_KEY")}
    };
    
    bool has_valid_key = false;
    for (const auto& pair : api_keys) {
        if (!pair.second.empty()) {
            has_valid_key = true;
            break;
        }
    }
    //为空说明所有密钥都没设置
    if (!has_valid_key) {
        ERR("错误: 至少需要设置一个API密钥");
        return false;
    }
    
    return true;
}

// 配置文件由外部提供，不需要通过代码生成

// 显示帮助信息
void show_help() {
    std::cout << "AIChatServer v" << VERSION << " - AI聊天服务器" << std::endl;
    std::cout << "用法: ./AIChatServer [选项]" << std::endl;
    std::cout << "选项:" << std::endl;
    std::cout << "  --server_address=地址    服务器绑定地址 (默认: 0.0.0.0)" << std::endl;
    std::cout << "  --server_port=端口       服务器绑定端口 (默认: 8088)" << std::endl;
    std::cout << "  --log_level=级别         日志级别 (默认: INFO)" << std::endl;
    std::cout << "  --temperature=值         温度值 (默认: 0.7, 范围: 0-2)" << std::endl;
    std::cout << "  --max_tokens=值          最大token数 (默认: 2048)" << std::endl;
    std::cout << "  --config_file=路径       配置文件路径 (默认: ChatServer.conf)" << std::endl;
    std::cout << "  --ollama_server=地址     Ollama服务器地址 (默认: http://localhost:11434)" << std::endl;
    std::cout << "  --ollama_model=名称      Ollama接入模型名称 (默认: deepseek-r1:1.5b)" << std::endl;
    std::cout << "  --ollama_model_desc=描述  Ollama模型描述页 (默认: 本地部署deepseek-r1:1.5b模型,专注于文本交流)" << std::endl;
    std::cout << "  -h, --help               显示帮助信息" << std::endl;
    std::cout << "  -v, --version            显示版本号" << std::endl;
    std::cout << "\n使用案例:" << std::endl;
    std::cout << "  ./AIChatServer --server_port=9090 --log_level=DEBUG" << std::endl;
    std::cout << "  ./AIChatServer --config_file=my_config.conf" << std::endl;
    std::cout << "  ./AIChatServer --ollama_server=http://localhost:11434 --ollama_model=deepseek-r1:1.5b" << std::endl;
    std::cout << "\nAPI接口说明:" << std::endl;
    std::cout << "  POST /chat               发送聊天请求" << std::endl;
    std::cout << "  GET /health              健康检查" << std::endl;
    std::cout << "  GET /models              获取可用模型列表" << std::endl;
}

// 显示版本号
void show_version() {
    std::cout << "AIChatServer v" << VERSION << std::endl;
}

// 服务器运行函数
void run_server(ai_chat_server::ServerConfig config) {
    // 使用传入的配置
    
    // 创建ChatServer实例
    ai_chat_server::ChatServer server(config);
    
    // 启动服务器
    if (!server.Start()) {
        ERR("服务器启动失败");
        return;
    }
    
    INFO("服务器线程已启动，监听地址: {}:{}", FLAGS_server_address, FLAGS_server_port);
    
    // 服务器主循环
    while (server_running) {
        // 检查服务器是否仍在运行
        if (!server.IsRunning()) {
            ERR("服务器异常停止");
            break;
        }
        
        // 模拟服务器运行，添加一个小延迟以减少CPU占用
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // 停止服务器
    server.Stop();
    INFO("服务器线程已停止");
}

int main(int argc, char** argv) {
    // 检查是否需要显示帮助或版本信息
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            show_help();
            return 0;
        } else if (arg == "-v" || arg == "--version") {
            show_version();
            return 0;
        }
    }

    // 首先解析命令行参数，获取配置文件路径
    gflags::SetUsageMessage("AIChatServer - AI聊天服务器\n\n使用方法: ./AIChatServer [选项]");
    gflags::ParseCommandLineFlags(&argc, &argv, true);
    gflags::SetVersionString(VERSION);
    //使用gflags库自动解析配置文件
    //如果配置文件存在，gflags会自动加载其中的参数
    //注意: gflags会按照以下顺序解析参数
    //默认值->配置文件->命令行参数
    std::ifstream file(FLAGS_config_file);
    if(file.is_open())
    {
        gflags::SetCommandLineOption("flagfile",FLAGS_config_file.c_str());
    }

    
    
    // 初始化日志库
    spdlog::level::level_enum log_level = spdlog::level::info;
    if (FLAGS_log_level == "DEBUG") {
        log_level = spdlog::level::debug;
    } else if (FLAGS_log_level == "WARN") {
        log_level = spdlog::level::warn;
    } else if (FLAGS_log_level == "ERROR") {
        log_level = spdlog::level::err;
    } else if (FLAGS_log_level == "TRACE") {
        log_level = spdlog::level::trace;
    } else if (FLAGS_log_level == "CRITICAL") {
        log_level = spdlog::level::critical;
    }
    
    logger::initlogger("ChatServer", "stdout", log_level);
    
    // 配置文件由外部提供，不需要通过代码生成
    
    // 验证参数
    if (!validate_parameters()) {
        return 1;
    }
    
    // 创建ServerConfig实例并设置配置信息
    ai_chat_server::ServerConfig config;
    config._host = FLAGS_server_address;
    config._port = FLAGS_server_port;
    config._log_level = FLAGS_log_level;
    config._temperature = FLAGS_temperature;
    config._max_tokens = FLAGS_max_tokens;
    
    // 从环境变量获取API密钥
    config._deepseek_apikey = get_api_key("deepseek_api_key");
    config._chat_apikey = get_api_key("OPENAI_API_KEY");
    config._gemini_apikey = get_api_key("GEMINI_API_KEY");
    
    // 设置Ollama相关配置
    config._ollama_endpoint = FLAGS_ollama_server;
    config._ollama_modelname = FLAGS_ollama_model;
    config._ollama_modeldesc = FLAGS_ollama_model_desc;
    
    // 打印配置信息
    INFO("AIChatServer 启动配置:");
    INFO("  服务器地址: {}", config._host);
    INFO("  服务器端口: {}", config._port);
    INFO("  日志级别: {}", config._log_level);
    INFO("  温度值: {}", config._temperature);
    INFO("  最大token数: {}", config._max_tokens);
    INFO("  Ollama服务器地址: {}", config._ollama_endpoint);
    INFO("  Ollama模型名称: {}", config._ollama_modelname);
    INFO("  Ollama模型描述: {}", config._ollama_modeldesc);
    
    // 打印API密钥配置
    INFO("  API密钥配置:");
    INFO("    deepseekApi Key: {}", (config._deepseek_apikey.empty() ? "未设置" : "已设置"));
    INFO("    chatgptApi Key: {}", (config._chat_apikey.empty() ? "未设置" : "已设置"));
    INFO("    geminiApi Key: {}", (config._gemini_apikey.empty() ? "未设置" : "已设置"));
    
    // 打印Ollama模型配置,看ollama是否已设置
    INFO("  Ollama模型配置:");
    INFO("    模型名称: {}", config._ollama_modelname.empty() ? "未设置" : "已设置");
    INFO("    模型描述: {}", config._ollama_modeldesc.empty() ? "未设置" : "已设置");

    // 注册信号处理函数
    signal(SIGINT, signal_handler);
    
    // 启动服务器线程，传递config参数
    INFO("\nAIChatServer 启动中...");
    std::thread server_thread(run_server, config);
    
    // 主线程等待用户输入或信号
    INFO("服务器已在后台启动，监听地址: {}:{}", config._host, config._port);
    INFO("按 Ctrl+C 停止服务器");
    
    // 主线程可以在这里执行其他任务
    // 等待服务器线程结束
    server_thread.join();
    
    INFO("AIChatServer 已停止");
    return 0;
}
