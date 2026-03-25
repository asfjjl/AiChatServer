#include "../include/DeepSeekProvider.h"
#include "../include/LLMProvider.h"
#include <jsoncpp/json/json.h>
#include <httplib.h>
#include <string>
namespace ai_chat_sdk
{
    // 初始化模型
    bool DeepSeekProvider::InitModel(const std::map<std::string, std::string> &modelconfig)
    {
        // 寻找api密钥,对apikey进行初始化
        auto it = modelconfig.find("apikey");
        // 找不到就无法通信
        if (it == modelconfig.end())
        {
            ERR("DeepSeekProvider InitModel: apikey not found");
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
            _endpoint="https://api.deepseek.com";
            INFO("用户未设定deepseek endpoint, 默认使用 {}", _endpoint);
        }
        else
        {
            _endpoint = it->second;
        }

        // 找到了api就设置为可以通信
        _isAvailable = true;
        INFO("DeepSeekProvider InitModel success endpoint: {}", _endpoint);
        return true;
    }

    // 检测模型是否可用
    bool DeepSeekProvider::IsAvailable() const
    {
        return _isAvailable;
    }
    // 获取模型名称
    std::string DeepSeekProvider::GetModelName() const
    {
        return "deepseek-chat";
    }
    // 获取模型描述信息
    std::string DeepSeekProvider::GetModelDesc() const
    {
        return "一款实用性强，中文优化的通用对话助手，适合日常问答与创作";
    }
    // 发送消息，全量返回
    std::string DeepSeekProvider::SendMessage(const std::vector<ai_chat_sdk::Message> &message, const std::map<std::string, std::string> &requestParam)
    {
        // 相对于 deepseek 的服务器来说，sdk 实际就是一个 http 客户端发送消息的流程 (全量返回)
        //  1.检测模型是否可用
        if (!IsAvailable())
        {
            ERR("DeepSeekProvider SendMessage: model not available");
            return "";
        }
        // 2.构造请求参数：模型名称、消息列表、温度值、最大 token 数 ---json
        double temperature = 0.7;
        int max_tokens = 2048;
        if (requestParam.find("temperature") != requestParam.end())
        {
            // 字符串转换为double类型
            temperature = std::stod(requestParam.at("temperature"));
        }
        if (requestParam.find("max_tokens") != requestParam.end())
        {
            // 字符串转换为int类型
            max_tokens = std::stoi(requestParam.at("max_tokens"));
        }
        // 3. 对请求的 JSON 对象进行序列化

        // 创建一个 Json::Value 对象，并显式指定其为数组类型
        // 用于存储多条消息（例如用户消息、助手消息等）
        Json::Value messageArray(Json::arrayValue);

        // 遍历传入的 message 容器（假设是 std::vector<Message> 或类似结构）
        for (const auto &msg : message)
        {
            // 每个消息需要转换为一个 JSON 对象，包含 role 和 content 字段
            Json::Value messageObject(Json::objectValue); // 显式指定为对象类型
            messageObject["role"] = msg._role;            // 角色：user、assistant、system 等
            messageObject["content"] = msg._content;      // 消息内容
            messageArray.append(messageObject);           // 将消息对象追加到数组中
        }

        // 构造完整的请求体（一个 JSON 对象）
        Json::Value requestBody(Json::objectValue); // 创建根对象
        requestBody["model"] = GetModelName();      // 设置模型名称，如 "deepseek-chat"
        requestBody["messages"] = messageArray;     // 将消息数组赋值给 "messages" 字段
        requestBody["temperature"] = temperature;   // 可选参数：温度（控制随机性）
        requestBody["max_tokens"] = max_tokens;     // 可选参数：最大生成令牌数

        // 序列化：将 Json::Value 对象转换为字符串，以便通过 HTTP 发送
        Json::StreamWriterBuilder writerBuilder;                                    // 创建流写入器构建器
        writerBuilder["indentation"] = "";                                          // 设置缩进为空，生成紧凑的 JSON（无多余空格）
        std::string requestBodyStr = Json::writeString(writerBuilder, requestBody); // 执行序列化

        // 打印请求体日志（便于调试）
        INFO("DeepSeekProvider SendMessage: requestBody: {}", requestBodyStr);

        // 4. 使用 cpp-httplib 库构造 HTTP 客户端

        // 创建客户端对象，传入服务端基础地址（例如 "api.deepseek.com" 或 "https://api.deepseek.com"）
        // 注意：如果 _endpoint 包含协议（如 https://），则客户端会自动使用 HTTPS；否则默认 HTTP。
        httplib::Client client(_endpoint.c_str());

        // 设置请求头（Headers）
        // httplib::Headers 是 std::multimap 的别名，键不区分大小写
        httplib::Headers headers = {
            {"Authorization", "Bearer " + _apikey}, // Bearer 认证，_apikey 是 API 密钥
            {"Content-Type", "application/json"}    // 声明请求体为 JSON 格式
        };

        // 5. 发送 POST 请求给模型，并等待响应

        // client.Post 方法有多种重载，此处使用的签名大致为：
        // Result Post(const char* path, const Headers& headers, const std::string& body, const char* content_type)
        // 参数说明：
        //   path: 请求路径（例如 "/v1/chat/completions"），会拼接到基础地址之后。
        //   headers: 请求头。
        //   body: 请求体字符串。
        //   content_type: 内容类型，库会将其作为 Content-Type 头（若 headers 中已有，则覆盖）。
        auto response = client.Post("/v1/chat/completions", headers, requestBodyStr, "application/json");

        // 检查网络层是否成功（如连接失败、超时、DNS 解析错误等）
        // response 是 httplib::Result 类型，可隐式转换为 bool：成功（有响应）为 true，失败为 false。
        if (!response)
        {
            ERR("DeepSeekProvider SendMessage: Post request failed");
            return ""; // 返回空字符串表示失败
        }

        // 打印响应信息（用于调试）
        INFO("DeepSeekProvider SendMessage: responseBody: {}", response->status);
        INFO("DeepSeekProvider SendMessage: responseBody: {}", response->body);

        // 检查 HTTP 状态码是否为 200（表示成功）
        if (response->status != 200)
        {
            ERR("DeepSeekProvider SendMessage: Post request failed, status: {}", response->status);
            return ""; // 状态码非 200，返回空字符串
        }

        // 6. 解析响应体（JSON 格式）

        Json::Value responseBody;                              // 用于存储解析后的 JSON 对象
        Json::CharReaderBuilder readerBuilder;                 // 创建字符读取器构建器
        std::string parseError;                                // 用于接收解析错误信息
        std::istringstream responseBodyStream(response->body); // 将响应体字符串转换为输入流

        // 使用 JsonCpp 从流中解析 JSON
        if (Json::parseFromStream(readerBuilder, responseBodyStream, &responseBody, &parseError))
        {
            // 解析成功，从响应中提取生成的文本

            // 检查响应中是否包含 "choices" 字段，且其为数组，且不为空
            if (responseBody.isMember("choices") && responseBody["choices"].isArray() && !responseBody["choices"].empty())
            {
                auto choice = responseBody["choices"][0]; // 获取第一个 choice（通常只有一个）
                // 检查 choice 中是否有 "message" 对象，且该对象中是否有 "content" 字段
                if (choice.isMember("message") && choice["message"].isMember("content"))
                {
                    std::string replyContent = choice["message"]["content"].asString(); // 提取内容
                    INFO("DeepSeekProvider response test: {}", replyContent);           // 打印提取的内容
                    return replyContent;                                                // 返回生成的回复内容
                }
            }
            return "";
        }

        // 如果解析失败（JSON 格式错误）或未找到所需字段，则记录错误并返回失败信息
        ERR("DeepSeekProvider SendMessage POST response body parse failed error");
        return "deepseek response json parse failes"; // 返回错误提示字符串
    }
    // 发送消息，增量返回，流式响应
    // callback: 对模型返回的增量数据如何处理，第一个参数为增量数据，第二个参数为是否为最后一个增量数据
    std::string DeepSeekProvider::SendMessageStream(const std::vector<ai_chat_sdk::Message> &message,
                                                    const std::map<std::string, std::string> &requestParam, std::function<void(const std::string &, bool)> callback)
    {
        // 判断模型是否可用
        if (!IsAvailable())
        {
            ERR("DeepSeekProvider SendMessageStream: model is not available");
            return "";
        }
        // 设置消息列表
        Json::Value messageArray(Json::arrayValue);
        for (const auto &msg : message)
        {
            Json::Value messageObj(Json::objectValue);
            messageObj["role"] = msg._role;
            messageObj["content"] = msg._content;
            messageArray.append(messageObj);
        }
        //构造请求参数
        auto temperature=0.7;
        int max_tokens=2048;
        //获取用户指定的参数
        if(requestParam.find("temperature")!=requestParam.end())
        {
            temperature=std::stod(requestParam.at("temperature"));
        }
        if(requestParam.find("max_tokens")!=requestParam.end())
        {
            max_tokens=std::stoi(requestParam.at("max_tokens"));
        }

        // 设置请求体
        Json::Value requestBody(Json::objectValue);
        requestBody["model"] = GetModelName();; // 模型名
        requestBody["messages"] = messageArray;
        requestBody["temperature"] = temperature;
        requestBody["max_tokens"] = max_tokens;
        requestBody["stream"] = true; // 设置为流式响应

        // 设置请求头
        httplib::Headers headers = {
            {"Authorization", "Bearer " + _apikey},
            {"Content-Type", "application/json"},
            {"Accept", "text/event-stream"} // 设置为流式响应
        };
        // 流式处理变量
        std::string buffer;    // 接收流式数据块
        bool gotError = false; // 是否发生错误
        std::string errorMsg;  // 错误描述符
        int statusCode = 0;
        bool streamFinish = false; // 是否完成流式响应
        std::string fullResponse;  // 积累完整响应

        // 创建请求对象
        httplib::Request req;
        req.method = "POST";
        req.path = "/v1/chat/completions";
        req.headers = headers;

        Json::StreamWriterBuilder builder;
        builder["indentation"] = "";                        // 紧凑格式
        req.body = Json::writeString(builder, requestBody); // 生成紧凑的JSON字符串

        // 设置响应处理器，在收到 HTTP 响应头时立即调用
        req.response_handler = [&](const httplib::Response &res) -> bool
        {
            if (res.status != 200)
            {
                gotError = true;
                errorMsg = "HTTP status code " + std::to_string(res.status);
                return false;
            }
            return true;
        };
        // 设置数据接收处理器，解析流式响应的每个块的数据
        req.content_receiver =[&](const char *data,size_t len,size_t offset, size_t totalLength) -> bool
        {
            // 验证响应头是否错误，出错就不用再接收数据了
            if (gotError)
                return false;

            buffer.append(data, len); // 将当前数据块追加到缓冲区
            INFO("DeepSeekProvider SendMessageStream buffer: {}", buffer);

            // 检查是否收到了完整的事件块（以\n\n结尾）
            size_t pos = 0;
            while ((pos = buffer.find("\n\n")) != std::string::npos)
            {
                // 截取当前找到的数据块
                std::string chunk = buffer.substr(0, pos);
                buffer.erase(0, pos + 2); // 从缓冲区移除已处理的数据块
                // 解析该块响应数据的中模型返回的有效数据
                // 处理空行和注释，注意以:开头的行是注释行，需要忽略
                if (chunk.empty() || chunk[0] == ':')
                    continue;

                // 获取模型返回的有效数据
                if (chunk.compare(0, 6, "data: ") == 0) // 判断是否是模型返回的有效数据
                {
                    // 去掉前缀6个字符"data: "获取其余内容
                    std::string modelData = chunk.substr(6);

                    if (modelData == "[DONE]") // 判断是否是最后一个数据块
                    {
                        streamFinish = true; // 设置流式响应完成标志
                        break;               // 跳出循环，结束接收数据
                    }

                    // 反序列化
                    Json::Value modelDataJson;
                    Json::CharReaderBuilder reader; // 解析Json的工厂类‘
                    std::string errors;
                    std::istringstream modelDataStream(modelData);
                    // 将 JSON 字符串 jsonResponse 包装成一个输入流对象，
                    //  这样 Json::parseFromStream 就可以像读取文件流一样，从字符串中逐步读取字符并解析 JSON
                    if (Json::parseFromStream(reader, modelDataStream, &modelDataJson, &errors))
                    {
                        // 模型返回的Json格式的数据，现在就保存在modelDataJson中
                        if (modelDataJson.isMember("choices") &&
                            modelDataJson["choices"].isArray() &&
                            !modelDataJson["choices"].empty() &&
                            modelDataJson["choices"][0].isMember("delta") &&
                            modelDataJson["choices"][0]["delta"].isMember("content"))
                        {
                            std::string content = modelDataJson["choices"][0]["delta"]["content"].asString();
                            // 处理deltaContent例如追加到fullResponse
                            fullResponse += content;

                            // 将本次解析出的模型返回的有效数据转给调用sendMessageStream函数的用户使用----callback
                            callback(content, false);
                        }
                    }
                }
                else
                {
                    WRN("DeepSeekProvider SendMessageStream error: {}", chunk);//
                }
            }

            return true;
        };

        
        auto client = httplib::Client(_endpoint.c_str());
        // 给模型发送请求
        auto result = client.send(req);
        if (!result)
        {
            ERR("NetWork error: {}", httplib::to_string(result.error()));
            return "";
        }

        // 确保流式操作正确结束
        if (!streamFinish)
        {
            // 没检测到 DONE
            WRN("stream ended without [DONE] marker");
            // 返回"" 一个空的消息， true表示没有数据了
            callback("", true);
        }
        return fullResponse;
    }

}