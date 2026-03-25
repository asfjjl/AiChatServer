#include<sqlite3.h>
#include<string>
// #include"../../sdk/include/util/MyLog.h"
#include<iostream>
#include<sstream>
struct StudentInfo
{
    int stuid;
    std::string name;
    std::string gender;
    int age;
    double score;
    StudentInfo(const std::string& name,const std::string& gender,int age,double score)
    {
        this->name=name;
        this->gender=gender;
        this->age=age;
        this->score=score;
    }
};
class StudentDB
{
public:
    //创建并打开数据库
    StudentDB(const std::string& dbName)
    {
        int rc=sqlite3_open(dbName.c_str(),&_db);
        if(rc!=SQLITE_OK)
        {
            // ERR("Failed to open database: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to open database: "<<sqlite3_errmsg(_db)<<std::endl;
            sqlite3_close(_db);
            _db=nullptr;
        }
        //初始化数据库表，创建学生信息表
        if(!InitDataBase())
        {
            // ERR("Failed to initialize database");
            std::cerr<<"Failed to initialize database"<<std::endl;
            sqlite3_close(_db);
            _db=nullptr;
        }
    }
    ~StudentDB()
    {
        sqlite3_close(_db);
    }
    bool InsertStudentInfo(const StudentInfo& studentinfo)
    {
        //插入学生信息
        std::string insertSQL="INSERT INTO StudentInfo (name,gender,age,score) VALUES (?,?,?,?)";
        
        //准备sql语句，sqlite3_prepare_v2作用是将sql语句编译成一个可执行的语句对象
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,insertSQL.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            // ERR("Failed to insert student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to insert student info: "<<sqlite3_errmsg(_db)<<std::endl;
            return false;
        }
        //绑定参数,sqlite3_bind_text作用是将字符串参数绑定到sql语句中的占位符?1
        //SQLITE_TRANSIENT在数据库内部创建一个副本，对副本操作，避免外部字符串被修改
        sqlite3_bind_text(stmt,1,studentinfo.name.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt,2,studentinfo.gender.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt,3,studentinfo.age);
        sqlite3_bind_double(stmt,4,studentinfo.score);
        //执行语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            // ERR("Failed to insert student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to insert student info: "<<sqlite3_errmsg(_db)<<std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        //清理,sqlite3_finalize作用是将绑定的参数释放，释放sql语句对象
        sqlite3_finalize(stmt);     
        return true;
    }
    bool QueryStudentInfo(const std::string& name)
    {
        //查询学生信息
        std::string querySQL="SELECT * FROM StudentInfo WHERE name=?";

        //准备sql语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,querySQL.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            // ERR("Failed to query student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to query student info: "<<sqlite3_errmsg(_db)<<std::endl;
            return false;
        }
        //绑定参数,sqlite3_bind_text作用是将字符串参数绑定到sql语句中的占位符?1
        sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_TRANSIENT);
        //执行语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_ROW)
        {
            // ERR("Failed to query student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to query student info: "<<sqlite3_errmsg(_db)<<std::endl <<"name="<<name<<std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        //提取结果
        int stuid=sqlite3_column_int(stmt,0);
        //reinterpret_cast<const char*>作用是将sqlite3_column_text返回的char*转换为std::string
        std::string tmpname=reinterpret_cast<const char*>(sqlite3_column_text(stmt,1));
        std::string tmpgender=reinterpret_cast<const char*>(sqlite3_column_text(stmt,2));
        int age=sqlite3_column_int(stmt,3);
        double score=sqlite3_column_double(stmt,4);

        //cout打印查询结果
        std::cout<<"StudentInfo: stuid="<<stuid<<", name="<<tmpname<<", gender="<<tmpgender<<", age="<<age<<", score="<<score<<std::endl;

        //
        sqlite3_finalize(stmt);
        return true;
    }
    //查询所有学生信息
    bool QueryAllStudentInfo()
    {
        //要用的sql语句
        std::string querySQL="SELECT * FROM StudentInfo";

        //准备sql语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,querySQL.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            // ERR("Failed to query student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to query student info: "<<sqlite3_errmsg(_db)<<std::endl;
            return false;
        }
        //执行sql语句
        rc=sqlite3_step(stmt);
        //SQLITE_ROW表示查询到结果，SQLITE_DONE表示查询完成
        if(rc!=SQLITE_ROW&&rc!=SQLITE_DONE)
        {
            // ERR("Failed to query student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to query student info: "<<sqlite3_errmsg(_db)<<std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        //提取结果
        std::cout<<"----------所有学生信息----------"<<std::endl;
        while(rc==SQLITE_ROW)
        {
            int stuid=sqlite3_column_int(stmt,0);
            //reinterpret_cast<const char*>作用是将sqlite3_column_text返回的char*转换为std::string
            std::string name=reinterpret_cast<const char*>(sqlite3_column_text(stmt,1));
            std::string gender=reinterpret_cast<const char*>(sqlite3_column_text(stmt,2));
            int age=sqlite3_column_int(stmt,3);
            double score=sqlite3_column_double(stmt,4);
            
            //打印结果
            std::cout<<"查询到学生的信息:"<<std::endl;
            std::cout<<"StudentInfo: stuid="<<stuid<<", name="<<name<<", gender="<<gender<<", age="<<age<<", score="<<score<<std::endl;
            
            //提取下一行
            rc=sqlite3_step(stmt);
        }

        //检测是否还有更多行
        if(rc!=SQLITE_DONE)
        {
            // ERR("Failed to query student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to query student info: "<<sqlite3_errmsg(_db)<<std::endl;
            sqlite3_finalize(stmt);
            return false;
        }

        sqlite3_finalize(stmt);
        return true;
    }
    //修改学生信息
    bool UpdateStudentInfo(const std::string& name,const StudentInfo& info)
    {
        //更新学生信息
        std::string updateSQL="UPDATE StudentInfo SET gender=?,age=?,score=? WHERE name=?";
        
        // 准备SQL语句
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,updateSQL.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            // ERR("Failed to update student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to update student info: "<<sqlite3_errmsg(_db)<<std::endl;
            return false;
        }

        //绑定参数
        sqlite3_bind_text(stmt,1,info.gender.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt,2,info.age);
        sqlite3_bind_double(stmt,3,info.score);
        sqlite3_bind_text(stmt,4,name.c_str(),-1,SQLITE_TRANSIENT);
        //执行语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            // ERR("Failed to update student info: {}",sqlite3_errmsg(_db));
            std::cout<<"Failed to update infos "<<sqlite3_errmsg(_db)<<std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        return true; 
    }
    //删除学生信息
    bool DeleteStudentInfo(const std::string& name)
    {
        //删除学生信息的sql语句
        std::string deleteSQL="DELETE FROM StudentInfo WHERE name=?";

        // 准备SQL语句来执行操作
        sqlite3_stmt* stmt=nullptr;
        int rc=sqlite3_prepare_v2(_db,deleteSQL.c_str(),-1,&stmt,nullptr);
        if(rc!=SQLITE_OK)
        {
            // ERR("Failed to delete student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to delete student info: "<<sqlite3_errmsg(_db)<<std::endl;
            return false;
        }

        //绑定参数
        sqlite3_bind_text(stmt,1,name.c_str(),-1,SQLITE_TRANSIENT);
        //执行语句
        rc=sqlite3_step(stmt);
        if(rc!=SQLITE_DONE)
        {
            // ERR("Failed to delete student info: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to delete student info: "<<sqlite3_errmsg(_db)<<std::endl;
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
        return true; 
    }

// private:
    //初始化数据库表，创建学生信息表
    bool InitDataBase()
    {
        std::string sql="CREATE TABLE IF NOT EXISTS StudentInfo (stuid INTEGER PRIMARY KEY AUTOINCREMENT,name TEXT,gender TEXT,age INTEGER,score REAL)";
        int rc=sqlite3_exec(_db,sql.c_str(),nullptr,nullptr,nullptr);
        if(rc!=SQLITE_OK)
        {
            // ERR("Failed to create table: {}",sqlite3_errmsg(_db));
            std::cerr<<"Failed to create table: "<<sqlite3_errmsg(_db)<<std::endl;
            return false;
        }

        return true;
    }

private:
    sqlite3* _db=nullptr;

};

int main()
{
    StudentInfo info1("张三","男",18,90.0);
    StudentInfo info2("李四","女",19,85.0);
    StudentInfo info3("王五","男",20,95.0);
    StudentInfo info4("赵六","女",21,88.0);

    StudentDB db("studentDB.db");
    db.InsertStudentInfo(info1);
    db.InsertStudentInfo(info2);
    db.InsertStudentInfo(info3);
    db.InsertStudentInfo(info4);

    //查看所有学生信息
    db.QueryAllStudentInfo();
    //修改学生信息
    info3.age=21;
    db.UpdateStudentInfo(info3.name,info3);
    db.QueryStudentInfo(info3.name);//查王五的信息是否修改成功

    //删除学生信息
    db.DeleteStudentInfo(info3.name);
    db.QueryAllStudentInfo();//查所有学生信息，确认王五已被删除

    return 0;
}