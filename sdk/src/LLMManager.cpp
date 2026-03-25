#include"../include/LLMManager.h"
#include"../include/util/MyLog.h"
#include"../include/common.h"
namespace ai_chat_sdk   
{
    //注册LLM提供者
    bool LLMManager::RegisterProvider(const std::string& modelName,std::unique_ptr<LLMProvider> provider)
    {
        //参数检测
        if(!provider)
        {
            ERR("Provider is nullptr");
            return false;
        }
        //unique_ptr不支持拷贝赋值，只能移动，通过move方式将资源转移给当前对象
        _providers[modelName] = std::move(provider);
        //添加模型信息
        _modelInfos[modelName] = ModelInfo(modelName);

        //模型初始化成功
        INFO("register provider sucess modelName={}",modelName);
        return true;
    }
    //初始化指定模型
    bool LLMManager::InitModel(const std::string& modelName,const std::map<std::string , std::string>& modelParam)  
    {
        //检测模型是否注册
        auto it=_providers.find(modelName);
        if(it==_providers.end())
        {   
            ERR("Model {} not registered",modelName);
            return false;
        }

        //模型已经注册成功，可以初始化该模型
        bool isSuccess=it->second->InitModel(modelParam);
        if(isSuccess)//初始化成功
        {
            _modelInfos[modelName]._isAvailable=true;
            _modelInfos[modelName]._model_desc=it->second->GetModelDesc();
            INFO("init model {} success",modelName);
        }
        else
        {
            ERR("init model {} fail",modelName);
        }
        return isSuccess;
    }
    //获取可用模型
    std::vector<ModelInfo> LLMManager::GetAvailableModels() const
    {
        std::vector<ModelInfo> models;
        //将数组存储的模型取出去
        for(const auto& pair : _modelInfos)
        {
            if(pair.second._isAvailable)//如果模型可用
            {
                models.push_back(pair.second);
            }
        }
        return models;
    }
    //检查模型是否可用
    bool LLMManager::IsModelAvailable(const std::string& modelName) const
    {
        auto it=_modelInfos.find(modelName);
        if(it==_modelInfos.end())//找不到
        {
            return false;
        }
        return it->second._isAvailable;
    }
    // 发送消息给指定模型
    std::string LLMManager::SendMessage(const std::string& modelName,const std::vector<Message>& messages,const std::map<std::string,std::string>& requestParam)
    {
        //检测模型是否注册
        auto it=_providers.find(modelName);
        if(it==_providers.end())//找不到
        {
            ERR("Model {} not registered",modelName);
            return "";
        }
        //检测模型是否可用
        if(!it->second->IsAvailable())
        {
            ERR("Model not available modelName={}",modelName);
            return "";
        }
        //模型已经注册并且已经初始化成功-->调用模型提供者的发送消息方法
        return it->second->SendMessage(messages,requestParam);
    }

    //流式发送消息给指定模型
    std::string LLMManager::SendMessageStream(const std::string& modelName,const std::vector<Message>& messages,const std::map<std::string,std::string>& requestParam,const std::function<void(const std::string&,bool)>& callback)
    {
        //检测模型是否注册
        auto it=_providers.find(modelName);
        if(it==_providers.end())//找不到
        {
            ERR("Model {} not registered",modelName);
            return "";
        }
        //检测模型是否可用
        if(!it->second->IsAvailable())
        {
            ERR("Model not available modelName={}",modelName);
            return "";
        }

        return it->second->SendMessageStream(messages,requestParam,callback);
    }

}