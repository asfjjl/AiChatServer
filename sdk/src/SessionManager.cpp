#include"../include/SessionManager.h"
#include<sstream>
#include<ctime>
#include<iomanip>
//将给模型发的消息保存在一个会话当中，但是断电了数据就没有了

namespace ai_chat_sdk
{
    SessionManager::SessionManager(const std::string& dbName)
    :_dataManager(dbName)
    {
        //获取所有会话id,之前数据库可能保存了会话id，我们也拉取出来
        auto sessions = _dataManager.GetAllSessionIds();
        for(const auto& session : sessions)
        {
            _sessions[session]=_dataManager.GetSessionInfo(session);
        }
    }
    //生成会话ID， 会话id格式: session_时间戳_会话计数器
    std::string SessionManager::GenerateSessionId()
    {
        //会话计数增加,fetch_add原子操作，确保线程安全的计数器
        int64_t sessionCount=_sessionCount.fetch_add(1);
        std::time_t time=std::time(nullptr);
        //生成会话id，ostringstream只能向字符流中写入，不能直接返回字符串
        std::ostringstream sessionId;
        //setw设置宽度为10，setw不足10位用0填充左侧,保证会话id格式一致
        // std::setfill('0')决定了当输出宽度（通过 std::setw 设置）大于实际内容长度时，使用什么字符填充剩余空间
        sessionId<<"session_"<<time<<"_"<<std::setw(8)<<std::setfill('0')<<sessionCount;
        return sessionId.str();
    }
    //生成消息id，消息id格式: message_时间戳_消息计数器
    std::string SessionManager::GenerateMessageId(size_t messageCount)
    {
        messageCount++;//临时变量无线程安全问题，直接++即可
        std::time_t time=std::time(nullptr);
        std::ostringstream messageId;
        messageId<<"msg_"<<time<<"_"<<std::setw(8)<<std::setfill('0')<<messageCount;
        return messageId.str();
    }

    //创建会话，提供模型名称
    std::string SessionManager::CreateSession(const std::string& modelName)
    {
        _mutex.lock();

        //生成会话id
        std::string sessionId=GenerateSessionId();
        //创建会话并设置会话id
        std::shared_ptr session=std::make_shared<Session>(modelName);
        session->_sessionid=sessionId;
        session->_createAt=std::time(nullptr);
        session->_updateAt=std::time(nullptr);
        //将会话加入会话列表
        _sessions[sessionId]=session;

        _mutex.unlock();
        //将会话保存到数据库,InsertSession操作中也有加锁，所以这里不需要加锁了
        _dataManager.InsertSession(*session);
        return sessionId;
    }
    //通过会话Id获取会话信息
    std::shared_ptr<Session> SessionManager::GetSessionInfo(const std::string& sessionId)
    {
        // _mutex.lock();
        std::lock_guard<std::mutex> lock(_mutex);
        //获取会话信息
        auto it=_sessions.find(sessionId);
        if(it!=_sessions.end())//找到会话id
        {
            //获取当前会话的历史消息
            // //两个线程会同时对同一个 Session 对象的 _messages成员
            //进行写操作，而 std::vector<Message> 的赋值操作不是原子操作，会导致数据竞争
            it->second->_messages=_dataManager.GetSessionMessages(sessionId);
            // _mutex.unlock();
            return it->second;
        }
        ERR("Session {} not found",sessionId);
        
        //内存中没有找到，去物理内存即数据库中查找
        // _mutex.unlock();
        auto session=_dataManager.GetSessionInfo(sessionId);
        if(session)
        {
            // _mutex.lock();
            auto it=_sessions.find(sessionId);
            //防止在从数据库加载会话的间隙，另一个线程已经将该会话插入到_sessions 中。
            if(it==_sessions.end())//找不到会话id
            {
                //加载到内存的原因
                //速度提升
                //高并发场景下，大量线程同时查询数据库会引发锁竞争、连接池耗尽问题
                _sessions[sessionId]=session;
            }
            // _mutex.unlock();    
            //获取当前会话的历史消息
            session->_messages=_dataManager.GetSessionMessages(sessionId);
            return session;
        }
        return nullptr;
    }
    //往某个会话添加消息
    bool SessionManager::AddMessage(const std::string& sessionId,const ai_chat_sdk::Message& message)
    {
        _mutex.lock();

        //获取sessionId对应的会话信息
        auto it=_sessions.find(sessionId);
        if(it==_sessions.end())//找不到会话id
        {
            ERR("Session {} not found",sessionId);
            _mutex.unlock();
            return false;
        }
        //创建消息
        Message msg(message._role, message._content);

        msg._messageid=GenerateMessageId(it->second->_messages.size());
        msg._timestamp=std::time(nullptr);
        //添加消息到会话列表
        it->second->_messages.push_back(msg);
        it->second->_updateAt=std::time(nullptr);
        INFO("Add message {} to session {}",msg._messageid,sessionId);
        _mutex.unlock();

        //在会话中添加消息到该会话对应数据库中
        _dataManager.InsertMessage(sessionId,msg);
        return true;
    }
    //获取某个会话历史消息
    std::vector<Message> SessionManager::GetSessionMessages(const std::string& sessionId) 
    {
        //先从内存中获取会话消息，内存中获取不到，再到数据库中获取
        // _mutex.lock();
        std::lock_guard<std::mutex> lock(_mutex);
        //获取会话信息
        auto it=_sessions.find(sessionId);
        if(it!=_sessions.end())//找到会话id,返回会话消息
        {
            // _mutex.unlock();
            return it->second->_messages;
        }
        //从数据库中获取会话消息,不直接返回GetSessionMessages因为打印一下日志，方便调试
        auto messages=_dataManager.GetSessionMessages(sessionId);
        // _mutex.unlock();

        // _mutex.lock();
        if(messages.empty())
        {
            ERR("Session {} not found",sessionId);
        }
        // _mutex.unlock();
        return messages;
    }
    //更新会话时间戳
    void SessionManager::UpdateSessionTimestamp(const std::string& sessionId)
    {
        _mutex.lock();

        //更新会话时间戳
        auto it=_sessions.find(sessionId);
        if(it!=_sessions.end())
        {
            it->second->_updateAt=std::time(nullptr);  
        }
        _mutex.unlock();
        //如果数据库中有该会话，那么也更新数据库中的会话时间戳
        _dataManager.UpdateSessionTimestamp(sessionId,std::time(nullptr));
    }
    //获取所有会话的降序会话列表
    //可以直接返回会话对象，但是
    // 1. 返回的时候会增加内存拷贝的开销，影响程序运行效率
    // 2. SessionManager中基本都是通过会话id来操作对应会话对象，如果返回会话对象，其他模块就要对会话对象进行操作
    //SessionManage和其他模块的耦合度增高，不便于后期的维护，所以返回对象会话不是很友好
    //而且会话信息存储在sqlite中，获取会话历史消息，删除会话都是通过会话id进行的，因此返回会话id更有利于CURD的操作
    //所以返回会话id更好一点
    std::vector<std::string> SessionManager::GetSessionsLists() const
    {
        //其实在SessionManager初始化中已经将所有会话加载到了_sessions中，所以这里从内存中找，理论是没有问题的
        //以防万一，从数据库中找一下,如果有内存中没有的会话，也加入到_sessions中
        auto tmpsessions=_dataManager.GetAllSessions();//查询数据库中所有会话id
        //在返回的这些会话id中，最好将会话按照会话更新时间戳降序排列
        std::lock_guard<std::mutex> lock(_mutex);

        //构建一个临时对话列表，将其内容按照会话更新时间戳降序排列
        std::vector<std::pair<std::time_t,std::shared_ptr<Session>>> tmp;
        tmp.reserve(_sessions.size());//预分配内存，避免动态分配内存的开销
        //将会话加入临时对话列表中
        for(const auto& pair : _sessions)
        {
            //编译器会将 {timestamp, sessionPtr} 视为一个 std::initializer_list 参数
            tmp.emplace_back(pair.second->_updateAt,pair.second);//完美转发不需要{}
        }
        //将数据库中的会话添加到临时列表中
        for(const auto& session : tmpsessions)
        {
            //如果_sessions中没有该会话，那么也加入到_sessions中
            if(_sessions.find(session->_sessionid)==_sessions.end())
            {
                tmp.emplace_back(std::time(nullptr),session);
            }
        }

        //按时间戳降序排序
        std::sort(tmp.begin(),tmp.end(),[](const auto& a,const auto& b)
        {
            return a.first>b.first;
        });

        std::vector<std::string> sessions;
        //将临时对话列表中的会话id取出去
        for(const auto& pair : tmp)
        {
            sessions.emplace_back(pair.second->_sessionid);////////////////////////////
        }
        return sessions;

    }
    //删除某个会话,内存删了，数据库也删一下
    bool SessionManager::DeleteSession(const std::string& sessionId)
    {
        //先删数据库，后删内存）在并发场景下会存在一个短暂的不一致窗口: 
        //数据库中的会话已被删除，但内存缓存中仍存在该会话，
        // 其他线程通过 GetSessionInfo 可能从缓存中拿到一个已删除的会话

        _mutex.lock();
        //删除会话
        auto it=_sessions.find(sessionId);
        if(it==_sessions.end())
        {
            ERR("Session {} not found",sessionId);
            return false;
        }
        _sessions.erase(it);
        _mutex.unlock();
        //从数据库中删除会话
        _dataManager.DeleteSession(sessionId);
        return true;
    }
    //清空所有会话
    void SessionManager::ClearAllSessions()
    {
        //先删内存避免脏读
        _mutex.lock();
        _sessions.clear();
        _sessionCount=0;
        _mutex.unlock();
        //从数据库中删除所有会话
        _dataManager.DeleteAllSessions();
    }
    //获取会话总数
    int64_t SessionManager::GetSessionCount() const
    {
        return _sessions.size();
    }
}
