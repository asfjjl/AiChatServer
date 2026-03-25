#pragma once
#include <httplib.h>
#include<ai_chat_sdk/ChatSDK.h>//放到系统路径下了
namespace ai_chat_server{

    //服务器配置信息
    struct ServerConfig
    {
        std::string _host="0.0.0.0";//服务器绑定ip
        int _port=8088;//服务器端口号
        std::string _log_level="INFO";//日志级别

        //模型需要的配置信息
        double _temperature=0.7;//温度参数
        int _max_tokens=2048;//最大token数

        //API key
        std::string _deepseek_apikey;//deepseekAPI Key
        std::string _chat_apikey;//openai API Key
        std::string _gemini_apikey;//gemini API Key

        //Ollama
        std::string _ollama_modelname;//ollama模型名称
        std::string _ollama_modeldesc;//ollama模型描述
        std::string _ollama_endpoint;//ollama API地址 endpoint
    };


    class ChatServer
    {
    public:
        //
        ChatServer(const ServerConfig& config);
        ~ChatServer();
        bool Start();//启动服务器
        void Stop();//停止服务器
        bool IsRunning() const;//判断服务器是否正在运行
    private:
        //构造错误响应
        std::string BuildResponse(const std::string& message,bool success=false);
        //处理创建会话的请求
        void HandleCreateSessionRequest(const httplib::Request& req,httplib::Response& res);
        //处理获取会话列表的请求
        void HandleGetSessionListRequest(const httplib::Request& req,httplib::Response& res);
        //处理获取模型列表请求
        void HandleGetModelListRequest(const httplib::Request& req,httplib::Response& res);
        //处理删除会话请求
        void HandleDeleteSessionRequest(const httplib::Request& req,httplib::Response& res);
        //处理获取历史消息请求
        void HandleGetHistoryMessagesRequest(const httplib::Request& req,httplib::Response& res);
        //处理发送消息请求-全量返回
        void HandleSendMessageRequest(const httplib::Request& req,httplib::Response& res);
        //处理发送消息请求-流式返回
        void HandleSendMessageStreamRequest(const httplib::Request& req,httplib::Response& res);

        //设置HTTP路由规则
        void SetHttpRoutes();

    private:
        std::unique_ptr<httplib::Server> _chat_server=nullptr;//HTTP服务器
        std::shared_ptr<ai_chat_sdk::ChatSDK> _sdk=nullptr;//聊天SDK
        std::atomic<bool> _is_running={false};//服务器是否正在运行,设置成原子类型变量，得用列表初始化

        ServerConfig _config;//将用户传入的配置信息保存
    };
}
