#include"../include/ChatSDK.h"
#include"../include/util/MyLog.h"
#include"../include/DeepSeekProvider.h"
#include"../include/ChatGPTProvider.h"
#include"../include/GeminiProvider.h"
#include"../include/OllamaLLMProvider.h"
#include"../include/LLMManager.h"
#include"../include/LLMProvider.h"
#include<unordered_set>
#include<iostream>
namespace ai_chat_sdk
{

    //初始化支持的模型
    bool ChatSDK::InitModel(const std::vector<std::shared_ptr<Config>>& configs )
    {
        //注册所支持的模型
        RegisterAllProvider(configs);
        //初始化所支持的模型
        InitProvider(configs);
        _isInit=true;
        return true;
    }

    //注册所支持的所有模型
    void ChatSDK::RegisterAllProvider(const std::vector<std::shared_ptr<Config>>& configs)
    {
        std::cout<<"---------注册所支持的模型操作开始-----------"<<std::endl;
        //deepseek-chat
        if(!_llmManager.IsModelAvailable("deepseek-chat"))
        {
            auto deepseekProvider=std::make_unique<DeepSeekProvider>();
            //unique设计原理是防拷贝的，直接将deepseekProvider作为参数传递给RegisterProvider的
            //第二个参数，需要拷贝构造一个临时对象
            //通过move将其从左值转换为右值
            _llmManager.RegisterProvider("deepseek-chat",std::move(deepseekProvider));
            INFO("deepseek-chat provider registered success");
        }
        //gpt-4o-mini
        if(!_llmManager.IsModelAvailable("gpt-4o-mini"))
        {
            auto gptProvider=std::make_unique<ChatGPTProvider>();
            _llmManager.RegisterProvider("gpt-4o-mini",std::move(gptProvider));
            INFO("gpt-4o-mini provider registered success");
        }
        //gemini-2.0-flash
        if(!_llmManager.IsModelAvailable("gemini-2.0-flash"))
        {
            auto geminiProvider=std::make_unique<GeminiProvider>();
            _llmManager.RegisterProvider("gemini-2.0-flash",std::move(geminiProvider));
            INFO("gemini-2.0-flash provider registered success");
        }
        std::cout<<"---------注册所支持的模型操作完成-----------"<<std::endl;
        //Ollama接入本地deepseek-r1:1.5b
        //Ollama接入本地模型--模型信息，通过用户传递 configs
        std::unordered_set<std::string> modelNames;//能去重，防止模型重复注册
        for(const auto& config:configs)
        {
            //config可能是ApiConfig也可能是OllamaConfig
            //我们需要使用dynamic_pointer_cast来实现向下转型,如果转换失败值为nullptr
            //dynamic_pointer_cast必须在基类中有虚函数，否则会报错
            auto ollamaConfig=std::dynamic_pointer_cast<OllamaConfig>(config);
            if(ollamaConfig)
            {
                auto modelName=ollamaConfig->_model_name;
                if(modelNames.find(modelName)==modelNames.end())
                {
                    //此模型未被注册,插入set
                    modelNames.insert(modelName);
                    if(!_llmManager.IsModelAvailable(modelName))
                    {
                        auto ollamaProvider=std::make_unique<OllamaLLMProvider>();
                        _llmManager.RegisterProvider(modelName,std::move(ollamaProvider));
                        INFO("OllamaLLMProvider {} registered success",modelName);
                    }
                }
            }
        }
         
    }

    //初始化所有支持的模型,借助下面两个函数来完成具体操作
    bool ChatSDK::InitProvider(const std::vector<std::shared_ptr<Config>>& configs )
    {
        for(const auto& config:configs)
        {
            auto apiConfig=std::dynamic_pointer_cast<ApiConfig>(config);
            if(apiConfig)
            {
                if(apiConfig->_model_name=="deepseek-chat"
                    || apiConfig->_model_name=="gpt-4o-mini"
                    || apiConfig->_model_name=="gemini-2.0-flash")
                {
                    INFO("Model{} init success",apiConfig->_model_name);
                    InitApiModelProvider(apiConfig->_model_name,apiConfig);
                    
                }
                else
                {
                    ERR("Model{} not supported",apiConfig->_model_name);
                    return false;
                }
            }
            else if(auto ollamaConfig=std::dynamic_pointer_cast<OllamaConfig>(config))
            {
                INFO("OllamaLLMProvider {} init success",ollamaConfig->_model_name);
                InitOllamaModelProvider(ollamaConfig->_model_name,ollamaConfig);
            }
            else
            {
                ERR("Config{} not supported",config->_model_name);
                return false;
            }
        }
        return true;
    }

    //初始化模型提供者，API模型提供者
    bool ChatSDK::InitApiModelProvider(const std::string& modelName,const std::shared_ptr<ApiConfig>& apiConfig)
    {
        if(modelName.empty())
        {
            ERR("ChatSDK InitApiModelProvider Model name is empty");
            return false;
        }
        //在上面的函数已经验证过，一般不会为空
        if(!apiConfig||apiConfig->_apikey.empty())
        {
            ERR("ChatSDK InitApiModelProvider Api key is empty");
            return false;
        }
        //验证模型是否可用，是否完成注册，已经注册就不需要注册了
        if(_llmManager.IsModelAvailable(modelName))
        {
            return true;
        }

        //初始化模型
        std::map<std::string,std::string> modelParams;
        modelParams["apikey"]=apiConfig->_apikey;

        if(!_llmManager.InitModel(modelName,modelParams))
        {
            ERR("ChatSDK InitApiModelProvider InitModel {} failed",modelName);
            return false;
        }


        //模型配置信息保存到_modelConfigs
        _modelConfigs[modelName]=apiConfig;
        INFO("ChatSDK InitApiModelProvider Model {} init success",modelName);

        return true;
    }
    
    //初始化模型提供者 Ollama模型提供者
    bool ChatSDK::InitOllamaModelProvider(const std::string& modelName,const std::shared_ptr<OllamaConfig>& ollamaConfig)
    {
        if(modelName.empty())
        {
            ERR("ChatSDK InitOllamaModelProvider Model name is empty");
            return false;
        }
        if(!ollamaConfig||ollamaConfig->_endpoint.empty())
        {
            ERR("ChatSDK InitOllamaModelProvider API URL is empty");
            return false;
        }
        //验证模型是否可用，是否完成注册，已经注册就不需要注册了
        if(_llmManager.IsModelAvailable(modelName))
        {
            return true;
        }

        //初始化模型
        std::map<std::string,std::string> modelParams;
        modelParams["model_name"]=ollamaConfig->_model_name;
        modelParams["model_desc"]=ollamaConfig->_model_desc;
        modelParams["endpoint"]=ollamaConfig->_endpoint;
        if(!_llmManager.InitModel(modelName,modelParams))
        {
            ERR("ChatSDK InitOllamaModelProvider InitModel {} failed",modelName);
            return false;
        }
        //模型配置信息保存
        _modelConfigs[modelName]=ollamaConfig;
        INFO("ChatSDK InitOllamaModelProvider Model {} init success",modelName);

        return true;
    }

    //创建会话 --- 云端模型
    std::string ChatSDK::CreateSession(const std::string& modelName)
    {
        if(!_isInit)
        {
            ERR("ChatSDK CreateSession SDK is not initialized");
            return "";
        }

        //通过sessionManager创建会话
        auto sessionId= _sessionManager.CreateSession(modelName);
        if(sessionId.empty())
        {
            ERR("ChatSDK CreateSession CreateSession {} failed",modelName);
            return "";
        }
        INFO("ChatSDK CreateSession CreateSession {} success",sessionId);
        return sessionId;
    }
    //获取指定会话
    std::shared_ptr<Session> ChatSDK::GetSession(const std::string& sessionId)
    {
        //检测SDK是否初始化完成
        if(!_isInit)
        {
            ERR("ChatSDK GetSession SDK is not initialized");
            return nullptr;
        }
        auto session= _sessionManager.GetSessionInfo(sessionId);
        if(!session)
        {
            ERR("ChatSDK GetSession Session {} not found",sessionId);
            return nullptr;
        }
        return session;
    }
    //获取所有会话列表(id)
    std::vector<std::string> ChatSDK::GetAllSessionLists() const
    {
        //检测SDK是否初始化完成
        if(!_isInit)
        {
            ERR("ChatSDK GetSessionIds SDK is not initialized");
            return {};
        }
        //通过_sessionManager获取所有会话列表
        return _sessionManager.GetSessionsLists();
    }

    //删除会话
    bool ChatSDK::DeleteSession(const std::string& sessionId)
    {
        //检测SDK是否初始化完成
        if(!_isInit)
        {
            ERR("ChatSDK DeleteSession SDK is not initialized");
            return false;
        }
        //通过_sessionManager删除会话
        bool ret= _sessionManager.DeleteSession(sessionId);
        if(!ret)
        {
            ERR("ChatSDK DeleteSession DeleteSession {} failed",sessionId);
            return false;
        }

        INFO("ChatSDK DeleteSession DeleteSession {} success",sessionId);
        return true;
    }
    //获取可用的模型信息
    std::vector<ModelInfo> ChatSDK::GetAvailableModels() const
    {
        //检测sdk是否初始化完成
        if(!_isInit)
        {
            ERR("ChatSDK GetAvailableModels SDK is not initialized");
            return {};
        }
        //        std::string _model_name;//模型名
        //std::string _model_desc;//模型描述
        //std::string _provider;//模型提供者
        //std::string _endpoint;//模型API地址
        //bool _isAvailable;//模型是否可用

        //遍历所有模型，获取可用的模型信息利用_llmManager
        return _llmManager.GetAvailableModels();

    }
    //给模型发送消息，以全量方式返回
    std::string ChatSDK::SendMessage(const std::string& sessionId,const std::string& message)
    {
        //检测SDK是否初始化完成
        if(!_isInit)
        {
            ERR("ChatSDK SendMessages SDK is not initialized");
            return "";
        }
        //需要获得三个参数1. 模型名称2. 消息列表 3.请求参数
        //获取sessionId对应的session对象需要
        auto session = _sessionManager.GetSessionInfo(sessionId);
        if(!session)
        {
            ERR("ChatSDK SendMessages Session {} not found",sessionId);
            return "";
        }

        //构造历史消息 第二个参数
        Message userMessage("user",message);
        //将当前这个消息加入到会话消息列表中，方便直接获取历史消息
        _sessionManager.AddMessage(sessionId,userMessage);
        auto historyMessages = _sessionManager.GetSessionMessages(sessionId);//获取历史消息vector<Message>

        //构建请求参数Param ---第三个参数
        auto it=_modelConfigs.find(session->_model_name);
        if(it==_modelConfigs.end())
        {
            ERR("ChatSDK SendMessages Model {} not found",session->_model_name);
            return "";
        }
        std::map<std::string,std::string> requestParam;
        requestParam["temperature"]=std::to_string(it->second->_temperature);
        requestParam["max_tokens"]=std::to_string(it->second->_max_tokens);
        
        //使用LLMManager发送消息，返回模型回复
        auto response = _llmManager.SendMessage(session->_model_name,historyMessages,requestParam);
        if(response.empty())
        {
            ERR("ChatSDK SendMessages SendMessages {} failed",session->_model_name);
            return "";
        }
        //添加助手消息(模型的回复)，并且更新会话时间戳
        Message assistantMessage("assistant",response);
        //将刚才发送的消息加入到会话消息列表中，方便直接获取历史消息
        _sessionManager.AddMessage(sessionId,assistantMessage);
        _sessionManager.UpdateSessionTimestamp(sessionId);
        return response;
    }

    //给模型发送消息，以流式方式返回
    std::string ChatSDK::SendMessageStream(const std::string& sessionId,const std::string& message
        ,const std::function<void(const std::string&,bool)> callback)
    {
        //检测SDK是否初始化完成
        if(!_isInit)
        {
            ERR("ChatSDK SendStreamMessages SDK is not initialized");
            return "";
        }
        //需要获得四个参数1. 模型名称2. 消息列表 3.请求参数 4.回调函数
        //获取sessionId对应的session对象需要
        auto session = _sessionManager.GetSessionInfo(sessionId);
        if(!session)
        {
            ERR("ChatSDK SendStreamMessages Session {} not found",sessionId);
            return "";
        }

        //构造历史消息 第二个参数
        Message userMessage("user",message);
        //将当前这个消息加入到会话消息列表中，方便直接获取历史消息
        _sessionManager.AddMessage(sessionId,userMessage);
        auto historyMessages = _sessionManager.GetSessionMessages(sessionId);//获取历史消息vector<Message>

        //构建请求参数Param ---第三个参数
        auto it=_modelConfigs.find(session->_model_name);
        if(it==_modelConfigs.end())
        {
            ERR("ChatSDK SendStreamMessages Model {} not found",session->_model_name);
            return "";
        }
        std::map<std::string,std::string> requestParam;
        requestParam["temperature"]=std::to_string(it->second->_temperature);
        requestParam["max_tokens"]=std::to_string(it->second->_max_tokens);

        
        //调用LLMManager发送消息，返回模型回复
        auto response = _llmManager.SendMessageStream(session->_model_name,historyMessages,requestParam,callback);
        if(response.empty())
        {
            ERR("ChatSDK SendStreamMessages SendStreamMessages {} failed",session->_model_name);
            return "";
        }
        //添加助手消息(模型的回复)，并且更新会话时间戳
        Message assistantMessage("assistant",response);
        //将刚才发送的消息加入到会话消息列表中，方便直接获取历史消息
        _sessionManager.AddMessage(sessionId,assistantMessage);
        _sessionManager.UpdateSessionTimestamp(sessionId);
        INFO("ChatSDK SendStreamMessages SendStreamMessages {} success",sessionId);
        return response;
    }
        
}
