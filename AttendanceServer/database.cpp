#include "database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDate>

Database::Database(QObject *parent): QObject{parent}
{
    if(!databaseInit())
    {
        qDebug() << "init fail!";
        exit(-1);
    }
}

Database::~Database()
{
    db->close();
    delete db;
}

Database &Database::getInstance()
{
    static Database d;
    return d;
}

bool Database::userRegister(QString user, QString pwd, QString name, QString id, QString tel, QString profile)
{
    QSqlQuery query(*db);
    query.prepare("insert into t_employee (user, pwd, name, id, tel, profile) "
                  "values (?, ?, ?, ?, ?, ?);");
    query.addBindValue(user);
    query.addBindValue(pwd);
    query.addBindValue(name);
    query.addBindValue(id);
    query.addBindValue(tel);
    query.addBindValue(profile);

    if(!query.exec())
    {
        qDebug() << "insert into t_employee error:"+query.lastError().text();
        return false;
    }

    query.prepare("insert into t_info (user_id) values(?);");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "insert into t_info error:"+query.lastError().text();
        return false;
    }

    return true;
}

bool Database::userLogin(QString user, QString pwd)
{
    QSqlQuery query(*db);
    query.prepare("select * from t_employee where user=? and pwd=?;");
    query.addBindValue(user);
    query.addBindValue(pwd);

    if(!query.exec())
    {
        qDebug() << "user login error:"+query.lastError().text();
        return false;
    }

    //判断是否查询到了记录
    if(query.next())
    {
        return true;
    }
    return false;
}

bool Database::userRetrieve(QString user, QString name, QString id, QString tel)
{
    QSqlQuery query(*db);
    query.prepare("select * from t_employee where user=? and name=? and id=? and tel=?;");
    query.addBindValue(user);
    query.addBindValue(name);
    query.addBindValue(id);
    query.addBindValue(tel);


    if(!query.exec())
    {
        qDebug() << "user retrieve error:"+query.lastError().text();
        return false;
    }

    //判断是否查询到了记录
    if(query.next())
    {
        return true;
    }
    return false;
}

bool Database::userExist(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select * from t_employee where user=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "user finding error:"+query.lastError().text();
        return false;
    }

    //判断是否查询到了记录
    if(query.next())
    {
        return true;
    }
    return false;
}

QList<QMap<QString, QString> > Database::searchEmployees(const QString &keyword)
{
    QList<QMap<QString, QString>> employees;
    QSqlQuery query(*db);

    // 模糊查询SQL，支持按用户名、姓名、身份证号、手机号查找
    QString sql = "SELECT e.user, e.name, e.id, e.tel, "
                  "i.gender, i.age, i.join_date, i.department, i.position, i.face_id "
                  "FROM t_employee e "
                  "LEFT JOIN t_info i ON e.user = i.user_id "
                  "WHERE e.user LIKE ? OR e.name LIKE ? OR i.department LIKE ? OR i.position LIKE ?";

    query.prepare(sql);
    QString likeKeyword = "%" + keyword + "%";
    query.addBindValue(likeKeyword);
    query.addBindValue(likeKeyword);
    query.addBindValue(likeKeyword);
    query.addBindValue(likeKeyword);

    if(!query.exec())
    {
        qDebug() << "search employees error:" + query.lastError().text();
        return employees;
    }

    while(query.next())
    {
        QMap<QString, QString> employee;
        employee["user"] = query.value(0).toString();
        employee["name"] = query.value(1).toString();
        employee["id"] = query.value(2).toString();
        employee["tel"] = query.value(3).toString();
        employee["gender"] = query.value(4).toString();
        employee["age"] = query.value(5).toString();
        employee["join_date"] = query.value(6).toString();
        employee["department"] = query.value(7).toString();
        employee["position"] = query.value(8).toString();
        employee["face_id"] = query.value(9).toString();

        employees.append(employee);
    }

    return employees;
}

bool Database::changePassword(QString user, QString newpwd)
{
    QSqlQuery query(*db);
    query.prepare("update t_employee set pwd=? where user=? ;");
    query.addBindValue(newpwd);
    query.addBindValue(user);


    if(!query.exec())
    {
        qDebug() << "user change password error:"+query.lastError().text();
        return false;
    }
    return true;
}

bool Database::changeProfile(QString user, QString newprofile)
{
    QSqlQuery query(*db);
    query.prepare("update t_employee set profile=? where user=? ;");
    query.addBindValue(newprofile);
    query.addBindValue(user);


    if(!query.exec())
    {
        qDebug() << "user change newprofile error:"+query.lastError().text();
        return false;
    }
    return true;
}

bool Database::change_t_employee(QString user, QString pwd, QString name, QString id, QString tel)
{
    QSqlQuery query(*db);
    query.prepare("update t_employee set pwd=?, name=?, id=?, tel=? where user=?;");
    query.addBindValue(pwd);
    query.addBindValue(name);
    query.addBindValue(id);
    query.addBindValue(tel);
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "change t_employee error:"+query.lastError().text();
        return false;
    }

    return true;
}

bool Database::change_t_info(QString user, QString gender, QString age, QDate birthday)
{
    QSqlQuery query(*db);

    query.prepare("update t_info set gender=?, age=?, birthday=? where user_id=?;");
    query.addBindValue(gender);
    query.addBindValue(age);
    query.addBindValue(birthday);   //tostring(YY-MM-DD)
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "change t_info error:"+query.lastError().text();
        return false;
    }

    return true;
}

bool Database::change_t_info_career(QString user, QString department, QString position, QString salary, QDate join_date)
{
    QSqlQuery query(*db);

    query.prepare("update t_info set department=?, position=?, salary=?, join_date=? where user_id=?;");
    query.addBindValue(department);
    query.addBindValue(position);
    query.addBindValue(salary);
    query.addBindValue(join_date);
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "change t_info_career error:"+query.lastError().text();
        return false;
    }

    return true;
}

QString Database::getProfile(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select profile from t_employee where user=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get user profile error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QString Database::getRealName(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select name from t_employee where user=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get user name error:"+query.lastError().text();
        return "未知用户";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "未知用户";
}

QString Database::gerPassword(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select pwd from t_employee where user=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get pwd error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QString Database::getID(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select id from t_employee where user=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get id error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QString Database::getTel(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select tel from t_employee where user=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get tel error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QString Database::getAge(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select age from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get age error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QDate Database::getBirthDay(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select age from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get age error:"+query.lastError().text();
        return QDate(2000,1,1);
    }

    if(query.next())
    {
        return query.value(0).toDate();
    }
    return QDate(2000,1,1);
}

QString Database::getGender(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select gender from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get gender error:"+query.lastError().text();
        return "男";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "男";
}

QString Database::getJoinDate(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select join_date from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get join_date error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QString Database::getDepartment(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select department from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get department error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QString Database::getPosition(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select position from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get position error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

QString Database::getSalary(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select salary from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get salary error:"+query.lastError().text();
        return "";
    }

    if(query.next())
    {
        return query.value(0).toString();
    }
    return "";
}

int64_t Database::getFaceID(QString user)
{
    QSqlQuery query(*db);
    query.prepare("select face_id from t_info where user_id=?;");
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get face_id error:"+query.lastError().text();
        return -1;
    }

    if(query.next())
    {
        if (query.value(0).isNull())
        {
            return -1;  // face_id 为空
        }
        return query.value(0).toInt();  //为空返回0
    }
    return -1;
}

QStringList Database::getUserInfoByFaceID(int64_t face_id)
{
    QStringList info_list;

    if(face_id == -1)
    {
        return info_list; // 返回空列表
    }

    QSqlQuery query(*db);
    QString sql = "SELECT e.user, e.name, i.department, i.position "
                  "FROM t_employee e "
                  "INNER JOIN t_info i ON e.user = i.user_id "
                  "WHERE i.face_id = ?";

    query.prepare(sql);
    query.addBindValue(face_id);

    if(!query.exec())
    {
        qDebug() << "getUserInfoByFaceID error:" + query.lastError().text();
        return info_list;
    }

    if(query.next())
    {
        info_list << query.value(0).toString(); // user
        info_list << query.value(1).toString(); // name
        info_list << query.value(2).toString(); // department
        info_list << query.value(3).toString(); // position

        // qDebug() << "根据face_id" << face_id << "查询到用户：" << info_list;
    }
    else
    {
        qDebug() << "未找到face_id为" << face_id << "的用户";
    }

    return info_list;
}

bool Database::setFaceID(QString user, int64_t face_id)
{
    QSqlQuery query(*db);
    query.prepare("update t_info set face_id=? where user_id=?;");
    query.addBindValue(face_id);
    query.addBindValue(user);

    if(!query.exec())
    {
        qDebug() << "get face_id error:"+query.lastError().text();
        return false;
    }

    return true;
}

bool Database::addAttendanceRecord(QString employee_id)
{
    QSqlQuery query(*db);
    query.prepare("insert into t_attendance(employee_id, attendance_time) values(?,?);");
    query.addBindValue(employee_id);
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));

    if(!query.exec())
    {
        qDebug() << "add attendance record error:"+query.lastError().text();
        return false;
    }

    return true;
}

QStringList Database::getAllUserInfo()
{
    QStringList list;
    QSqlQuery query(*db);

    // 只查询需要的字段
    query.prepare( "SELECT e.user, e.name, i.gender, i.age, i.join_date, i.department, i.position, e.tel, i.face_id "
                  "FROM t_employee e "
                  "LEFT JOIN t_info i ON e.user = i.user_id");

    if(!query.exec())
    {
        qDebug() << "getAllUserInfo error:" << query.lastError().text();
        return list;
    }

    while(query.next())
    {
        QString row = QString("%1,%2,%3,%4,%5,%6,%7,%8,%9")
        .arg(query.value(0).toString(), query.value(1).toString(), query.value(2).toString(),
        query.value(3).toString(), query.value(4).toString(), query.value(5).toString(),
        query.value(6).toString(), query.value(7).toString(), query.value(8).toString());

        list << row;
    }

    return list;
}

QStringList Database::getAllAttendanceInfo()
{
    QStringList list;
    QSqlQuery query(*db);

    query.prepare("SELECT a.number, a.employee_id, e.name, i.department, i.position, a.attendance_time "
                  "FROM t_attendance a "
                  "INNER JOIN t_employee e ON a.employee_id = e.user "
                  "LEFT JOIN t_info i ON a.employee_id = i.user_id "
                  "ORDER BY a.attendance_time DESC;");

    if(!query.exec())
    {
        qDebug() << "getAllAttendanceInfo error:" << query.lastError().text();
        return list;
    }

    while(query.next())
    {
        QString row = QString("%1,%2,%3,%4,%5,%6")
        .arg(query.value(0).toString(), query.value(1).toString(), query.value(2).toString(),
        query.value(3).toString(), query.value(4).toString(), query.value(5).toString());

        list << row;
    }

    return list;
}

QStringList Database::getAttendanceByDate(QDate &date)
{
    QStringList list;
    QSqlQuery query(*db);

    QString sql = "SELECT a.employee_id, e.name, i.department, i.position, e.tel, COUNT(*) as times "
                  "FROM t_attendance a "
                  "INNER JOIN t_employee e ON a.employee_id = e.user "
                  "LEFT JOIN t_info i ON a.employee_id = i.user_id "
                  "WHERE DATE(a.attendance_time) = ? "
                  "GROUP BY a.employee_id, e.name, i.department, i.position";

    query.prepare(sql);
    query.addBindValue(date.toString("yyyy-MM-dd"));

    if(!query.exec())
    {
        qDebug() << "getAttendanceByDate error:" << query.lastError().text();
        return list;
    }

    while(query.next())
    {
        QString row = QString("%1,%2,%3,%4,%5,%6")
        .arg(query.value(0).toString(), query.value(1).toString(), query.value(2).toString(),
        query.value(3).toString(), query.value(4).toString(), query.value(5).toString());

        list << row;
    }

    return list;
}

QStringList Database::searchAttendance(QString &keyword)
{
    QStringList list;
    QSqlQuery query(*db);

    // 模糊查询 SQL：按员工ID或姓名，统计打卡次数
    QString sql = R"(
        SELECT a.employee_id, e.name, i.department, i.position, e.tel, COUNT(*) as times
        FROM t_attendance a
        LEFT JOIN t_employee e ON a.employee_id = e.user
        LEFT JOIN t_info i ON e.user = i.user_id
        WHERE a.employee_id LIKE ? OR e.name LIKE ?
        GROUP BY a.employee_id
        ORDER BY a.employee_id
    )";

    query.prepare(sql);
    QString likeKeyword = "%" + keyword + "%";
    query.addBindValue(likeKeyword);
    query.addBindValue(likeKeyword);

    if(!query.exec())
    {
        qDebug() << "searchAttendance error:" << query.lastError().text();
        return list;
    }

    while(query.next())
    {
        QString row = QString("%1,%2,%3,%4,%5,%6")
        .arg(query.value(0).toString(), query.value(1).toString(),query.value(2).toString(),
        query.value(3).toString(), query.value(4).toString(), query.value(5).toString());

        list << row;
    }

    return list;
}



bool Database::databaseInit()
{
    db = new QSqlDatabase;
    *db = QSqlDatabase::addDatabase("QSQLITE");

    db->setDatabaseName("database.db");

    if (!db->open())
    {
        qDebug() << "Database open error:" << db->lastError().text();
        return false;
    }

    // 修复：QSqlQuery需要关联到数据库连接
    QSqlQuery query(*db);

    query.prepare("create table if not exists t_employee("
                  "user char(12) primary key not null,"
                  "pwd varchar(30) not null,"
                  "name varchar(60) not null,"
                  "id char(18) not null unique,"
                  "tel char(11) not null,"
                  "profile varchar(128) not null);");

    if(!query.exec())
    {
        qDebug() << "create table t_employee error:"+query.lastError().text();
        return false;
    }

    query.prepare("create table if not exists t_info("
                  "user_id char(12) primary key not null,"
                  "gender char(3),"
                  "age int(2),"
                  "birthday date,"
                  "join_date date,"
                  "department varchar(60),"
                  "position varchar(60),"
                  "salary float,"
                  "face_id int unique);");

    if(!query.exec())
    {
        qDebug() << "create table t_info error:"+query.lastError().text();
        return false;
    }

    query.prepare("create table if not exists t_attendance("
                  "number integer primary key autoincrement,"
                  "employee_id char(12) not null,"
                  "attendance_time datetime not null"
                  ");");

    if(!query.exec())
    {
        qDebug() << "create table t_attendance error:"+query.lastError().text();
        return false;
    }

    return true;
}




















