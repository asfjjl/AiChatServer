#pragma once
#include"LLMManager.h"
#include"SessionManager.h"
namespace ai_chat_sdk {

    //创建ChatSDK类
    class ChatSDK {
    public:
        //初始化模型
        bool InitModel(const std::vector<std::shared_ptr<Config>>& configs );

        //创建会话
        std::string CreateSession(const std::string& modelName);
        //获取指定会话
        std::shared_ptr<Session> GetSession(const std::string& sessionId) ;
        //获取所有会话列表(id)
        std::vector<std::string> GetAllSessionLists() const;
        //删除指定会话
        bool DeleteSession(const std::string& sessionId);
        //获取可用的模型信息
        std::vector<ModelInfo> GetAvailableModels() const;
        //发送消息--全量返回
        std::string SendMessage(const std::string& sessionId,const std::string& message);
        //发送消息--流式返回
        std::string SendMessageStream(const std::string& sessionId,const std::string& message
                                    ,const std::function<void(const std::string&,bool)> callback);
    
    private:
    //注册所支持的模型
    void RegisterAllProvider(const std::vector<std::shared_ptr<Config>>& configs);
    //初始化所支持的模型
    bool InitProvider(const std::vector<std::shared_ptr<Config>>& configs );

    //初始化模型提供者，API模型提供者
    bool InitApiModelProvider(const std::string& modelName,const std::shared_ptr<ApiConfig>& apiConfig);
    //初始化模型提供者 Ollama模型提供者
    bool InitOllamaModelProvider(const std::string& modelName,const std::shared_ptr<OllamaConfig>& ollamaConfig);

    private:
        bool _isInit=false;//是否初始化
        //key: 模型名称  val: 模型配置信息
        std::unordered_map<std::string,std::shared_ptr<Config>> _modelConfigs;//模型配置
        LLMManager _llmManager; //和模型进行交互
        public:
        SessionManager _sessionManager; //和会话进行交互
    };

}
