#pragma once
#include<string>
#include<ctime>
#include<vector>
#include<map>
#include<unordered_map>
#include<functional>
namespace ai_chat_sdk
{
    //消息结构
    struct Message
    {
        
     //构造函数
     Message( const std::string& role="", const std::string& content="")
        :  _role(role), _content(content)
     {
        _timestamp = std::time(nullptr);
     }

        std::string _messageid;//消息ID 
        std::string _role;//角色如user等
        std::string _content;//消息内容
        std::time_t _timestamp;//时间戳
    };

    //模型的公共配置信息
    struct Config
    {
        std::string _model_name;//模型名
        double _temperature=0.7;//温度，控制模型生成的随机性
        int _max_tokens=2048;//最大token数
        
        virtual ~Config()=default;//添加虚函数为了实现向下转型的安全性
    };
    
    //API方式接入云端模型               
    //负责配置云端模型
    struct ApiConfig :public Config
    {
        std::string _apikey;//API密钥
    };

    //通过Ollama本地接入模型不需要apikey密钥
    //负责配置Ollama本地模型
    struct OllamaConfig :public Config
    {
        //模型名称
        std::string _model_name;
        //模型描述信息
        std::string _model_desc;
        //模型API endpoint Base url
        std::string _endpoint;

    };
    //LLM信息
    struct ModelInfo
    {
        std::string _model_name;//模型名
        std::string _model_desc;//模型描述
        std::string _provider;//模型提供者
        std::string _endpoint;//模型API地址
        bool _isAvailable;//模型是否可用

        ModelInfo(const std::string& model_name="",const std::string& model_desc="",std::string provider="",std::string endpoint="")
        :_model_name(model_name),_model_desc(model_desc),_provider(provider),_endpoint(endpoint)
        {
            _isAvailable=false;
        }

        
    };
    //会话信息
    struct Session
    {
    public:
        std::string _sessionid;//会话ID
        std::string _model_name;//模型名
        std::vector<Message> _messages;//消息列表
        std::time_t _createAt;//创建时间戳
        std::time_t _updateAt;//更新时间戳

        //构造函数
        Session(const std::string model_name="")
        :_model_name(model_name)
        {
        }
    };
}