#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include "database.h"
#include <QSettings>

QT_BEGIN_NAMESPACE
namespace Ui {
class LoginDialog;
}
QT_END_NAMESPACE

class LoginDialog : public QDialog
{
    Q_OBJECT

signals:
    void loginSuccess(QString user);

public:
    LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog();
    void setLoginProfile(QString profile);

    QString generateRandomCode();
    void loadSetting();             //加载配置文件


private slots:
    void on_btn_register_clicked();

    void on_btn_cancel_register_clicked();

    void on_checkBox_showpwd_stateChanged(int arg1);

    void on_btn_retrieve_clicked();

    void on_btn_login_clicked();

    void on_btn_register_finish_clicked();

    void on_btn_retrieve_finish_clicked();

    void on_btn_retrieve_exit_clicked();

    void on_comboBox_select_currentTextChanged(const QString &arg1);

    void on_btn_retrieve_finish_2_clicked();

    void on_btn_retrieve_verification_clicked();

    void on_btn_register_verification_clicked();

    void on_lineEdit_user_textChanged(const QString &arg1);

private:
    Ui::LoginDialog *ui;
    Database &db;       //数据库对象
    QString profile;    //注册时用户选择的头像路径
    QString retrieve_user;  //找回用户的id
    QSettings *setting;     //配置文件对象指针


};
#endif // LOGINDIALOG_H
