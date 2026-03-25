#include "../include/ChatGPTProvider.h"
#include "../include/LLMProvider.h"
#include <jsoncpp/json/json.h>
#include <httplib.h>
#include <string>

namespace ai_chat_sdk
{
     // 初始化模型
    bool ChatGPTProvider::InitModel(const std::map<std::string, std::string> &modelconfig)
    {
        // 寻找api密钥,对apikey进行初始化
        auto it = modelconfig.find("apikey");
        // 找不到就无法通信
        if (it == modelconfig.end())
        {
            ERR("ChatGPTProvider InitModel: apikey not found");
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
            _endpoint="https://api.zhizengzeng.com";
            INFO("用户未设定gpt-4o-mini endpoint, 默认使用 {}", _endpoint);
        }
        else
        {
            _endpoint = it->second;
        }

        // 找到了api就设置为可以通信
        _isAvailable = true;
        INFO("ChatGPTProvider InitModel success endpoint: {}", _endpoint);
        return true;
    }

    // 检测模型是否可用
    bool ChatGPTProvider::IsAvailable() const
    {
        return _isAvailable;
    }
    // 获取模型名称
    std::string ChatGPTProvider::GetModelName() const
    {
        return "gpt-4o-mini";
    }
    // 获取模型描述信息
    std::string ChatGPTProvider::GetModelDesc() const
    {
        return "ChatGPT是OpenAI发布的一个基于Transformer架构的大型语言模型，用于生成自然语言文本。它可以用于问答、文本生成、翻译等任务。";
    }
    // 发送消息
    std::string ChatGPTProvider::SendMessage(const std::vector<ai_chat_sdk::Message> &messages,const std::map<std::string,std::string>& requestParam)
    {
        // 检查模型是否可用
        if (!IsAvailable())
        {
            ERR("ChatGPTProvider SendMessage: model not available");
            return "";
        }

        //构造请求参数
        double temperature = 0.7;
        int max_tokens = 2048;
        if(requestParam.find("temperature") != requestParam.end())
        {
            temperature=std::stod(requestParam.at("temperature"));
        }
        if(requestParam.find("max_tokens") != requestParam.end())
        {
            max_tokens = std::stoi(requestParam.at("max_tokens"));
        }
        //构建消息列表
        Json::Value messageArray(Json::arrayValue);
        for(const auto& message : messages)
        {
            Json::Value messageObj(Json::objectValue);
            messageObj["role"] = message._role;
            messageObj["content"] = message._content;
            messageArray.append(messageObj);
        }

        Json::Value requestBody(Json::objectValue);
        requestBody["model"] = GetModelName();
        requestBody["messages"] = messageArray;
        requestBody["temperature"] = temperature;
        requestBody["max_tokens"] = max_tokens;
        
        //序列化
        Json::StreamWriterBuilder writerBuilder;
        writerBuilder["indentation"] = "";
        std::string requestBodyStr = Json::writeString(writerBuilder, requestBody);

        //创建http客户端
        httplib::Client client(_endpoint.c_str());
        client.set_connection_timeout(30,0);
        client.set_read_timeout(60,0);
        //设置代理
        // client.set_proxy("127.0.0.1", 7897);//智增增不需要代理
        //设置请求头
        httplib::Headers headers = {
        {"Authorization", "Bearer " + _apikey},
        {"Content-Type", "application/json"}
        };
        //发送post请求
        auto res = client.Post("/v1/chat/completions",headers, requestBodyStr, "application/json");
        if (!res)
        {
            ERR("Network error: {}", httplib::to_string(res.error()));
            return "";
        }
        //检测响应是否成功
        if(res->status != 200)
        {
            ERR("ChatGPTProvider SendMessage POST request failed status: {}", res->status);
            return "";
        }

        INFO("ChatGPTProvider API reponse body: {}", res->body);

        //对模型返回的结果进行序列化
        Json::CharReaderBuilder reader;
        std::istringstream responseStream(res->body);
        Json::Value responseBody;
        std::string errors;
        if (!Json::parseFromStream(reader, responseStream, &responseBody, &errors))
        {
            ERR("ChatGPTProvider SendMessage POST request failed parse response body error: {}", errors);
            return "";
        }

        // 从响应体中提取模型返回的消息内容
        if(responseBody.isMember("choices") && responseBody["choices"].isArray() &&
         !responseBody["choices"].empty())        
        {
            auto choice = responseBody["choices"][0];
            if(choice.isMember("message")&&choice["message"].isObject()&& choice["message"].isMember("content"))
            {
                std::string replyString=choice["message"]["content"].asString();
                INFO("ChatGPTProvider SendMessage reply: {}", replyString);
                return replyString;
            }  
        }

        return "";
    }
    std::string ChatGPTProvider::SendMessageStream(const std::vector<ai_chat_sdk::Message>& message,
            const std::map<std::string,std::string>& requestParam
            ,std::function<void(const std::string&,bool)> callback)
            {
                // 检查模型是否可用
                if (!IsAvailable())
                {
                    ERR("ChatGPTProvider SendMessageStream: model not available");
                    return "";
                }
                //构造请求参数
                double temperature = 0.7;
                int max_tokens = 2048;
                if(requestParam.find("temperature") != requestParam.end())
                {
                    temperature=std::stod(requestParam.at("temperature"));
                }
                if(requestParam.find("max_tokens") != requestParam.end())
                {
                    max_tokens = std::stoi(requestParam.at("max_tokens"));
                }

                //构建消息列表
                Json::Value messageArray(Json::arrayValue);
                for(const auto& msg : message)
                {
                    Json::Value messageObj(Json::objectValue);
                    messageObj["role"] = msg._role;
                    messageObj["content"] = msg._content;
                    messageArray.append(messageObj);
                }
                //构建请求体
                Json::Value requestBody(Json::objectValue);
                requestBody["model"] = GetModelName();
                requestBody["messages"] = messageArray;
                requestBody["temperature"] = temperature;
                requestBody["max_tokens"] = max_tokens;
                requestBody["stream"] = true;

                //序列化
                Json::StreamWriterBuilder writerBuilder;
                writerBuilder["indentation"] = "";
                std::string requestBodyStr = Json::writeString(writerBuilder, requestBody);

                //创建http客户端
                httplib::Client client(_endpoint.c_str());
                client.set_connection_timeout(60,0);
                client.set_read_timeout(300,0);
                //设置代理
                // client.set_proxy("127.0.0.1", 7897);//智增增不需要代理
                //设置请求头
                httplib::Headers headers = {
                {"Authorization", "Bearer " + _apikey},
                {"Content-Type", "application/json"},
                {"Accept", "text/event-stream"}
                };
                
                //流式处理相关变量
                std::string buffer;//用于存储流式响应的缓冲区
                bool gotError=false;//用于标记是否收到错误响应
                std::string errorMsg;//用于存储错误消息
                int statusCode=0;//用于存储HTTP状态码
                bool streamFinish=false;//用于标记是否完成流式响应

                std::string fullResponse;//累计完整的响应内容

                //创建请求请求对象
                httplib::Request req;
                req.method="POST";
                req.path="/v1/chat/completions";
                req.headers=headers;
                req.body=requestBodyStr;

                //设置响应处理器
                req.response_handler=[&](const httplib::Response& res)
                {
                    statusCode=res.status;
                    if(statusCode!=200)
                    {
                        gotError=true;
                        errorMsg="ChatGPTProvider SendMessageStream POST request failed status code: "+std::to_string(statusCode);
                        return false;//请求失败，终止请求后面数据不接收了
                    }
                    return true;//继续接收数据
                };
                //设置数据接收处理器
                req.content_receiver=[&](const char* data,size_t dataLength,size_t offset,size_t totalLength)
                {
                    if(gotError)
                    {
                        return false;//收到错误响应，终止接收数据
                    }
                    buffer.append(data,dataLength);

                    INFO("ChatGPTProvider SendMessageStream: received data: {}",buffer);
                    //处理流式响应数据
                    size_t pos=0;
                    while((pos=buffer.find("\n\n",pos))!=std::string::npos)
                    {
                        std::string event=buffer.substr(0,pos);
                        buffer.erase(0,pos+2);//移除已处理的部分,包括"\n\n"这两个字符
                        //处理空行和注释
                        if(event.empty() || event[0]==':')
                        {
                            continue;//空行或注释，跳过
                        }
                        //解析事件类型和具体数据的位置
                        std::istringstream eventStream(event);
                        std::string eventType;
                        std::string eventData;
                        std::string line;
                        // while(std::getline(eventStream,line))
                        if(event.compare(0,6,"data: ")==0)
                        {//如果有event: 会走三次循环，event: 、data: 、\n
                            // if(line.empty())
                            // {
                            //     continue;//空行，跳过
                            // }
                            // //最新版的openai 有event字段，用于标识事件类型
                            // //其实智增增需要指定，一般情况下没有event
                            // if(line.compare(0,6,"event: ")==0)
                            // {
                            //     eventType=line.substr(6);//移除"event: "前缀
                            // }
                            // else if(line.compare(0,6,"data: ")==0)
                            // {
                            //     eventData=line.substr(6);//移除"data: "前缀   
                            // }
                            eventData=event.substr(6);//移除"data: "前缀  
                            // // 去除末尾的 \r 和 \n
                            // while (!eventData.empty() && (eventData.back() == '\r' || eventData.back() == '\n')) {
                            //     eventData.pop_back();
                            // }
                            if (eventData == "[DONE]") // 判断是否是最后一个数据块
                            {
                            streamFinish = true; // 设置流式响应完成标志
                            break;               // 跳出循环，结束接收数据
                            } 
                            //对模型返回的结果进行序列化
                            Json::Value modelDataJson;
                            Json::CharReaderBuilder reader;//创建JSON字符读取器构建器
                            std::string errs;
                            std::istringstream eventDataStream(eventData);
                            if(!Json::parseFromStream(reader,eventDataStream,&modelDataJson,&errs))
                            {
                                ERR("ChatGPTProvider SendMessageStream: parse JSON chunk failed: {}",errs);
                                continue;//解析JSON失败，跳过当前循环
                            }

                            //其实也不需要判断eventType因为一般情况下没有
                            if (modelDataJson.isMember("choices") &&
                            modelDataJson["choices"].isArray() &&
                            !modelDataJson["choices"].empty() &&
                            modelDataJson["choices"][0].isMember("delta") &&
                            modelDataJson["choices"][0]["delta"].isMember("content"))
                            {
                                std::string content = modelDataJson["choices"][0]["delta"]["content"].asString();
                                // 处理deltaContent例如追加到fullResponse
                                fullResponse += content;
                                // DBG("ChatGPTProvider SendMessageStream: received fullResponse: {}",fullResponse);
                                // 将本次解析出的模型返回的有效数据转给调用sendMessageStream函数的用户使用----callback
                                callback(content, false);
                            }
                        }
                    }
                    return true;//继续接收数据
                };
                
                auto result=client.send(req);
               
                if(!result)
                {
                    ERR("ChatGPTProvider SendMessageStream: send request failed: {}",httplib::to_string(result.error()));
                    return "";//请求失败，终止请求后面数据不接收了
                }
                //确保流式操作正确结束 
                if(!streamFinish)
                {
                    WRN("stream ended without response.completion");//流式操作未正确结束，可能是因为服务器端关闭了连接
                    return "";//流式操作未正确结束，终止请求后面数据不接收了
                }
                return fullResponse;
            }
}