#include "../include/OllamaLLMProvider.h"
#include "../include/LLMProvider.h"
#include <jsoncpp/json/json.h>
#include <httplib.h>
#include <string>

namespace ai_chat_sdk
{
    //初始化模型
    bool OllamaLLMProvider::InitModel(const std::map<std::string,std::string>& modelconfig)
    {
        //初始化模型名称
        if(modelconfig.find("model_name")==modelconfig.end())
        {
            ERR("OllamaLLMProvider::InitModel model_name not found");
            return false;
        }
        _modelName=modelconfig.at("model_name");
        //初始化模型描述
        if(modelconfig.find("model_desc")==modelconfig.end())
        {
            ERR("OllamaLLMProvider::InitModel model_desc not found");
            return false;
        }
        _modelDesc=modelconfig.at("model_desc");
        //初始化endpoint
        if(modelconfig.find("endpoint")==modelconfig.end())
        {
            ERR("OllamaLLMProvider::InitModel endpoint not found");
            return false;
        }
        _endpoint=modelconfig.at("endpoint");
        _isAvailable=true;
        return true;
    }
    //获取模型名称
    std::string OllamaLLMProvider::GetModelName( ) const
    {
        return _modelName;
    }
    //获取模型描述
    std::string OllamaLLMProvider::GetModelDesc( ) const
    {
        return _modelDesc;
    }
    //检测模型是否有效
    bool OllamaLLMProvider::IsAvailable() const 
    {
        return _isAvailable;
    }
            //发送消息，全量返回
        std::string OllamaLLMProvider::SendMessage(const std::vector<ai_chat_sdk::Message>& message,const std::map<std::string,std::string>& requestParam)
        {
            //判断模型是否有效
            if(!IsAvailable())
            {
                ERR("OllamaLLMProvider::SendMessage model not available");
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
            Json::Value messagesArray(Json::arrayValue);
            for(const auto& msg:message)
            {
                Json::Value messageObj(Json::objectValue);
                messageObj["role"]=msg._role;
                messageObj["content"]=msg._content;
                messagesArray.append(messageObj);
            }
            //构造请求体
            //温度和最大token数放到options中
            Json::Value options(Json::objectValue);
            options["temperature"]=temperature;
            options["num_ctx"]=max_tokens;//最大tokens 是 num_ctx

            Json::Value requestBody;
            requestBody["model"]=GetModelName();
            requestBody["messages"]=messagesArray;
            requestBody["options"]=options;
            //流式不开
            requestBody["stream"]=false;

            //序列化请求体
            Json::StreamWriterBuilder writerBuilder;
            writerBuilder["indentation"]="";
            std::string requestBodyStr=Json::writeString(writerBuilder,requestBody);
            //创建http客户端
            httplib::Client client(_endpoint.c_str());
            client.set_connection_timeout(100,0);
            client.set_read_timeout(600,0);
            //请求头
            httplib::Headers headers={
                {"Content-Type","application/json"}
            };

            //发送post请求
            auto res=client.Post("/api/chat",headers,requestBodyStr,"application/json");
            if(!res)
            {
                ERR("OllamaLLMProvider::SendMessage failed to send request,error:{}",httplib::to_string(res.error()));
                return "";
            }
            INFO("OllamaLLMProvider::SendMessage response status:{}",res->status);
            INFO("OllamaLLMProvider::SendMessage response body:{}",res->body);
            //检测发送是否成功
            if(res->status!=200)
            {
                ERR("OllamaLLMProvider::SendMessage failed to send request,status:{}",std::to_string(res->status));
                return "";
            }

            //反序列化
            Json::Value responseBody;
            Json::CharReaderBuilder readerBuilder;//
            std::string errors;
            std::istringstream responseBodyStream(res->body);
            if(!Json::parseFromStream(readerBuilder,responseBodyStream,&responseBody,&errors))
            {
                ERR("OllamaLLMProvider::SendMessage failed to parse response body,error:{}",errors);
                return "";
            } 

            //获取模型返回消息
            std::string modelResponse="";
            if(responseBody.isMember("message")&&responseBody["message"].isObject()&&responseBody["message"].isMember("content"))
            {
                modelResponse=responseBody["message"]["content"].asString();
                INFO("OllamaLLMProvider::SendMessage model response:{}",modelResponse);
                return modelResponse;
            }

            ERR("OllamaLLMProvider::SendMessage failed to get model response");
            return "";
        }
        //发送消息，增量返回，流式响应
        //callback: 对模型返回的增量数据如何处理，第一个参数为增量数据，第二个参数为是否为最后一个增量数据
        std::string OllamaLLMProvider::SendMessageStream(const std::vector<ai_chat_sdk::Message>& message,
            const std::map<std::string,std::string>& requestParam
            ,std::function<void(const std::string&,bool)> callback)
            {
                //判断模型是否有效
                if(!IsAvailable())
                {
                    ERR("OllamaLLMProvider::SendMessageStream model not available");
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
                Json::Value messagesArray(Json::arrayValue);
                for(const auto& msg:message)
                {
                    Json::Value messageObj(Json::objectValue);
                    messageObj["role"]=msg._role;
                    messageObj["content"]=msg._content;
                    messagesArray.append(messageObj);
                }
                //构建请求体
                //温度和最大token数放到options中
                Json::Value options(Json::objectValue);
                options["temperature"]=temperature;
                options["num_ctx"]=max_tokens;//最大tokens 是 num_ctx

                Json::Value requestBody;
                requestBody["model"]=GetModelName();
                requestBody["messages"]=messagesArray;
                requestBody["options"]=options;
                //流式开
                requestBody["stream"]=true;

                //序列化请求体
                Json::StreamWriterBuilder writerBuilder;
                writerBuilder["indentation"]="";
                std::string requestBodyStr=Json::writeString(writerBuilder,requestBody);
                //创建http客户端
                httplib::Client client(_endpoint.c_str());
                client.set_connection_timeout(100,0);
                client.set_read_timeout(600,0);
                //请求头
                httplib::Headers headers={
                    {"Content-Type","application/json"}
                };

                //流式处理变量
                std::string buffer;
                bool gotError=false;//是否获取到错误信息
                std::string errorMsg;//错误信息
                int statusCode=0;//响应状态码
                bool streamFinished=false;//是否完成流式处理
                std::string fullData;

                //创建请求对象
                httplib::Request request;
                request.method="POST";
                request.path="/api/chat";
                request.headers=headers;
                request.body=requestBodyStr;
                //响应头处理
                request.response_handler=[&](const httplib::Response& res)->bool
                {
                    statusCode=res.status;
                    if(statusCode!=200)
                    {
                        gotError=true;
                        errorMsg="OllamaLLMProvider::SendMessageStream failed,status:"+std::to_string(statusCode);
                        // 通过 callback 发送错误信息给前端
                        callback("ERROR: "+errorMsg,true);
                        return false;
                    }
                    return true;
                };

                //内容接收器
                request.content_receiver=[&](const char* data,size_t dataLen,size_t offset,size_t totalLen)->bool
                {
                    if(gotError)
                    {
                        return false;//终止接收
                    }
                    buffer.append(data,dataLen);
                    INFO("OllamaLLMProvider::SendMessageStream received data:{}",buffer);

                    size_t pos=0;
                    //一个换行
                    while((pos=buffer.find("\n",pos))!=std::string::npos)
                    {
                        std::string chunk=buffer.substr(0,pos);
                        buffer.erase(0,pos+1);
                        if(chunk.empty())
                        {
                            continue;
                        }
                        //反序列化

                        Json::Value chunkJson;
                        Json::CharReaderBuilder readerBuilder;
                        std::string errors;
                        std::istringstream chunkStream(chunk);
                        if(!Json::parseFromStream(readerBuilder,chunkStream,&chunkJson,&errors))
                        {
                            gotError=true;
                            errorMsg="OllamaLLMProvider::SendMessageStream failed,parse chunk failed:"+errors;
                            return false;
                        }
                        //处理结束标记
                        //done 字段存在且其值在转换为布尔后为 true（例如 true、非零数字、非空字符串），条件即成立
                        if(chunkJson.get("done",false).asBool())//看数据是否发送完成
                        {
                            streamFinished=true;
                            callback("",true);//返回结束标记
                            continue;
                        }

                        //提取增量数据
                        if(chunkJson.isMember("message")&&chunkJson["message"].isMember("content"))
                        {
                            std::string delta=chunkJson["message"]["content"].asString();
                            fullData+=delta;
                            callback(delta,false);//返回增量数据
                        }
                    }
                    return true;
                };
                //给ollama服务器发送请求
                auto response=client.send(request);
                if(!response)
                {
                    gotError=true;
                    errorMsg="OllamaLLMProvider::SendMessageStream failed,send request failed:"+httplib::to_string(response.error());
                    // 通过 callback 发送错误信息给前端
                    callback("ERROR: "+errorMsg,true);
                    return "";
                }
                //确保流式响应正常结束
                if(!streamFinished)
                {
                    errorMsg="OllamaLLMProvider::SendMessageStream failed,stream not finished";
                    // 通过 callback 发送错误信息给前端
                    callback("ERROR: "+errorMsg,true);
                    return "";
                }
                return fullData;
            }
}