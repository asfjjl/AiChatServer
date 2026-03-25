#include"ChatServer.h"
#include<ai_chat_sdk/util/MyLog.h>
#include<jsoncpp/json/json.h>
namespace ai_chat_server{

    ChatServer::ChatServer(const ServerConfig& config)
    {
        _sdk=std::make_shared<ai_chat_sdk::ChatSDK>();
        //配置支持的模型 云模型- deepseek-chat gpt-4o-mini gemini-2.0-flash
        //Ollama本地接入 deepseek-r1:1.5b
    
        //deepseek-chat
        auto deepseekConfig=std::make_shared<ai_chat_sdk::ApiConfig>();
        deepseekConfig->_model_name="deepseek-chat";
        deepseekConfig->_apikey=config._deepseek_apikey;
        deepseekConfig->_temperature=0.7;
        deepseekConfig->_max_tokens=2048;
    
        //gpt-4o-mini
        auto gptConfig=std::make_shared<ai_chat_sdk::ApiConfig>();
        gptConfig->_model_name="gpt-4o-mini";
        gptConfig->_apikey=config._chat_apikey;
        gptConfig->_temperature=0.7;
        gptConfig->_max_tokens=2048;

        //gemini-2.0-flash
        auto geminiConfig=std::make_shared<ai_chat_sdk::ApiConfig>();
        geminiConfig->_model_name="gemini-2.0-flash";
        geminiConfig->_apikey=config._gemini_apikey;
        geminiConfig->_max_tokens=2048;

        //Ollama本地接入 deepseek-r1:1.5b
        auto ollamaConfig=std::make_shared<ai_chat_sdk::OllamaConfig>();
        ollamaConfig->_model_name=config._ollama_modelname;
        ollamaConfig->_model_desc=config._ollama_modeldesc;
        ollamaConfig->_endpoint=config._ollama_endpoint;
        ollamaConfig->_temperature=config._temperature;
        ollamaConfig->_max_tokens=config._max_tokens;
        
        std::vector<std::shared_ptr<ai_chat_sdk::Config>> modelConfigs={deepseekConfig,gptConfig,geminiConfig,ollamaConfig};

        if(!_sdk->InitModel(modelConfigs))
        {
            ERR("SDK init model failed");
            return;
        }

        //创建http服务器
        _chat_server=std::make_unique<httplib::Server>();
        if(!_chat_server)
        {
            ERR("ChatServer constructor failed");
            return;
        }
    }

    bool ChatServer::Start()
    {
        if(_is_running)//已经在运行了
        {
            ERR("ChatServer is already running");
            return false;
        }
        //设置路由规则
        SetHttpRoutes();
        //设置静态资源的路径，图片、文档等
        //前端页面相关所有文件，都放在www目录下，前端页面名称命名为index.html
        //在httplib中，默认情况下，如果请求路径中只有ip和端口，httplib默认会使用index.html文件
        _chat_server->set_mount_point("/","./www");

        //为了让不卡服务器云，不卡主线程，服务器在单独的线程中运行
        std::thread serverThread([this](){
            _chat_server->listen(_config._host,_config._port);//传入要监听的主机和端口
            INFO("ChatServer start on{}:{}",_config._host,_config._port);
        });
        serverThread.detach();
        _is_running=true;
        return true;
    }

    void ChatServer::Stop()
    {
        if(!_is_running)//没有运行
        {
            ERR("ChatServer is not running");
            return;
        }
        if(_chat_server)
        {
            _chat_server->stop();//停止服务器
        }
        _is_running=false;
        INFO("ChatServer stop success");
    }

    bool ChatServer::IsRunning() const
    {
        //返回服务器是否正在运行
        return _is_running.load();
    }
    //构建错误响应
    std::string ChatServer::BuildResponse(const std::string& message,bool success)
    {
        Json::Value errorJson;
        errorJson["success"]=success;
        errorJson["message"]=message;
        
        //序列化
        Json::StreamWriterBuilder writerBuilder;
        std::string errorJsonStr=Json::writeString(writerBuilder,errorJson);
        return errorJsonStr;
    }

    //处理创建会话的请求 通过response来获取各种信息
    void ChatServer::HandleCreateSessionRequest(const httplib::Request& req,httplib::Response& res)
    {
        //RESTful API⻛格进⾏统一设计

        //获取请求参数，请求参数在请求体
        //通过反序列化拿到请求体的json格式
        Json::Value requestJson;
        Json::Reader reader;
        if(!reader.parse(req.body,requestJson))
        {
            std::string errorJsonStr=BuildResponse("parse request body failed,json format error");
            res.status=400;//客户端发送的请求有语法错误，服务器无法理解或处理请求
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //获取请求参数
        std::string modelName=requestJson.get("model","deepseek-chat").asString();

        //创建会话
        std::string sessionId=_sdk->CreateSession(modelName);
        if(sessionId.empty())
        {

            std::string errorJsonStr=BuildResponse("create session failed");
            res.status=500;//服务器内部错误
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //构建响应体
        Json::Value dataJson;
        dataJson["session_id"]=sessionId;
        dataJson["model"]=modelName;

        Json::Value responseJson;
        responseJson["success"]=true;
        responseJson["message"]="create session success";
        responseJson["data"]=dataJson;

        //序列化成
        Json::StreamWriterBuilder writerBuilder;    
        std::string responseJsonStr=Json::writeString(writerBuilder,responseJson);
        res.status=200;//请求成功
        res.set_content(responseJsonStr,"application/json");    

    }
    //处理获取会话列表的请求
    void ChatServer::HandleGetSessionListRequest(const httplib::Request& req,httplib::Response& res)
    {
        //获取会话列表
        std::vector<std::string> sessionIds=_sdk->GetAllSessionLists();

        //构建session信息
        Json::Value dataArray(Json::arrayValue);
        for(const auto& sessionId:sessionIds)
        {
            auto session=_sdk->GetSession(sessionId);
            if(session)
            {
                Json::Value sessionJson ;
                sessionJson["id"]=sessionId;
                sessionJson["model"]=session->_model_name;
                sessionJson["created_at"]=session->_createAt;
                sessionJson["updated_at"]=session->_updateAt;
                sessionJson["message_count"]=session->_messages.size();
                if(session->_messages.size()>0)
                {
                    sessionJson["first_user_message"]=session->_messages.front()._content;
                }
                dataArray.append(sessionJson);
            }
        }

        //构建响应体
        Json::Value responseJson;
        responseJson["success"]=true;
        responseJson["message"]="get session list success";
        responseJson["data"]=dataArray;

        //序列化
        Json::StreamWriterBuilder writerBuilder;
        std::string responseJsonStr=Json::writeString(writerBuilder,responseJson);
        res.status=200;//请求成功
        res.set_content(responseJsonStr,"application/json");    

    }
    //处理获取模型列表请求
    void ChatServer::HandleGetModelListRequest(const httplib::Request& req,httplib::Response& res)
    {
        //获取支持的模型列表
        auto modelLists=_sdk->GetAvailableModels();

        //构建响应体
        Json::Value dataArray(Json::arrayValue);
        for(const auto& modelInfo : modelLists)
        {
            Json::Value modelJson;
            modelJson["name"]=modelInfo._model_name;
            modelJson["description"]=modelInfo._model_desc;

            dataArray.append(modelJson);
        }
        Json::Value responseJson;
        responseJson["success"]=true;
        responseJson["message"]="get model list success";
        responseJson["data"]=dataArray;

        //序列化
        Json::StreamWriterBuilder writerBuilder;
        std::string responseJsonStr=Json::writeString(writerBuilder,responseJson);
        res.status=200;//请求成功
        res.set_content(responseJsonStr,"application/json");    
    }   
    //处理删除会话请求
    void ChatServer::HandleDeleteSessionRequest(const httplib::Request& req,httplib::Response& res)
    {
        std::string sessionId = req.path_params.at("session_id");

        //删除会话
        bool ret=_sdk->DeleteSession(sessionId);
        if(ret)
        {
            //这个只需要设置两个字段 success message 就可以了
            std::string errorJsonStr=BuildResponse("delete session success",true);
            res.status=200;//请求成功
            res.set_content(errorJsonStr,"application/json");
            return;
        }
        else
        {
            std::string errorJsonStr=BuildResponse("delete session failed");
            res.status=404;//会话不存在
            res.set_content(errorJsonStr,"application/json");
            return;
        }

    }
    //处理获取历史消息请求
    void ChatServer::HandleGetHistoryMessagesRequest(const httplib::Request& req,httplib::Response& res)
    {
        // //也要获取路径参数会话id
        // std::string sessionId=req.matches[1];
        std::string sessionId = req.path_params.at("session_id");
        //获取会话
        auto session=_sdk->GetSession(sessionId);
        if(!session)
        {
            std::string errorJsonStr=BuildResponse("get history messages failed");
            res.status=404;//会话不存在
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //构建历史消息列表
        Json::Value dataArray(Json::arrayValue);
        for(const auto& message : session->_messages)
        {
            Json::Value messageJson;
            messageJson["id"]=message._messageid;
            messageJson["role"]=message._role;
            messageJson["content"]=message._content;
            messageJson["timestamp"]=static_cast<int64_t>(message._timestamp);
            dataArray.append(messageJson);
        }
        //构建响应体
        Json::Value responseJson;
        responseJson["success"]=true;
        responseJson["message"]="get history messages success";
        responseJson["data"]=dataArray;

        //序列化
        Json::StreamWriterBuilder writerBuilder;
        std::string responseJsonStr=Json::writeString(writerBuilder,responseJson);
        res.status=200;//请求成功
        res.set_content(responseJsonStr,"application/json");    
    }
    //处理发送消息请求-全量返回
    void ChatServer::HandleSendMessageRequest(const httplib::Request& req,httplib::Response& res)
    {
        //获取请求参数
        Json::Value requestJson;
        Json::Reader reader;
        if(!reader.parse(req.body,requestJson))
        {
            std::string errorJsonStr=BuildResponse("parse request body failed json format error");
            res.status=400;//请求体格式错误
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //解析请求参数
        std::string sessionId=requestJson["session_id"].asString();
        std::string message=requestJson["message"].asString();

        //会话id和消息不能为空
        if(sessionId.empty()||message.empty())
        {
            std::string errorJsonStr=BuildResponse("sessionId or message is empty");
            res.status=400;//请求体格式错误
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //发送消息
        std::string assistantMessage=_sdk->SendMessage(sessionId,message);
        if(assistantMessage.empty())
        {
            std::string errorJsonStr=BuildResponse("send message failed");
            res.status=500;//服务器错误
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //构造响应参数
        Json::Value dataJson;
        dataJson["session_id"]=sessionId;
        dataJson["data"]["assistant_message"]=assistantMessage;
        dataJson["response"]=assistantMessage;

        //构建响应体
        Json::Value responseJson;
        responseJson["success"]=true;
        responseJson["message"]="send message success";
        responseJson["data"]=dataJson;
        //序列化
        Json::StreamWriterBuilder writerBuilder;
        std::string responseJsonStr=Json::writeString(writerBuilder,responseJson);
        res.status=200;//请求成功
        res.set_content(responseJsonStr,"application/json");    
    }
    //处理发送消息请求-流式返回
    void ChatServer::HandleSendMessageStreamRequest(const httplib::Request& req,httplib::Response& res)
    {
        //获取请求参数
        Json::Value requestJson;
        Json::Reader reader;
        if(!reader.parse(req.body,requestJson))
        {
            std::string errorJsonStr=BuildResponse("parse request body failed json format error");
            res.status=400;//请求体格式错误
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //解析请求参数
        std::string sessionId=requestJson["session_id"].asString();
        std::string message=requestJson["message"].asString();

        //会话id和消息不能为空
        if(sessionId.empty()||message.empty())
        {
            std::string errorJsonStr=BuildResponse("sessionId or message is empty");
            res.status=400;//请求体格式错误
            res.set_content(errorJsonStr,"application/json");
            return;
        }

        //准备流式响应需要的字段    
        res.status=200;//请求成功
        res.set_header("Cache-Control","no-cache");//不使用缓冲，服务器立即将数据发送到网络
        res.set_header("Connection","keep-alive");//保持连接,服务器不会关闭连接
        //set_chunked_content_provider: 告诉服务器，响应内从不是一次性发送的，而是分块发送的
        //参数1: 
        //参数2: 回调函数，当数据产生时如何将数据发送给客户端
            //回调参数1.数据在整体数据中的偏移量 2.DataSink对象-->是httplib库内部实现的一个类，用户将数据写入到响应流，或者可以理解写入到网络中
            //返回值 true 后续有数据，false 流式响应结束
        res.set_chunked_content_provider("text/event-stream",[this,sessionId,message](size_t offset,httplib::DataSink& datasink) ->bool
        {
            //能会因为分块传输的实现细节（如缓冲区刷新、连接复用等）再次触发回调
            //例如Ollama里
            if (offset != 0) return false;  // 只处理第一次调用
            auto writeChunk=[&](const std::string& chunk,bool last)
            {
                
                //不像之前打印到控制台而是发送到网络当中，在网页中可见
                //将chunk转换为SSE的数据格式
                std::string sseData="data: "+Json::valueToQuotedString(chunk.c_str())+"\n\n";   

                //将模型返回的结果，chunk发送给客户端
                datasink.write(sseData.c_str(),sseData.size());//将数据写入响应流，即立即发送给客户端。不会等缓冲区满后发送            
                
                //处理结束标记
                if(last)
                {
                    //流式响应结束
                    std::string doneData="data: [DONE]\n\n";
                    datasink.write(doneData.c_str(),doneData.size());
                    datasink.done();//表示流式响应结束了
                }

            };
            //HTTP 分块传输（chunked transfer encoding）或 SSE（Server-Sent Events）中，
            // 客户端通常会在收到第一个数据块后才开始处理响应
            //立即发送一个空数据块客户端就不会因为等待时间过长而断开或报错
            writeChunk("",false);//false说明后续还有数据
            _sdk->SendMessageStream(sessionId,message,writeChunk);
            //异步流式实现中，我们只使用回调函数来启动异步发送，并在第一次调用后立即返回 false
            return  false;//这个流结束了
        });

    }   

    void ChatServer::SetHttpRoutes()
    {
        //创建处理会话请求
        _chat_server->Post("/api/session",[this](const httplib::Request& request,httplib::Response& response)
        {
            HandleCreateSessionRequest(request,response);
        });

        //处理获取会话列表请求
        _chat_server->Get("/api/sessions",[this](const httplib::Request& request,httplib::Response& response)
        {
            HandleGetSessionListRequest(request,response);
        });

        //处理获取模型列表请求
        _chat_server->Get("/api/models",[this](const httplib::Request& request,httplib::Response& response)
        {
            HandleGetModelListRequest(request,response);
        });

        //处理删除会话请求 路径参数${session_id} 在代码中 写为:session_id  会填充到request.path_params中
        // 或者(.*)匹配一个或多个字符仍然会填充到matches里，matches[1]就是会话id

        _chat_server->Delete("/api/session/:session_id",[this](const httplib::Request& request,httplib::Response& response)
        {
            HandleDeleteSessionRequest(request,response);
        });

        //处理获取历史消息请求
        _chat_server->Get("/api/session/:session_id/history",[this](const httplib::Request& request,httplib::Response& response)
        {
            HandleGetHistoryMessagesRequest(request,response);
        });

        //处理发送消息请求-全量返回
        _chat_server->Post("/api/message",[this](const httplib::Request& request,httplib::Response& response)
        {
            HandleSendMessageRequest(request,response);
        });

        //处理发送消息请求-流式返回
        _chat_server->Post("/api/message/async",[this](const httplib::Request& request,httplib::Response& response)
        {
            HandleSendMessageStreamRequest(request,response);
        });
    }
    ChatServer::~ChatServer()
    {}
}