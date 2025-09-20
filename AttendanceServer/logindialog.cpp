#include "logindialog.h"
#include "ui_logindialog.h"
#include <QMessageBox>
#include <QRandomGenerator>
#include <QString>
#include <QMovie>
#include <QDir>
#include <QFileDialog>

LoginDialog::LoginDialog(QWidget *parent): QDialog(parent), ui(new Ui::LoginDialog),db(Database::getInstance())
{
    ui->setupUi(this);

    ui->stackedWidget->setCurrentWidget(ui->page_login);

    // 设置登录按钮为默认按钮
    ui->btn_login->setDefault(true);

    //显示默认头像
    ui->label_login_profile->setPixmap(QPixmap(":/imgs/default_profile.png"));
    ui->label_login_profile->setScaledContents(true);

    //账号密码输入框左侧图标
    ui->label_account->setPixmap(QPixmap(":/imgs/account.png"));
    ui->label_account->setScaledContents(true);
    ui->label_password->setPixmap(QPixmap(":/imgs/password.png"));
    ui->label_password->setScaledContents(true);

    //加载配置文件
    loadSetting();

    //登录界面背景
    QMovie *login_mov = new QMovie(":/imgs/background.gif");
    ui->label_login_background->setScaledContents(true);
    ui->label_login_background->setMovie(login_mov);
    login_mov->start();

    // ui->label_login_background->setPixmap(QPixmap(":/imgs/background.png"));
    // ui->label_login_background->setScaledContents(true);
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

void LoginDialog::setLoginProfile(QString profile)
{
    ui->label_login_profile->setPixmap(QPixmap(profile));
}


//生成随机值
QString LoginDialog::generateRandomCode()
{
    const QString chars = "abcdefghijklmnopqrstuvwxyz0123456789";
    QString result;

    for (int i = 0; i < 4; ++i)
    {
        int index = QRandomGenerator::global()->bounded(chars.size()); // 随机下标
        result.append(chars.at(index));
    }

    return result;

}

//加载配置文件
void LoginDialog::loadSetting()
{
    //实例化配置文件对象
    setting = new QSettings("setting.ini", QSettings::IniFormat, this);
    //读取配置
    bool is_remember = setting->value("State/remember").toBool();

    //设置登陆界面记住密码状态
    ui->checkBox_rememberme->setChecked(is_remember);
    if(is_remember)
    {
        QString user = setting->value("User/user").toString();
        ui->lineEdit_user->setText(user);
        ui->lineEdit_pswd->setText(setting->value("User/pswd").toString());

        QString login_profile = db.getProfile(user);
        if(login_profile.isEmpty())
        {
            login_profile = ":/imgs/default_profile.png";
        }

        // qDebug() << login_profile;
        ui->label_login_profile->setPixmap(QPixmap(login_profile));

        //将焦点交给登录按钮
        ui->btn_login->setFocus();
    }
}


//登录页面 的立即注册按钮
void LoginDialog::on_btn_register_clicked()
{
    profile.clear();    //清空保存的头像路径
    profile = ":/imgs/default_profile.png";
    ui->stackedWidget->setCurrentWidget(ui->page_register);

    // ui->lineEdit_pswd->clear();
    ui->btn_register_verification->setText(generateRandomCode());

    ui->label_register_profile->setPixmap(QPixmap(":/imgs/default_profile.png"));
    ui->label_register_profile->setScaledContents(true);
}


//注册页面 的取消按钮
void LoginDialog::on_btn_cancel_register_clicked()
{
    if(QMessageBox::question(this, "提示", "是否取消注册？") == QMessageBox::Yes)
    {
        ui->lineEdit_register_user->clear();
        ui->lineEdit_register_pswd->clear();
        ui->lineEdit_register_pswd2->clear();
        ui->lineEdit_register_id->clear();
        ui->lineEdit_register_tel->clear();
        ui->lineEdit_register_verfication->clear();

        ui->stackedWidget->setCurrentWidget(ui->page_login);
    }
}


//登录界面 的“显示密码”勾选框
void LoginDialog::on_checkBox_showpwd_stateChanged(int arg1)
{
    if (arg1 == Qt::Checked)
    {
        ui->lineEdit_pswd->setEchoMode(QLineEdit::Normal);   // 明文显示
    }
    else
    {
        ui->lineEdit_pswd->setEchoMode(QLineEdit::Password); // 密码显示
    }
}


//登录界面 的找回按钮->找回界面1
void LoginDialog::on_btn_retrieve_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_retrieve);
    ui->btn_retrieve_verification->setText(generateRandomCode());
    // ui->lineEdit_pswd->clear();
}


//登录界面 的登录按钮
void LoginDialog::on_btn_login_clicked()
{
    QString user = ui->lineEdit_user->text();
    QString pwd = ui->lineEdit_pswd->text();

    if(user.isEmpty() or pwd.isEmpty())
    {
        QMessageBox::warning(this, "警告", "账号或密码不能为空！");
        return;
    }

    if(db.userLogin(user, pwd))
    {
        bool is_remember = ui->checkBox_rememberme->isChecked();
        setting->setValue("State/remember", is_remember);
        if(is_remember)
        {
            //配置文件
            setting->setValue("User/user", user);
            setting->setValue("User/pswd", pwd);

            ui->btn_login->setFocus();
        }
        else
        {
            // 只有在没有勾选"记住我"时才清空密码
            ui->lineEdit_pswd->clear();
        }

        close();
        emit loginSuccess(user);
    }
    else
    {
        QMessageBox::critical(this, "错误", "账号或密码错误！");
        ui->lineEdit_pswd->clear();
        ui->lineEdit_pswd->setFocus();
        return;
    }

}


//注册界面 的完成按钮
void LoginDialog::on_btn_register_finish_clicked()
{
    QString user = ui->lineEdit_register_user->text();
    QString pwd = ui->lineEdit_register_pswd->text();
    QString pwd2 = ui->lineEdit_register_pswd2->text();
    QString name = ui->lineEdit_register_realname->text();
    QString id = ui->lineEdit_register_id->text();
    QString tel = ui->lineEdit_register_tel->text();
    QString input_vercode = ui->lineEdit_register_verfication->text();
    QString vercode = ui->btn_register_verification->text();

    if (user.isEmpty() or pwd.isEmpty())
    {
        QMessageBox::warning(this, "提示", "账号或密码不能为空！");
        return;
    }
    if(name.isEmpty() or id.isEmpty() or tel.isEmpty())
    {
        QMessageBox::warning(this, "提示", "请将个人信息填写完整！");
        return;
    }
    if(user.length() != 12)
    {
        QMessageBox::warning(this, "提示", "账号长度需要为12位！");
        return;
    }
    if(pwd.length() < 6 or pwd.length() < 6)
    {
        QMessageBox::warning(this, "提示", "密码长度不能小于6位！");
        return;
    }
    if(id.length() != 18)
    {
        QMessageBox::warning(this, "提示", "身份证输入有误！");
        return;
    }
    if(tel.length() != 11)
    {
        QMessageBox::warning(this, "提示", "手机号输入有误！");
        return;
    }
    if(pwd != pwd2)
    {
        QMessageBox::warning(this, "提示", "两次密码输入不一致！");
        return;
    }

    if(vercode != input_vercode)
    {
        QMessageBox::warning(this, "提示", "验证码错误！");
        ui->btn_register_verification->setText(generateRandomCode());
        ui->lineEdit_register_verfication->clear();
        return;
    }

    bool ok = db.userRegister(user, pwd, name, id, tel, profile);
    if(!ok)
    {
        QMessageBox::critical(this,"失败","注册失败，请检查信息是否正确！");
        //重新生成验证码
        ui->lineEdit_register_verfication->clear();
        ui->btn_register_verification->setText(generateRandomCode());
        return;
    }

    // qDebug() << "头像路径: " << profile;

    QMessageBox::information(this, "提示", "注册成功！");
    ui->lineEdit_register_user->clear();
    ui->lineEdit_register_pswd->clear();
    ui->lineEdit_register_pswd2->clear();
    ui->lineEdit_register_id->clear();
    ui->lineEdit_register_tel->clear();
    ui->lineEdit_register_realname->clear();
    ui->lineEdit_register_verfication->clear();

    ui->stackedWidget->setCurrentWidget(ui->page_login);
    ui->lineEdit_user->setText(user);
    ui->lineEdit_pswd->clear();
    ui->lineEdit_pswd->setFocus();
}


//找回界面1 的提交按钮
void LoginDialog::on_btn_retrieve_finish_clicked()
{
    QString user = ui->lineEdit_retrieve_user->text();
    QString name = ui->lineEdit_retrieve_realname->text();
    QString id = ui->lineEdit_retrieve_id->text();
    QString tel = ui->lineEdit_retrieve_cel->text();
    QString input_vercode = ui->lineEdit_retrieve_verfication->text();
    QString vercode = ui->btn_retrieve_verification->text();

    if(user.isEmpty() or name.isEmpty() or id.isEmpty() or tel.isEmpty())
    {
        QMessageBox::warning(this, "提示", "请将信息填写完整！");
        return;
    }
    if(input_vercode.isEmpty())
    {
        QMessageBox::warning(this, "提示", "请填写验证码！");
        return;
    }

    if(input_vercode != vercode)
    {
        QMessageBox::warning(this, "提示", "验证码错误！");
        ui->lineEdit_retrieve_verfication->clear();
        ui->btn_retrieve_verification->setText(generateRandomCode());
        return;
    }

    bool ok = db.userRetrieve(user, name, id, tel);
    if(ok)
    {
        retrieve_user = user;
        QMessageBox::information(this, "提示", "验证成功！");

        ui->lineEdit_retrieve_user->clear();
        ui->lineEdit_retrieve_realname->clear();
        ui->lineEdit_retrieve_id->clear();
        ui->lineEdit_retrieve_cel->clear();
        ui->lineEdit_retrieve_verfication->clear();

        ui->stackedWidget->setCurrentWidget(ui->page_retrieve_2);

        return;
    }
    else
    {
        QMessageBox::critical(this, "错误", "验证失败，请检查信息正确性！");
        ui->lineEdit_retrieve_verfication->clear();
        ui->btn_retrieve_verification->setText(generateRandomCode());
        return;
    }
}


//找回界面1 的退出按钮
void LoginDialog::on_btn_retrieve_exit_clicked()
{
    if(QMessageBox::question(this, "提示", "是否返回登录界面？") == QMessageBox::Yes)
    {
        ui->lineEdit_retrieve_user->clear();
        ui->lineEdit_retrieve_realname->clear();
        ui->lineEdit_retrieve_id->clear();
        ui->lineEdit_retrieve_cel->clear();
        ui->lineEdit_retrieve_verfication->clear();

        ui->stackedWidget->setCurrentWidget(ui->page_login);
    }
}


//注册界面 的选择头像选择框
void LoginDialog::on_comboBox_select_currentTextChanged(const QString &arg1)
{
    if(arg1 == "default")
    {
        profile = ":/imgs/default_profile.png";
        ui->label_register_profile->setPixmap(QPixmap(profile));
    }
    else if(arg1 == "boy")
    {
        profile = ":/imgs/boy.png";
        ui->label_register_profile->setPixmap(QPixmap(profile));
    }
    else if(arg1 == "woman")
    {
        profile = ":/imgs/woman.png";
        ui->label_register_profile->setPixmap(QPixmap(profile));
    }
    else if(arg1 == "man")
    {
        profile = ":/imgs/man.png";
        ui->label_register_profile->setPixmap(QPixmap(profile));
    }
    else if(arg1 == "sir")
    {
        profile = ":/imgs/sir.png";
        ui->label_register_profile->setPixmap(QPixmap(profile));
    }
    else if(arg1 == "panda")
    {
        profile = ":/imgs/panda.png";
        ui->label_register_profile->setPixmap(QPixmap(profile));
    }
    else if(arg1 == "自定义")
    {
        QString fileName = QFileDialog::getOpenFileName(
            this,
            "选择头像",
            QDir::homePath(),
            "Images (*.png *.jpg *.jpeg *.bmp)"
            );

        if(!fileName.isEmpty())
        {
            QPixmap pix(fileName);
            if(!pix.isNull())
            {
                profile = fileName;  // 保存自定义头像的完整路径
                ui->label_register_profile->setPixmap(pix);
                ui->label_register_profile->setScaledContents(true);
            }
            else
            {
                QMessageBox::warning(this, "提示", "无法加载该图片！");
            }
        }
    }
}


//找回界面2 的确定按钮
void LoginDialog::on_btn_retrieve_finish_2_clicked()
{
    QString pwd = ui->lineEdit_retrieve_pwd->text();
    QString pwd2 = ui->lineEdit_retrieve_pwd_2->text();
    if(pwd.isEmpty() or pwd2.isEmpty())
    {
        QMessageBox::warning(this, "提示", "密码不能为空！");
        return;
    }
    if(pwd != pwd2)
    {
        QMessageBox::warning(this, "提示", "两次密码输入不一致！");
        return;
    }

    bool ok = db.changePassword(this->retrieve_user, pwd);
    if(ok)
    {
        QMessageBox::information(this, "提示", "重置密码成功！");
        ui->lineEdit_retrieve_pwd->clear();
        ui->lineEdit_retrieve_pwd_2->clear();

        ui->lineEdit_user->clear();
        ui->lineEdit_pswd->clear();
        ui->lineEdit_user->setText(retrieve_user);

        ui->stackedWidget->setCurrentWidget(ui->page_login);
        retrieve_user.clear();
    }
    else
    {
        QMessageBox::critical(this, "错误", "重置密码失败，请重试！");
        ui->lineEdit_retrieve_pwd->clear();
        ui->lineEdit_retrieve_pwd_2->clear();
        return;
    }

}


//找回界面1 验证码按钮
void LoginDialog::on_btn_retrieve_verification_clicked()
{
    ui->btn_retrieve_verification->setText(generateRandomCode());
}

//注册界面 的验证码按钮
void LoginDialog::on_btn_register_verification_clicked()
{
    ui->btn_register_verification->setText(generateRandomCode());
}


//登录界面 输入密码自动获取头像
void LoginDialog::on_lineEdit_user_textChanged(const QString &user)
{
    QString login_profile = db.getProfile(user);
    // qDebug() << login_profile;
    if(login_profile.isEmpty())
    {
        login_profile = ":/imgs/default_profile.png";
    }
    ui->label_login_profile->setPixmap(QPixmap(login_profile));
}

