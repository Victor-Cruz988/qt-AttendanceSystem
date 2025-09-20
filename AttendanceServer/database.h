#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QSqlDatabase>

//数据库类 设置为单例模式
class Database : public QObject
{
    Q_OBJECT

public:
    ~Database();
    static Database &getInstance();
    bool userRegister(QString user, QString pwd, QString name, QString id, QString tel, QString profile);
    bool userLogin(QString user, QString pwd);
    bool userRetrieve(QString user, QString name, QString id, QString tel);
    bool userExist(QString user);

    QList<QMap<QString, QString>> searchEmployees(const QString &keyword);

    bool changePassword(QString user, QString newpwd);
    bool changeProfile(QString user, QString newprofile);

    bool change_t_employee(QString user, QString pwd, QString name, QString id, QString tel);
    bool change_t_info(QString user, QString gender, QString age, QDate birthday);
    bool change_t_info_career(QString user, QString department, QString position, QString salary, QDate join_date);

    QString getProfile(QString user);
    QString getRealName(QString user);
    QString gerPassword(QString user);
    QString getID(QString user);
    QString getTel(QString user);

    QString getAge(QString user);
    QDate getBirthDay(QString user);
    QString getGender(QString user);

    QString getJoinDate(QString user);
    QString getDepartment(QString user);
    QString getPosition(QString user);
    QString getSalary(QString user);
    int64_t getFaceID(QString user);

    QStringList getUserInfoByFaceID(int64_t face_id);
    bool setFaceID(QString user, int64_t face_id);

    bool addAttendanceRecord(QString employee_id);
    QStringList getAllUserInfo();
    QStringList getAllAttendanceInfo();
    QStringList getAttendanceByDate(QDate &date);
    QStringList searchAttendance(QString &keyword);


private:
    bool databaseInit();

private:
    explicit Database(QObject *parent = nullptr);
    Database(const Database &) = delete;            //删除拷贝构造函数
    Database & operator=(const Database &) = delete;    //删除赋值拷贝运算符


private:
    QSqlDatabase *db;


signals:
};

#endif // DATABASE_H
