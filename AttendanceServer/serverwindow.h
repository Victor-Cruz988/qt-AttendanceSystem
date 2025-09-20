#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>
#include <logindialog.h>
#include "database.h"
#include <QStandardItemModel>
#include <opencv.hpp>
#include <QTimer>
#include <QDate>
#include <QTcpServer>
#include <QTcpSocket>
#include "faceobject.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class ServerWindow;
}
QT_END_NAMESPACE

class ServerWindow : public QMainWindow
{
    Q_OBJECT

public:
    ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow();
    void pageInit();

signals:
    void queryFace(cv::Mat& face_image);

private slots:
    void serverInit(QString user);
    void readFrame();
    void slotNewConnection();
    void slotClientReadyRead();
    void slotSendResult(int64_t face_id);


private slots:
    void on_btn_exit_login_clicked();

    void on_btn_turn_on_camera_clicked();

    void on_btn_turn_off_camera_clicked();

    void on_btn_update_clicked();

    void on_btn_update_profile_clicked();

    void on_btn_recover_profile_clicked();

    void on_btn_save_profile_clicked();

    void on_btn_finish_update_clicked();

    void on_btn_cancel_update_clicked();

    void on_dateEdit_birthday_dateChanged(const QDate &date);

    void on_lineEdit_age_textChanged(const QString &arg1);

    void on_btn_set_career_clicked();

    void on_comboBox_department_currentIndexChanged(int index);

    void on_comboBox_position_currentIndexChanged(int index);

    void on_btn_set_career_finish_clicked();

    void on_btn_search_employee_clicked();

    void on_btn_search_anttendance_clicked();

    void on_btn_get_shot_clicked();

    void on_btn_show_all_employees_clicked();

    void on_btn_attendance_all_clicked();

    void on_btn_attendance_by_time_clicked();

private:
    QTcpServer server;  //TCP服务端
    QTcpSocket *client; //客户端套接字
    FaceObject face_object; //人脸处理对象
    QByteArray head_data;  //拍照时保存的头像数据

private:
    Ui::ServerWindow *ui;
    LoginDialog *login;     //登陆界面对象指针
    Database &db;       //数据库对象

    QStringList position[4]; //部门对应的职位

    cv::VideoCapture capture;
    cv::CascadeClassifier cascade;  //级联分类器对象
    QTimer *timer;

    QStandardItemModel *tableView_model;
    QStandardItemModel *tableView_employee_model;


private:
    QString user;           //保存操作用户的账号
    QString profile;
    QString newprofile;

    QString pwd;
    QString name;
    QString id;
    QString tel;

    QString gender;
    QString age;
    QDate birthday;

};
#endif // SERVERWINDOW_H
