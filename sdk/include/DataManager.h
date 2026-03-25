#pragma once
#include<sqlite3.h>
#include<string>
#include<mutex>
#include"common.h"
#include<vector>
#include<memory>
#include<unordered_map>
#include"util/MyLog.h"
namespace ai_chat_sdk
{
    class DataManager
    {
    public:
        DataManager(const std::string& dbName);
        ~DataManager();
        //Session相关操作
        //插入新会话
        bool InsertSession(const Session& sessionId);
        //获取指定会话信息
        std::shared_ptr<Session> GetSessionInfo(const std::string& sessionId) const;
        //更新指定会话时间戳
        bool UpdateSessionTimestamp(const std::string& sessionId,std::time_t updateAt);
        //删除指定会话--删除会话时也要删除会话下的所有消息
        bool DeleteSession(const std::string& sessionId);
        //删除所有的会话
        bool DeleteAllSessions();
        //获得所有会话id
        std::vector<std::string> GetAllSessionIds() const;
        //获取所有会话信息，除了历史消息，因为历史消息太大，按用户需求获取
        std::vector<std::shared_ptr<Session>> GetAllSessions() const;
        //获取会话总数
        size_t GetSessionCount() const;

        //Message相关操作
        //插入新消息，注意插入消息要更新会话时间戳
        bool InsertMessage(const std::string& sessionId,const Message& message);
        //获取指定会话的历史消息
        std::vector<Message> GetSessionMessages(const std::string& sessionId) const;
        //删除指定会话下的所有消息
        bool DeleteSessionMessages(const std::string& sessionId);
       

    private:
        //初始化数据库，创建数据库表
        bool InitDataBase();
        //执行SQL语句的工具函数
        bool ExecuteSQL(const std::string& sql);
        //

    private:
        sqlite3* _db=nullptr;
        std::string _dbName;
        mutable std::mutex _mutex;
    };
}
