#pragma once
#include"LLMProvider.h"
#include<string>
namespace ai_chat_sdk
{
    //LLM供应商接口
    class ChatGPTProvider : public LLMProvider
    {
    public:
        //初始化模型
        virtual bool InitModel(const std::map<std::string,std::string>& modelconfig);

        //获取模型名称
        virtual std::string GetModelName( ) const;
        //获取模型描述
        virtual std::string GetModelDesc( ) const;
        //检测模型是否有效
        virtual bool IsAvailable() const ;

        //发送消息，全量返回
        virtual std::string SendMessage(const std::vector<ai_chat_sdk::Message>& message,const std::map<std::string,std::string>& requestParam);
        
        //发送消息，增量返回，流式响应
        //callback: 对模型返回的增量数据如何处理，第一个参数为增量数据，第二个参数为是否为最后一个增量数据
        virtual std::string SendMessageStream(const std::vector<ai_chat_sdk::Message>& message,
            const std::map<std::string,std::string>& requestParam
            ,std::function<void(const std::string&,bool)> callback);
        private:
        //标记模型是否有效
        bool _isAvailable=false;
        //API密钥
        std::string _apikey;
        std::string _endpoint;    
    };
}