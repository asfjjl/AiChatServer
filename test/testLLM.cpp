#include<gtest/gtest.h>
#include"../sdk/include/DeepSeekProvider.h"
#include"../sdk/include/util/MyLog.h"
#include"../sdk/include/common.h"
#include"../sdk/include/ChatGPTProvider.h"
#include"../sdk/include/GeminiProvider.h"
#include"../sdk/include/OllamaLLMProvider.h"
#include"../sdk/include/SessionManager.h"
#include"../sdk/include/DataManager.h"
#include"../sdk/include/ChatSDK.h"
#if 0
TEST(DeepSeekProviderTest, InitModel)
{

    auto provider=std::make_shared<ai_chat_sdk::DeepSeekProvider>();
    ASSERT_TRUE(provider!=nullptr);
    std::string _deepseek_api_key = std::getenv("deepseek_api_key") ?: "your-test-key";
    std::map<std::string,std::string> modelParam={
        {"apikey",_deepseek_api_key},//使用环境变量配置api-key
        {"endpoint","https://api.deepseek.com"}
    };

    provider->InitModel(modelParam);
    ASSERT_TRUE(provider->IsAvailable());

    std::map<std::string,std::string> requestParam={
        {"temperature","0.7"},
        {"max_tokens","2048"}
    };
    
    std::vector<ai_chat_sdk::Message> messages;
    messages.push_back({"user","你好"});

    auto writeChunk=[&](const std::string& chunk,bool last)
    {
        INFO("chunk:{}",chunk);
        if(last)
        {
            INFO("last chunk:{}",chunk);
        }
    };
    //实例化DeepSeekProvider的对象
    //调用sendMessage方法
    std::string fullData = provider->SendMessageStream(messages,requestParam,writeChunk);
    ASSERT_FALSE(fullData.empty());
    INFO("response:{}",fullData);
}
#endif
#if 0
TEST(ChatGPTProviderTest, SendMessage)
{
    auto provider=std::make_shared<ai_chat_sdk::ChatGPTProvider>();
    ASSERT_TRUE(provider!=nullptr);

    std::map<std::string,std::string> modelParam={
        {"apikey",std::getenv("OPENAI_API_KEY") ?: "your-test-key"},//使用环境变量配置api-key
        {"endpoint","https://api.zhizengzeng.com"}
    };
    provider->InitModel(modelParam);//初始化
    ASSERT_TRUE(provider->IsAvailable());//检测初始化是否正常

    std::map<std::string,std::string> requestParam={
        {"temperature","0.7"},
        {"max_tokens","2048"}
    };
    
    std::vector<ai_chat_sdk::Message> messages;
    messages.push_back({"user","你好"});

    auto writeChunk=[&](const std::string& chunk,bool last)
    {
        INFO("chunk:{}",chunk);
        if(last)
        {
            INFO("last chunk:{}",chunk);
        }
    };
   
    //实例化DeepSeekProvider的对象
    // //调用sendMessage方法
    // std::string fullData = provider->SendMessage(messages,requestParam);
    // ASSERT_FALSE(fullData.empty());
    std::string fullData = provider->SendMessageStream(messages,requestParam,writeChunk);
    ASSERT_FALSE(fullData.empty());
    INFO("response:{}",fullData);
}
#endif
#if 0
TEST(GeminiProviderTest, SendMessage)
{
    auto provider=std::make_shared<ai_chat_sdk::GeminiProvider>();
    ASSERT_TRUE(provider!=nullptr);

    std::map<std::string,std::string> modelParam={
        {"apikey", std::getenv("GEMINI_API_KEY") ?: "your-test-key"},
        // {"apikey",std::getenv("GEMINI_API_KEY") ?: "your-test-key"},//使用环境变量配置api-key
        {"endpoint","https://generativelanguage.googleapis.com"}
    };
    provider->InitModel(modelParam);//初始化
    ASSERT_TRUE(provider->IsAvailable());//检测初始化是否正常

    std::map<std::string,std::string> requestParam={
        {"temperature","0.7"},
        {"max_tokens","2048"}
    };
    
    std::vector<ai_chat_sdk::Message> messages;
    messages.push_back({"user","你好"});

    // auto writeChunk=[&](const std::string& chunk,bool last)
    // {
    //     INFO("chunk:{}",chunk);
    //     if(last)
    //     {
    //         INFO("last chunk:{}",chunk);
    //     }
    // };
   
    // 实例化DeepSeekProvider的对象
    //调用sendMessage方法
    std::string fullData = provider->SendMessage(messages,requestParam);
    ASSERT_FALSE(fullData.empty());
    // std::string fullData = provider->SendMessageStream(messages,requestParam,writeChunk);
    // ASSERT_FALSE(fullData.empty());
    // INFO("response:{}",fullData);
}
#endif 

#if 0
TEST(OllamaProviderTest, SendMessage)
{
    auto provider=std::make_shared<ai_chat_sdk::OllamaLLMProvider>();
    ASSERT_TRUE(provider!=nullptr);

    //本地不需要api-key 需要模型名称
    std::map<std::string,std::string> modelParam={
        {"model_name", "deepseek-r1:1.5b"},
        {"model_desc","本地部署deepseek-r1:1.5b模型,专注于文本交流"},
        {"endpoint","http://localhost:11434"}
    };
    provider->InitModel(modelParam);//初始化
    ASSERT_TRUE(provider->IsAvailable());//检测初始化是否正常

    std::map<std::string,std::string> requestParam={
        {"temperature","0.7"},
        {"max_tokens","2048"}
    };
    
    std::vector<ai_chat_sdk::Message> messages;
    messages.push_back({"user","你好"});

    auto writeChunk=[&](const std::string& chunk,bool last)
    {
        INFO("chunk:{}",chunk);
        if(last)
        {
            INFO("last chunk:{}",chunk);
        }
    };
   
    //实例化DeepSeekProvider的对象
    // //调用sendMessage方法
    // std::string fullData = provider->SendMessage(messages,requestParam);
    // ASSERT_FALSE(fullData.empty());

    std::string fullData = provider->SendMessageStream(messages,requestParam,writeChunk);
    ASSERT_FALSE(fullData.empty());
    INFO("response:{}",fullData);
}
#endif

//测试ChatSDK
TEST(ChatSDKTest,SendMessage)
{
    auto sdk=std::make_shared<ai_chat_sdk::ChatSDK>();
    ASSERT_TRUE(sdk!=nullptr);
    //配置支持的模型 云模型- deepseek-chat gpt-4o-mini gemini-2.0-flash
    //Ollama本地接入 deepseek-r1:1.5b
    
    //deepseek-chat
    auto deepseekConfig=std::make_shared<ai_chat_sdk::ApiConfig>();
    ASSERT_TRUE(deepseekConfig!=nullptr);
    deepseekConfig->_model_name="deepseek-chat";
    deepseekConfig->_apikey=std::getenv("deepseek_api_key");
    ASSERT_TRUE(!deepseekConfig->_apikey.empty());
    deepseekConfig->_temperature=0.7;
    deepseekConfig->_max_tokens=2048;
    
    //gpt-4o-mini
    auto gptConfig=std::make_shared<ai_chat_sdk::ApiConfig>();
    ASSERT_TRUE(gptConfig!=nullptr);
    gptConfig->_model_name="gpt-4o-mini";
    gptConfig->_apikey=std::getenv("OPENAI_API_KEY");
    ASSERT_TRUE(!gptConfig->_apikey.empty());
    gptConfig->_temperature=0.7;
    gptConfig->_max_tokens=2048;

    //gemini-2.0-flash
    auto geminiConfig=std::make_shared<ai_chat_sdk::ApiConfig>();
    ASSERT_TRUE(geminiConfig!=nullptr);
    geminiConfig->_model_name="gemini-2.0-flash";
    geminiConfig->_apikey=std::getenv("GEMINI_API_KEY");
    ASSERT_TRUE(!geminiConfig->_apikey.empty());
    geminiConfig->_temperature=0.7;
    geminiConfig->_max_tokens=2048;

    //Ollama本地接入 deepseek-r1:1.5b
    auto ollamaConfig=std::make_shared<ai_chat_sdk::OllamaConfig>();
    ASSERT_TRUE(ollamaConfig!=nullptr);
    ollamaConfig->_model_name="deepseek-r1:1.5b";
    ollamaConfig->_endpoint="http://localhost:11434";//根端点必须给
    ollamaConfig->_temperature=0.7;
    ollamaConfig->_max_tokens=2048;
    std::vector<std::shared_ptr<ai_chat_sdk::Config>> configs={deepseekConfig,gptConfig,geminiConfig,ollamaConfig};
    sdk->InitModel(configs);
    //创建会话
    // auto session=sdk->CreateSession(deepseekConfig->_model_name);
    // auto session=sdk->CreateSession(gptConfig->_model_name);
    // auto session=sdk->CreateSession(geminiConfig->_model_name);
    auto session=sdk->CreateSession(ollamaConfig->_model_name);
    ASSERT_TRUE(!session.empty());
    std::string message;
    std::cout<<">>> ";
    std::getline(std::cin,message);
    
    auto response=sdk->SendMessage(session,message);
    ASSERT_FALSE(response.empty());

    std::cout<<">>>";
    std::getline(std::cin,message);
    response=sdk->SendMessage(session,message);
    ASSERT_FALSE(response.empty());

    //获取会话历史消息
    auto messages=sdk->_sessionManager.GetSessionMessages(session);
    for(auto msg:messages)
    {
        std::cout<<msg._role<<":  "<<msg._content<<std::endl;
    }
}


int main(int argc, char **argv)
{
    //初始化spdlog日志库
    util::logger::initlogger("testLLM","stdout",spdlog::level::debug);
    //初始化gtest库
    testing::InitGoogleTest(&argc, argv);
    //运行所有通过TEST和TEST_F等宏定义的测试用例，并返回测试结果
    return RUN_ALL_TESTS();
}