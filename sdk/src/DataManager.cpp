#include"../include/DataManager.h"
#include"../include/util/MyLog.h"

namespace ai_chat_sdk
{
    DataManager::DataManager(const std::string& dbName)
    :_dbName(dbName)
    ,_db(nullptr)
    {
        //创建并打开数据库
        int rc=sqlite3_open(dbName.c_str(),&_db);
        if(rc!=SQLITE_OK)
        {
            ERR("打开数据库失败: {}",sqlite3_errmsg(_db));
        }
        INFO("数据库打开成功: {}",dbName);

        //初始化数据库表，创建会话表和消息表
        if(!InitDataBase())
        {
            ERR("初始化数据库表失败");
            sqlite3_close(_db);
            _db=nullptr;
        }
    }    
    DataManager::~DataManager()
    {
        if(_db)
        {
            sqlite3_close(_db);
        }

    }
    //初始化数据库
    bool DataManager::InitDataBase()
    {
        //创建会话表
        std::string createSessionTable=
        "CREATE TABLE IF NOT EXISTS Session "
        "(session_id TEXT PRIMARY KEY," 
        "model_name TEXT NOT NULL,"
        "create_time INTEGER NOT NULL," 
        "update_time INTEGER NOT NULL)"; 

        //执行创建Sessions表的SQL语句
        if(!ExecuteSQL(createSessionTable))
        {
            ERR("创建会话表失败");
            return false;
        }

        //创建消息表,与会话表关联,ON DELETE CASCADE删除会话表时删除也删除消息表的所有消息
        std::string createMessageTable=
        "CREATE TABLE IF NOT EXISTS Message "
        "(message_id TEXT PRIMARY KEY," 
        "session_id TEXT NOT NULL,"
        "role TEXT NOT NULL,"
        "content TEXT NOT NULL,"
        "timestamp INTEGER NOT NULL," 
        "FOREIGN KEY (session_id) REFERENCES Session(session_id) ON DELETE CASCADE)";

        //执行创建Messages表的SQL语句
        if(!ExecuteSQL(createMessageTable))
        {
            ERR("创建消息表失败");
            return false;
        }
        return true;
    } 
    //执行SQL语句的函数
    bool DataManager::ExecuteSQL(const std::string& sql)
    {
        if(!_db)
        {
            ERR("数据库未打开");
            return false;
        }
        char* errMsg=nullptr;
        int rc=sqlite3_exec(_db,sql.c_str(),nullptr,nullptr,&errMsg);
        if(rc!=SQLITE_OK)
        {
            ERR("执行SQL语句失败: {}",errMsg);
            return false;
        }
        INFO("执行SQL语句成功: {}",sql);
        return true;
    }
    //插入会话
    bool DataManager::InsertSession(const Session& session)
    {
        std:: lock_guard<std::mutex> lock(_mutex);

        //构建插入会话的SQL语句
        std::string sql=
        "INSERT INTO Session (session_id,model_name,create_time,update_time) VALUES (?,?,?,?)";

        sqlite3_stmt* stmt=nullptr;
        //准备SQL语句
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return false;
        }
        INFO("插入会话成功: {}",sql);

        //绑定参数
        sqlite3_bind_text(stmt,1,session._sessionid.c_str(),-1,SQLITE_STATIC);
        sqlite3_bind_text(stmt,2,session._model_name.c_str(),-1,SQLITE_STATIC);
        sqlite3_bind_int64(stmt,3,static_cast<int64_t>(session._createAt));
        sqlite3_bind_int64(stmt,4,static_cast<int64_t>(session._updateAt));

        //执行sql语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return false;
        }
        //释放语句
        sqlite3_finalize(stmt);
        INFO("插入会话成功: {}",session._sessionid);

        return true;
    }
    //获取指定session的会话信息
    std::shared_ptr<Session> DataManager::GetSessionInfo(const std::string& sessionId) const
    {
        std:: lock_guard<std::mutex> lock(_mutex);

        //构建SQL语句
        std::string sql=
        "SELECT model_name,create_time,update_time FROM Session WHERE session_id=?";
        INFO("查询会话成功: {}",sql);

        //准备SQL语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return nullptr;
        }
        INFO("查询会话成功: {}",sql);

        //绑定参数
        sqlite3_bind_text(stmt,1,sessionId.c_str(),-1,SQLITE_TRANSIENT);

        //执行sql语句
        rc=sqlite3_step(stmt);
        //返回ROW表示查询到结果，查询结果集中有一行数据可供读取。
        if(rc!=SQLITE_ROW)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return nullptr;
        }
        //从结果中提取数据
        std::string modelName=reinterpret_cast<const char*>(sqlite3_column_text(stmt,0));
        int64_t createAt=sqlite3_column_int64(stmt,1);
        int64_t updateAt=sqlite3_column_int64(stmt,2);
        //创建会话对象
        auto session =std::make_shared<Session>(modelName);
        session->_sessionid=sessionId;
        session->_createAt=createAt;
        session->_updateAt=updateAt;
        
        //释放语句
        sqlite3_finalize(stmt);
        INFO("查询会话成功: {}",sessionId);

        //获取会话的所有消息,放入会话对象
        //有需要自行获取历史会话消息，减少内存占用
        // session->_messages=GetSessionMessages(sessionId);//---------------------

        return session;
    }

    //更新指定会话的时间戳
    bool DataManager::UpdateSessionTimestamp(const std::string& sessionId,std::time_t updateAt)
    {
        std:: lock_guard<std::mutex> lock(_mutex);

        //构建更新会话时间戳的SQL语句
        std::string sql=
        "UPDATE Session SET update_time=? WHERE session_id=?";

        INFO("更新会话时间戳成功: {}",sql);

        //准备SQL语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return false;
        }
        INFO("更新会话时间戳成功: {}",sql);

        //绑定参数
        sqlite3_bind_int64(stmt,1,static_cast<int64_t>(updateAt));
        sqlite3_bind_text(stmt,2,sessionId.c_str(),-1,SQLITE_TRANSIENT);

        //执行sql语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return false;
        }
        //释放语句
        sqlite3_finalize(stmt);
        INFO("更新会话时间戳成功: {}",sessionId);
        return true;
    }
    //删除指定会话
    bool DataManager::DeleteSession(const std::string& sessionId)
    {
        std:: lock_guard<std::mutex> lock(_mutex);

        //构建删除会话的SQL语句
        std::string sql=
        "DELETE FROM Session WHERE session_id=?";
        INFO("删除会话成功: {}",sql);

        //准备SQL语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return false;
        }
        INFO("删除会话成功: {}",sql);

        //绑定参数
        sqlite3_bind_text(stmt,1,sessionId.c_str(),-1,SQLITE_TRANSIENT);

        //执行sql语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return false;
        }
        //释放语句
        sqlite3_finalize(stmt);
        INFO("删除会话成功: {}",sessionId);
        return true;
    }
    //删除所有会话
    bool DataManager::DeleteAllSessions()
    {
        std::lock_guard<std::mutex> lock(_mutex);
        
        //构建sql语句
        std::string sql=
        "DELETE FROM Session";
        
        //准备SQL语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return false;
        }
        //执行sql语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return false;
        }
        //释放语句
        sqlite3_finalize(stmt);
        INFO("删除所有会话成功: {}",sql);
        return true;
    }

    //获取所有会话id
    std::vector<std::string> DataManager::GetAllSessionIds() const
    {
        std:: lock_guard<std::mutex> lock(_mutex);

        //构建查询所有会话id的SQL语句
        std::string sql=
        "SELECT session_id FROM Session ORDER BY update_time DESC";
        INFO("查询所有会话id成功: {}",sql);
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return {};
        }
        std::vector<std::string> sessionIds;
        //SQLITE_ROW：表示当前已定位到一行有效数据
        while(sqlite3_step(stmt)==SQLITE_ROW)
        {
            sessionIds.push_back(reinterpret_cast<const char*>(sqlite3_column_text(stmt,0)));
        }
        //释放语句
        sqlite3_finalize(stmt);
        INFO("查询所有会话id成功: {}",sessionIds.size());
        return sessionIds;
    }
    //获取所有session信息，并按照更新时间降序排序
    std::vector<std::shared_ptr<Session>> DataManager::GetAllSessions() const
    {
        std:: lock_guard<std::mutex> lock(_mutex);

        //构建查询所有会话的SQL语句
        std::string sql=
        "SELECT session_id,model_name,create_time,update_time FROM Session ORDER BY update_time DESC";

        INFO("查询所有会话成功: {}",sql);
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return {};
        }
        //存储所有会话信息的数组
        std::vector<std::shared_ptr<Session>> sessions;
        //SQLITE_ROW：表示当前已定位到一行有效数据
        while(sqlite3_step(stmt)==SQLITE_ROW)
        {
            std::string sessionId=reinterpret_cast<const char*>(sqlite3_column_text(stmt,0));
            std::string modelName=reinterpret_cast<const char*>(sqlite3_column_text(stmt,1));
            int64_t createAt=sqlite3_column_int64(stmt,2);
            int64_t updateAt=sqlite3_column_int64(stmt,3);
            //创建会话对象，记录各个字段数据，然后存储到数组中
            auto session =std::make_shared<Session>(modelName);
            session->_sessionid=sessionId;
            session->_createAt=createAt;
            session->_updateAt=updateAt;
            //从结果中提取数据
            sessions.push_back(session);

            //历史消息暂时不获取，需要的时候再通过会话id进行获取
        }
        //释放语句
        sqlite3_finalize(stmt);
        INFO("查询所有会话成功: {}",sessions.size());
        return sessions;
    }
    //获取会话总数
    size_t DataManager::GetSessionCount() const
    {
        std::lock_guard<std::mutex> lock(_mutex);
        
        //构建查询会话总数的SQL语句
        std::string sql=
        "SELECT COUNT(*) FROM Session";
        INFO("查询会话总数成功: {}",sql);

        //准备sql语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return 0;
        }
        INFO("查询会话总数成功: {}",sql);

        //执行sql语句，ROW表示查询到结果，查询结果集中有一行数据可供读取。
        //DONE表示查询完成，没有更多数据可供读取了，此处要判断是否有数据即ROW
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_ROW)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return 0;
        }
        //获取会话总数
        size_t count=sqlite3_column_int64(stmt,0);

        //释放语句
        sqlite3_finalize(stmt);
        INFO("查询会话总数成功: {}",count);
        return count;
    }
////////////////////////////////////////Message//////////////////////////////////////////

    //插入新消息，要更新会话的时间戳
    bool DataManager::InsertMessage(const std::string& sessionId,const Message& message)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        //构建插入消息的SQL语句
        std::string sql=
        "INSERT INTO Message (message_id,session_id,role,content,timestamp) VALUES (?,?,?,?,?)";    
        INFO("插入消息成功: {}",sql);

        //准备SQL语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return false;
        }
        INFO("插入消息成功: {}",sql);

        //绑定参数
        sqlite3_bind_text(stmt,1,message._messageid.c_str(),-1,SQLITE_STATIC);
        sqlite3_bind_text(stmt,2,sessionId.c_str(),-1,SQLITE_STATIC);
        sqlite3_bind_text(stmt,3,message._role.c_str(),-1,SQLITE_STATIC);
        sqlite3_bind_text(stmt,4,message._content.c_str(),-1,SQLITE_STATIC);
        //static_cast<int64_t>:将std::time_t转换为int64_t类型
        sqlite3_bind_int64(stmt,5,static_cast<int64_t>(message._timestamp));

        //执行SQL语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        //更新session的update
        std::string updateSQL=
        "UPDATE Session SET update_time=? WHERE session_id=?";

        //准备sql语句
        sqlite3_stmt* updateStmt=nullptr;
        rc=sqlite3_prepare_v2(_db,updateSQL.c_str(),-1,&updateStmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return false;
        }
        INFO("更新会话时间戳成功: {}",updateSQL);

        //绑定参数
        sqlite3_bind_int64(updateStmt,1,static_cast<int64_t>(message._timestamp));
        sqlite3_bind_text(updateStmt,2,sessionId.c_str(),-1,SQLITE_STATIC);

        //执行SQL语句
        rc=sqlite3_step(updateStmt);
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(updateStmt);
            return false;
        }

        //释放语句
        sqlite3_finalize(updateStmt);
        INFO("InsertMessage成功: {}",message._messageid);

        return true;
    }

    //获取指定会话中所有的历史消息
    std::vector<Message> DataManager::GetSessionMessages(const std::string& sessionId) const
    {
        std::lock_guard<std::mutex> lock(_mutex);

        //创建查询sql语句
        std::string sql=
        "SELECT message_id,role,content,timestamp FROM Message WHERE session_id=? ORDER BY timestamp";

        INFO("查询会话历史消息成功: {}",sql);

        //准备sql语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return {};
        }
        INFO("查询会话历史消息成功: {}",sql);

        //绑定参数
        sqlite3_bind_text(stmt,1,sessionId.c_str(),-1,SQLITE_STATIC);

        //执行sql语句
        std::vector<Message> messages;
        while((rc=sqlite3_step(stmt))==SQLITE_ROW)
        {
            Message message;
            //reinterpret_cast显式类型转换更明确
            message._messageid=reinterpret_cast<const char*>(sqlite3_column_text(stmt,0));
            message._role=reinterpret_cast<const char*>(sqlite3_column_text(stmt,1));
            message._content=reinterpret_cast<const char*>(sqlite3_column_text(stmt,2));
            message._timestamp=sqlite3_column_int64(stmt,3);
            messages.push_back(message);
        }
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return {};
        }

        //释放语句
        sqlite3_finalize(stmt);
        INFO("查询会话历史消息成功: {}",sessionId);
        return messages;
    }

    //删除指定会话下的所有消息
    bool DataManager::DeleteSessionMessages(const std::string& sessionId)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        //构建删除消息的SQL语句
        std::string sql=
        "DELETE FROM Message WHERE session_id=?";
        INFO("删除消息成功: {}",sql);

        //准备SQL语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,sql.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            ERR("准备SQL语句失败: {}",sqlite3_errmsg(_db));
            return false;
        }
        INFO("删除消息成功: {}",sql);

        //绑定参数
        sqlite3_bind_text(stmt,1,sessionId.c_str(),-1,SQLITE_TRANSIENT);

        //执行SQL语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            ERR("执行SQL语句失败: {}",sqlite3_errmsg(_db));
            sqlite3_finalize(stmt);
            return false;
        }

        //释放语句
        sqlite3_finalize(stmt);
        INFO("DeleteMessage成功: {}",sessionId);
        return true;
    }
   }
