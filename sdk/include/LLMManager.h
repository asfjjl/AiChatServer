#pragma once
#include<map>
#include<memory>
#include"LLMProvider.h"

 
namespace ai_chat_sdk
{
    class LLMManager
    {
    public:
        //注册LLM提供者
        bool RegisterProvider(const std::string& modelName,std::unique_ptr<LLMProvider> provider);

        //初始化指定模型
        bool InitModel(const std::string& modelName,const std::map<std::string , std::string>& modelParam);

        // 获取可用模型
        std::vector<ModelInfo> GetAvailableModels() const;

        //检查模型是否可用
        bool IsModelAvailable(const std::string& modelName) const;

        // 发送消息
        std::string SendMessage(const std::string& modelName,const std::vector<Message>& messages,const std::map<std::string,std::string>& requestParam);

        // 发送消息流
        std::string SendMessageStream(const std::string& modelName,const std::vector<Message>& messages,const std::map<std::string,std::string>& requestParam,const std::function<void(const std::string&,bool)>& callback);

    private:
        // key: 模型名称 value: 模型提供器
        std::map<std::string,std::unique_ptr<LLMProvider>> _providers;//基类指针
        //key: 模型名称  value: 模型信息
        std::map<std::string,ModelInfo> _modelInfos;

    };

}