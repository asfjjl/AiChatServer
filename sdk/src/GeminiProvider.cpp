#include "../include/GeminiProvider.h"
#include "../include/LLMProvider.h"
#include <jsoncpp/json/json.h>
#include <httplib.h>
#include <string>
namespace ai_chat_sdk
{
    // 初始化模型
    bool GeminiProvider::InitModel(const std::map<std::string, std::string> &modelconfig)
    {
        // 寻找api密钥,对apikey进行初始化
        auto it = modelconfig.find("apikey");
        // 找不到就无法通信
        if (it == modelconfig.end())
        {
            ERR("GeminiProvider InitModel: apikey not found");
            return false;
        }
        else
        {
            _apikey = it->second;
        }
        // 初始化Base url
        it = modelconfig.find("endpoint");
        // 找不到就按默认值初始化
        if (it == modelconfig.end())
        {   
            _endpoint="https://generativelanguage.googleapis.com";
            INFO("用户未设定gemini endpoint, 默认使用 {}", _endpoint);
        }
        else
        {
            _endpoint = it->second;
        }

        // 找到了api就设置为可以通信
        _isAvailable = true;
        INFO("GeminiProvider InitModel success , endpoint: {}", _endpoint);
        return true;
    }

    // 检测模型是否可用
    bool GeminiProvider::IsAvailable() const
    {
        return _isAvailable;
    }
    // 获取模型名称
    std::string GeminiProvider::GetModelName() const
    {
        return "gemini-2.0-flash";
    }
    // 获取模型描述信息
    std::string GeminiProvider::GetModelDesc() const    
    {
        return "Gemini 2.0 Flash 是 Google 发布的一个基于 Transformer 架构的大型语言模型，用于生成自然语言文本。它可以用于问答、文本生成、翻译等任务。";
    }
    //发送消息，全量返回
    std::string GeminiProvider::SendMessage(const std::vector<ai_chat_sdk::Message> &messages,const std::map<std::string,std::string>& requestParam)
    {
        // 检查模型是否可用
        if (!IsAvailable())
        {
            ERR("GeminiProvider SendMessage: model not available");
            return "";
        }
        //构造请求参数
        double temperature=0.7;
        if(requestParam.find("temperature")!=requestParam.end())
        {
            temperature=std::stod(requestParam.at("temperature"));
        }
        int max_tokens=2048;
        if(requestParam.find("max_tokens")!=requestParam.end())
        {
            max_tokens=std::stoi(requestParam.at("max_tokens"));
        }

        //构建历史消息
        Json::Value messagesArray;
        for(const auto& msg:messages)
        {
            Json::Value messageObj(Json::objectValue);
            messageObj["role"]=msg._role;
            messageObj["parts"][0]["text"]=msg._content;
            messagesArray.append(messageObj);
        }
        //构建请求体
        Json::Value requestBody(Json::objectValue);
        requestBody["model"]=GetModelName();
        requestBody["messages"]=messagesArray;
        requestBody["temperature"]=temperature;
        requestBody["max_tokens"]=max_tokens;

        //序列化请求体
        Json::StreamWriterBuilder writerBuilder;
        writerBuilder["indentation"] = ""; // 无缩进
        std::string requestBodyStr = Json::writeString(writerBuilder, requestBody);

        //创建HTTP客户端
        httplib::Client client(_endpoint);
        //设置连接超时时间,与读取超时时间
        client.set_connection_timeout(30,0);
        client.set_read_timeout(300,0);
        client.set_proxy("127.0.0.1",7890);

        INFO("GeminiProvider SendMessage: proxy set to 127.0.0.1:7890");

        //设置请求头
        httplib::Headers headers={
            {"Authorization", "Bearer " +_apikey}
        };

        //发送Post请求
        auto res = client.Post("/v1beta/openai/chat/completions",headers,requestBodyStr,"application/json");
        if(!res)
        {
            ERR("GeminiProvider SendMessage: request failed, error: {}", httplib::to_string(res.error()));
            return "";
        }
        INFO("GeminiProvider SendMessage: response status: {}",res->status);
        INFO("GeminiProvider SendMessage: response body: {}",res->body);

        //检测响应是否成功
        if(res->status!=200)
        {
            ERR("GeminiProvider SendMessage: response status not 200");
            return "";
        }
        //解析响应体
        Json::Value responseBody;
        Json::CharReaderBuilder readerBuilder;
        std::stringstream responseStream(res->body);
        std::string jsonerr;
        if(!Json::parseFromStream(readerBuilder,responseStream,&responseBody,&jsonerr))
        {
            ERR("GeminiProvider SendMessage: response to parse reponse body,error:{}",jsonerr);
            return "";
        }
        
        //解析模型的响应内容
        if(responseBody.isMember("choices")&&responseBody["choices"].isArray()&&responseBody["choices"].size()>0)
        {
            Json::Value choice = responseBody["choices"][0];
            if(choice.isMember("message")&&choice["message"].isMember("content"))
            {
                std::string reply=choice["message"]["content"].asString();
                INFO("GeminiProvider SendMessage: response reply: {}",reply);
                return reply;
            }
        }
        ERR("Invalid response body from Gemini API");
        return "";

    }

    // 发送消息，流式返回
    std::string GeminiProvider::SendMessageStream(const std::vector<ai_chat_sdk::Message> &messages,
                                                    const std::map<std::string, std::string> &requestParam, std::function<void(const std::string &, bool)> callback)
    {
        // 检查模型是否可用
        if (!IsAvailable())
        {
            ERR("GeminiProvider SendMessageStream: model not available");
            return "";
        }
        //构造请求参数
        double temperature=0.7;
        if(requestParam.find("temperature")!=requestParam.end())
        {
            temperature=std::stod(requestParam.at("temperature"));
        }
        int max_tokens=2048;
        if(requestParam.find("max_tokens")!=requestParam.end())
        {
            max_tokens=std::stoi(requestParam.at("max_tokens"));
        }

        //构造历史消息
        Json::Value messagesArray;
        for(const auto& msg:messages)
        {
            Json::Value messageObj(Json::objectValue);
            messageObj["role"]=msg._role;
            messageObj["parts"][0]["text"]=msg._content;
            messagesArray.append(messageObj);
        }
        //构建请求体
        Json::Value requestBody(Json::objectValue);
        requestBody["model"]=GetModelName();
        requestBody["messages"]=messagesArray;
        requestBody["temperature"]=temperature;
        requestBody["max_tokens"]=max_tokens;
        requestBody["stream"]=true;

        //序列化请求体
        Json::StreamWriterBuilder writerBuilder;
        writerBuilder["indentation"] = ""; // 无缩进
        std::string requestBodyStr = Json::writeString(writerBuilder, requestBody);

        //创建HTTP客户端
        httplib::Client client(_endpoint);
        //设置连接超时时间,与读取超时时间
        client.set_connection_timeout(60,0);
        client.set_read_timeout(300,0);
        client.set_proxy("127.0.0.1",7890);

        //设置请求头
        httplib::Headers headers={
            {"Authorization", "Bearer " +_apikey}
        };

        //流式处理的相关变量
        std::string buffer;
        bool gotError=false;
        std::string errorMsg;
        int statusCode=0;
        bool streamFinish=false;//是否完成流式处理
        std::string fullData;//完整的响应数据

        //创建请求对象
        httplib::Request request;
        request.method="POST";
        request.path="/v1beta/openai/chat/completions";
        request.headers=headers;
        request.body=requestBodyStr;

        //处理响应头
        request.response_handler=[&](const httplib::Response& res)
        {
            if(statusCode!=200)
            { 
                gotError=true;
                errorMsg="response status not 200";
                return false;
            }
            return true;
        };
        //处理流式响应体
        request.content_receiver=[&](const char* data,size_t dataLength,size_t offset,size_t totalLength)
        {
            if(gotError)
            {
                return false;
            }
            //将数据添加到缓冲区
            buffer.append(data,dataLength);
            //处理所有的增量数据
            size_t pos=0;
            while((pos=buffer.find("\n\n"))!=std::string::npos)
            {
                //提取增量数据
                std::string line=buffer.substr(0,pos);
                //移除已处理的数据
                buffer.erase(0,pos+2);
                if(line.empty()||line[0]==':')//忽略空行和注释行
                {
                    continue;
                }
                if(line.compare(0,6,"data: ")==0)
                {
                    std::string dataStr=line.substr(6);//移除"data: "前缀

                    //处理结尾标记
                    if(dataStr=="[DONE]")//结束
                    {
                        streamFinish=true;
                        return true;
                    }
                    //对dataStr进行反序列化
                    Json::Value chunk;
                    Json::CharReaderBuilder reader;
                    std::stringstream ss(dataStr);
                    std::string errors;
                
                    if(!Json::parseFromStream(reader,ss,&chunk,&errors))
                    {
                        ERR("GeminiProvider SendMessageStream: parse json chunk failed,errors:{}",errors);
                        return false;
                    }
                    //检测json对象是否包含choices
                    //检测choices是否为数组
                    //检测choices数组是否为空
                    //message==choices[0]
                    //检测message中是否包含delta
                    //检测message的delta中是否包含content
                    if(chunk.isMember("choices")&&chunk["choices"].isArray()&&chunk["choices"].size()!=0)
                    {
                        Json::Value choice=chunk["choices"][0];
                        if(choice.isMember("delta")&&choice["delta"].isObject()&&choice["delta"].isMember("content"))
                        {
                            std::string deltaContent=choice["delta"]["content"].asString();
                            fullData+=deltaContent;
                            callback(deltaContent,false);
                        }
                    }
                }
            }

            return true;
        };
        //给模型发送请求
        auto res=client.send(request);
        if(!res)
        {
            ERR("GeminiProvider SendMessageStream: send request failed,error:{}",httplib::to_string(res.error()));
            return "";
        }
        //确保流式操作正式结束
        if(!streamFinish)
        {
            WRN("stream ended without [DONE] marker");
            callback("",true);
        }
        return fullData;
    }
}