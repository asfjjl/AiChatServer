#pragma once
#include<unordered_map>
#include<string>
#include<atomic>
#include<mutex>
#include"DataManager.h"
namespace ai_chat_sdk
{
    //会话管理器
    class SessionManager
    {
    public:
        SessionManager(const std::string& dbName="chatDB.db");
        //创建会话，提供模型名称
        std::string CreateSession(const std::string& modelName);
        //通过会话id获取会话信息
        std::shared_ptr<Session> GetSessionInfo(const std::string& sessionId) ;
        //往某个会话添加消息
        bool AddMessage(const std::string& sessionId,const ai_chat_sdk::Message& message);
        //获取某个会话历史消息
        std::vector<Message> GetSessionMessages(const std::string& sessionId);
        //更新会话时间戳
        void UpdateSessionTimestamp(const std::string& sessionId);
        //获取会话所有会话列表
        std::vector<std::string> GetSessionsLists() const;
        //删除某个会话
        bool DeleteSession(const std::string& sessionId);
        //清空所有会话
        void ClearAllSessions();
        //获取会话总数
        int64_t GetSessionCount() const;
    private:
        std::string GenerateSessionId();
        std::string GenerateMessageId(size_t messageCount);
    private:
        //管理所有会话信息 key: 会话ID val: 会话信息
        std::unordered_map<std::string,std::shared_ptr<Session>> _sessions;
        //mutable表示在const成员函数中也可以修改该成员
        mutable std::mutex _mutex;
        //atomic类型，用于线程安全的计数器
        std::atomic<int64_t> _sessionCount=0;//会话计数器 
        DataManager _dataManager;
    };
}
//