#include "serverwindow.h"
#include "ui_serverwindow.h"
#include <QMessageBox>
#include <QString>
#include <QDir>
#include <QFileDialog>
#include <QThread>
#include <QJsonObject>
#include <QJsonDocument>

ServerWindow::ServerWindow(QWidget *parent): QMainWindow(parent), client(nullptr), ui(new Ui::ServerWindow),db(Database::getInstance())
{
    ui->setupUi(this);

    //初始化登录界面并显示
    login = new LoginDialog;
    login->setWindowIcon(QIcon(":/imgs/icon.png"));
    login->setWindowTitle("Login");
    login->show();

    connect(login, SIGNAL(loginSuccess(QString)), this, SLOT(serverInit(QString)));

    //创建一个线程，用来处理人脸查询
    QThread *thread = new QThread(this);
    //将FaceObject对象转移到该线程中去执行
    face_object.moveToThread(thread);
    //如果需要进行人脸检测，就发送信号queryFace，让人脸检测对象去执行人脸检测的功能
    //默认连接方式是自动连接：当发送者和接收者是同线程中对象时，采用直连方式，否则使用队列连接方式
    //队列连接方式需要等到接收者所属线程的事件循环取得控制权时才取得该信号，调用相应的槽函数
    //改成直连方式！
    connect(this,SIGNAL(queryFace(cv::Mat&)),&face_object,SLOT(faceQuery(cv::Mat&)),Qt::DirectConnection);
    //人脸检测完成以后，将检测结果发送回来，接收识别结果
    connect(&face_object,SIGNAL(sendFaceID(int64_t)),this,SLOT(slotSendResult(int64_t)));
}

ServerWindow::~ServerWindow()
{
    if(capture.isOpened())
        capture.release();
    delete ui;
    delete login;
}

//服务端窗口初始化
void ServerWindow::serverInit(QString user)
{
    setWindowTitle("Management");
    setWindowIcon(QIcon(":/imgs/server_icon.png"));
    ui->label_facial_shot->setScaledContents(true);
    ui->label_facial_shot->setPixmap(QPixmap(":/imgs/face.png"));
    this->user = user;
    this->profile = db.getProfile(user);
    show();

    pageInit();

    // {
    //     //连接信号与槽：当有客户端连接的时候，去处理客户端的连接
    //     connect(&server,SIGNAL(newConnection()),this,SLOT(slotNewConnection()));
    //     //服务器开启监听
    //     server.listen(QHostAddress::Any,45678);
    // }
    //服务器监听只 connect 一次，如果没有连接过 newConnection
    if(!server.isListening())
    {
        connect(&server, &QTcpServer::newConnection, this, &ServerWindow::slotNewConnection);
        server.listen(QHostAddress::Any, 45678);
    }
}

//初始化登录后的页面
void ServerWindow::pageInit()
{
    ui->tabWidget->setCurrentIndex(3);

    position[0] << "初级软件工程师" << "高级软件工程师" << "算法工程师" << "测试工程师" << "运维工程师" << "产品经理";
    position[1] << "广告策划" << "销售代表" << "客户经理" << "市场分析师"  << "市场主管" << "市场经理";
    position[2] << "用户运营" << "内容运营" << "活动策划" << "数据分析师"  << "运营主管" << "运营总监";
    position[3] << "人事经理" << "行政助理" << "行政主管" << "会计"  << "法务专员" << "售后支持";
    ui->comboBox_position->addItems(position[0]);

    ui->label_career_state->setScaledContents(true);
    ui->label_face_state->setScaledContents(true);
    if(db.getJoinDate(user).isEmpty())
    {
        ui->label_is_in->setText("未入职");
        ui->label_career_state->setPixmap(QPixmap(":/imgs/cross.png"));
    }
    else
    {
        ui->label_is_in->setText("已入职");
        ui->lineEdit_salary->setText(db.getSalary(user));
        ui->label_career_state->setPixmap(QPixmap(":/imgs/check.png"));
    }
    if(db.getFaceID(user) == -1)
    {
        ui->label_is_face->setText("无数据");
        ui->label_face_state->setPixmap(QPixmap(":/imgs/cross.png"));
    }
    else
    {
        ui->label_is_face->setText("已录入");
        ui->label_face_state->setPixmap(QPixmap(":/imgs/check.png"));
    }


    //个人信息页面填写
    ui->label_profile->setScaledContents(true);
    ui->label_profile->setPixmap(QPixmap(profile));
    ui->lineEdit_user->setText(user);
    ui->lineEdit_pwd->setText(db.gerPassword(user));
    ui->lineEdit_name->setText(db.getRealName(user));
    ui->lineEdit_id->setText(db.getID(user));
    ui->lineEdit_tel->setText(db.getTel(user));

    ui->lineEdit_age->setText(db.getAge(user));
    ui->dateEdit_birthday->setDate(db.getBirthDay(user));
    ui->comboBox_gender->setCurrentText(db.getGender(user));

    //初始设置为不可编辑
    ui->comboBox_gender->setDisabled(true);
    ui->dateEdit_birthday->setDisabled(true);

    ui->comboBox_department->setDisabled(true);
    ui->comboBox_position->setDisabled(true);
    ui->dateEdit_join_date->setDisabled(true);
    ui->dateEdit_join_date->setDate(QDate::currentDate());  //入职时间默认为当前时间
    ui->dateEdit_attendance->setDate(QDate::currentDate());
    ui->lineEdit_salary->setText(db.getSalary(user));

    ui->btn_turn_off_camera->setDisabled(true);
    ui->btn_get_shot->setDisabled(true);
    ui->btn_set_career_finish->setDisabled(true);

    ui->btn_finish_update->setDisabled(true);
    ui->btn_save_profile->setDisabled(true);
    ui->btn_recover_profile->setDisabled(true);
    ui->btn_cancel_update->setDisabled(true);


    cascade.load("D:/environment/opencv452/etc/haarcascades/haarcascade_frontalface_alt2.xml");

    tableView_model = new QStandardItemModel;
    QStringList headers;
    headers << "次数" << "账户" << "姓名" << "部门" << "职位" << "打卡时间";
    tableView_model->setHorizontalHeaderLabels(headers);
    ui->tableView_attendance->setModel(tableView_model);
    //禁用编辑功能
    ui->tableView_attendance->setEditTriggers(QAbstractItemView::QAbstractItemView::NoEditTriggers);

    tableView_employee_model = new QStandardItemModel;
    QStringList ver;
    ver << "账户" << "姓名" << "性别" << "年龄" << "入职时间" << "部门" << "职位" << "手机号" << "Face ID";
    tableView_employee_model->setHorizontalHeaderLabels(ver);
    ui->tableView_employee->setModel(tableView_employee_model);
    //启用排序功能
    ui->tableView_employee->setSortingEnabled(true);
    //禁用编辑功能
    ui->tableView_employee->setEditTriggers(QAbstractItemView::QAbstractItemView::NoEditTriggers);
    ui->tableView_employee->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
}

void ServerWindow::slotNewConnection()
{
    //接收客户端的连接请求，并与之通信
    // client = server.nextPendingConnection();
    QTcpSocket *sock = server.nextPendingConnection();

    if(user.isEmpty())  // 没有登录用户
    {
        qDebug() << "未登录状态下有客户端接入，直接断开";
        sock->disconnectFromHost();
        sock->deleteLater();
        return;
    }

    // 如果之前有旧的 client，先清理
    if(client)
    {
        client->disconnect(this);   // 断开所有信号槽
        client->deleteLater();
        client = nullptr;
    }
    // 正常接管客户端
    client = sock;

    //连接信号与槽：当客户端有数据发送过来的时候，就去处理数据
    connect(client,SIGNAL(readyRead()),this,SLOT(slotClientReadyRead()));

    // 发送连接确认信息给客户端
    client->write("READY");

    qDebug() << "Client connected!";
}

//读取客户端发送过来的数据
void ServerWindow::slotClientReadyRead()
{
    //构造一个数据流的对象(绑定套接字设备)，用来还原数据
    QDataStream data_stream(client);
    //考虑到兼容性问题，用和客户端相同版本的方式来解析数据
    data_stream.setVersion(QDataStream::Qt_6_9);
    //判断客户端的数据是否发送完成，如果发送完成就处理数据，如果没有发送完成，等它发送完成
    static quint64 data_size = 0;   //用来保存有效数据的长度，如果这个值为0，就表示还没有读到数据
    if(data_size == 0)
    {
        //这一帧画面的数据还没有开始接收
        if(client->bytesAvailable() < (qint64)sizeof(data_size))
        {
            qDebug() << "数据长度不足8字节！";
            return;
        }
        //先获取有效数据的长度
        data_stream >> data_size;
    }
    qDebug() << "data_size=" << data_size;
    //接收后续的有效图像数据
    if(client->bytesAvailable() < (qint64)data_size)
    {
        //客户端的数据还没发完，等客户端数据都发完以后再一次性读取
        qDebug() << "数据还没传完！";
        return;
    }
    //数据完整了，获取数据
    QByteArray pic_data;
    data_stream >> pic_data;
    //将数据长度的值设置为0，方便获取下一帧数据
    data_size = 0;
    //判断图片数据是否为空
    if(pic_data.size() == 0)
    {
        qDebug() << "图片数据为空！";
        return;
    }

    //设别画面中的人脸
    //将QByteArray数据转解码为opencv中的Mat数据
    std::vector<uchar> decode;  //用来保存QByteArray中的数据
    decode.resize(pic_data.size());
    //将QByteArray对象中的图像数据拷贝到容器对象中去
    memcpy(decode.data(),pic_data.data(),pic_data.size());
    //对数据进行解码
    cv::Mat face_img = cv::imdecode(decode,cv::IMREAD_COLOR);
    //发送信号，让人脸对象去实现人脸查询
    emit queryFace(face_img);
}

//发送图像数据
void ServerWindow::slotSendResult(int64_t face_id)
{
    //如果没有识别到人脸信息，返回识别失败的结果给客户端
    QString send_data;
    if(face_id == -1)
    {
        send_data = QString(R"({"user_id":"-2", "name":"", "department":"", "position":""})");
        qDebug() << "没识别到人脸";
        //发送
        client->write(send_data.toUtf8());
        qDebug() << "faceid == -2" << send_data;
        return;
    }
    //如果匹配到了人脸，就去数据中查询这个人脸所对应的那个员工的信息，并发送给客户端
    QStringList u_info = db.getUserInfoByFaceID(face_id);
    //判断是否查询到结果
    if(!u_info.isEmpty())
    {
        //查询到了记录，获取这一条记录的所有信息
        //按照Json数据格式打包数据，发送给客户端
        QJsonObject obj;
        obj.insert("user_id", u_info[0]);
        obj.insert("name", u_info[1]);
        obj.insert("department", u_info[2]);
        obj.insert("position", u_info[3]);

        QJsonDocument doc(obj);
        send_data = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
        //发送
        client->write(send_data.toUtf8());
        //将考勤记录保存到数据库中去
        db.addAttendanceRecord(u_info[0]);
    }
    else
    {
        //没查询到记录
        //准备空结果按照Json格式使用多行字符串发送给客户端
        send_data = QString(R"({"user_id":"-1","name":"","department":"","position":""})");
        qDebug() << "识别到人脸但没查到数据";
        //发送
        client->write(send_data.toUtf8() + "\n");
    }
    qDebug() << "发送成功：" << send_data;
}

//退出登录按钮
void ServerWindow::on_btn_exit_login_clicked()
{
    if(QMessageBox::question(this, "提示", "是否退出登录？") == QMessageBox::Yes)
    {
        if(client->state() == QAbstractSocket::ConnectedState)
        {
            client->abort(); // 强制关闭
        }

        //清理保存的登录用户数据
        user.clear();
        profile.clear();
        newprofile.clear();


        // 退出登录时修改了头像则更新登录界面的显示
        if(!newprofile.isEmpty())
        {
            login->setLoginProfile(newprofile);
        }
        close();
        login->show();
    }
}

//打开摄像头按钮
void ServerWindow::on_btn_turn_on_camera_clicked()
{
    // 解锁关闭摄像头和采集按钮，禁用打开摄像头按钮
    ui->btn_turn_on_camera->setDisabled(true);
    ui->btn_turn_off_camera->setDisabled(false);
    ui->btn_get_shot->setDisabled(false);

    if(!capture.open(0))
    {
        QMessageBox::critical(this, "错误", "摄像头初始化错误！");
        return;
    }

    // 定时读取摄像头帧
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &ServerWindow::readFrame);
    timer->start(33);

    capture.set(cv::CAP_PROP_FRAME_WIDTH, 300);
    capture.set(cv::CAP_PROP_FRAME_HEIGHT, 280);
}

//读取摄像头帧画面
void ServerWindow::readFrame()
{
    cv::Mat frame;
    if(!capture.isOpened())
    {
        qDebug() << "摄像头未打开！";
        return;
    }
    if(!capture.read(frame))
    {
        qDebug() << "画面读取失败！";
        return;
    }
    if (frame.empty())
    {
        qDebug() << "未读取到画面！";
        return;
    }

    // 左右镜像
    cv::flip(frame, frame, 1);

    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

    QImage img(frame.data,frame.cols, frame.rows,frame.step,QImage::Format_RGB888);

    ui->label_facial_shot->setPixmap(QPixmap::fromImage(img).scaled(ui->label_facial_shot->size(),
                                      Qt::KeepAspectRatio,Qt::SmoothTransformation));
}

//关闭摄像头按钮
void ServerWindow::on_btn_turn_off_camera_clicked()
{
    //打开 打开摄像头按钮，禁用关闭摄像头和采集按钮
    ui->btn_turn_on_camera->setDisabled(false);
    ui->btn_turn_off_camera->setDisabled(true);
    ui->btn_get_shot->setDisabled(true);
    timer->stop();

    if (capture.isOpened())
    {
        capture.release();
    }
    //重新人脸区域设置默认图
    ui->label_facial_shot->clear();
    ui->label_facial_shot->setPixmap(QPixmap(":/imgs/face.png"));
}

//修改信息按钮
void ServerWindow::on_btn_update_clicked()
{
    QString pwd = ui->lineEdit_pwd->text();
    QString name = ui->lineEdit_name->text();
    QString id = ui->lineEdit_id->text();
    QString tel = ui->lineEdit_tel->text();

    QString gender = ui->comboBox_gender->currentText();
    QString age = ui->lineEdit_age->text();
    QDate birthday =  ui->dateEdit_birthday->date();

    this->pwd = pwd;
    this->name = name;
    this->id = id;
    this->tel = tel;
    this->gender = gender;
    this->age = age;
    this->birthday = birthday;

    //打开完成设置和取消设置按钮
    ui->btn_finish_update->setDisabled(false);
    ui->btn_cancel_update->setDisabled(false);

    //将输入框设置为可编辑
    ui->lineEdit_pwd->setReadOnly(false);
    ui->lineEdit_name->setReadOnly(false);
    ui->lineEdit_age->setReadOnly(false);
    ui->lineEdit_id->setReadOnly(false);
    ui->lineEdit_tel->setReadOnly(false);

    ui->comboBox_gender->setDisabled(false);
    ui->dateEdit_birthday->setDisabled(false);
}

//修改头像按钮
void ServerWindow::on_btn_update_profile_clicked()
{
    //打开保存头像和恢复默认按钮
    ui->btn_save_profile->setDisabled(false);
    ui->btn_recover_profile->setDisabled(false);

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
            //存入新头像
            newprofile = fileName;
            ui->label_profile->setPixmap(pix);
        }
        else
        {
            QMessageBox::warning(this, "提示", "无法加载该图片！");
        }
    }
}

//恢复默认按钮
void ServerWindow::on_btn_recover_profile_clicked()
{
    //设置为登录时保存的头像
    ui->label_profile->setPixmap(QPixmap(profile));

    ui->btn_recover_profile->setDisabled(true);
    ui->btn_save_profile->setDisabled(true);
}

//保存头像按钮
void ServerWindow::on_btn_save_profile_clicked()
{
    if(QMessageBox::question(this, "提示", "是否确定更换头像？") == QMessageBox::Yes)
    {
        db.changeProfile(user, newprofile);

        //禁用恢复和保存按钮
        ui->btn_recover_profile->setDisabled(true);
        ui->btn_save_profile->setDisabled(true);
    }
}

//保存修改信息
void ServerWindow::on_btn_finish_update_clicked()
{
    QString pwd = ui->lineEdit_pwd->text();
    QString name = ui->lineEdit_name->text();
    QString id = ui->lineEdit_id->text();
    QString tel = ui->lineEdit_tel->text();

    QString gender = ui->comboBox_gender->currentText();
    QString age = ui->lineEdit_age->text();
    QDate birthday =  ui->dateEdit_birthday->date();

    if(pwd.isEmpty())
    {
        QMessageBox::warning(this, "警告", "密码不能为空！");
        return;
    }
    if(name.isEmpty())
    {
        QMessageBox::warning(this, "警告", "姓名不能为空！");
        return;
    }
    if(id.isEmpty())
    {
        QMessageBox::warning(this, "警告", "身份证不能为空！");
        return;
    }
    if(tel.isEmpty())
    {
        QMessageBox::warning(this, "警告", "电话号码不能为空！");
        return;
    }

    if(pwd.length() < 6)
    {
        QMessageBox::warning(this, "警告", "密码不能小于6位！");
        ui->lineEdit_pwd->clear();
        ui->lineEdit_pwd->setFocus();
        return;
    }
    if(id.length() != 18)
    {
        QMessageBox::warning(this, "警告", "身份证格式错误！");
        ui->lineEdit_id->setFocus();
        return;
    }
    if(tel.length() != 11)
    {
        QMessageBox::warning(this, "提示", "手机号输入有误！");
        ui->lineEdit_tel->setFocus();
        return;
    }

    if(age.isEmpty())
    {
        if(QMessageBox::question(this, "提示", "年龄或生日未设置，是否继续完成设置") == QMessageBox::Yes)
        {
            db.change_t_employee(user, pwd, name, id, tel);
            QMessageBox::information(this, "提示", "修改成功！");
        }
        else
        {
            ui->lineEdit_age->setFocus();
            return;
        }
    }
    else
    {
        db.change_t_employee(user, pwd, name, id, tel);
        db.change_t_info(user, gender, age, birthday);
        QMessageBox::information(this, "提示", "修改成功！");
    }

    ui->btn_finish_update->setDisabled(true);
    ui->btn_cancel_update->setDisabled(true);

    ui->lineEdit_pwd->setReadOnly(true);
    ui->lineEdit_name->setReadOnly(true);
    ui->lineEdit_age->setReadOnly(true);
    ui->lineEdit_id->setReadOnly(true);
    ui->lineEdit_tel->setReadOnly(true);

    ui->comboBox_gender->setDisabled(true);
    ui->dateEdit_birthday->setDisabled(true);
}

//取消修改信息，恢复默认
void ServerWindow::on_btn_cancel_update_clicked()
{
    if(QMessageBox::question(this, "提示", "是否恢复默认？") == QMessageBox::Yes)
    {
        ui->lineEdit_pwd->setText(pwd);
        ui->lineEdit_name->setText(name);
        ui->lineEdit_id->setText(id);
        ui->lineEdit_tel->setText(tel);

        ui->comboBox_gender->setCurrentText(gender);
        ui->lineEdit_age->setText(age);
        ui->dateEdit_birthday->setDate(birthday);

        ui->btn_finish_update->setDisabled(true);
        ui->btn_cancel_update->setDisabled(true);

        ui->lineEdit_pwd->setReadOnly(true);
        ui->lineEdit_name->setReadOnly(true);
        ui->lineEdit_age->setReadOnly(true);
        ui->lineEdit_id->setReadOnly(true);
        ui->lineEdit_tel->setReadOnly(true);

        ui->comboBox_gender->setDisabled(true);
        ui->dateEdit_birthday->setDisabled(true);
    }


}

//设置生日同步年龄
void ServerWindow::on_dateEdit_birthday_dateChanged(const QDate &date)
{
    QDate today = QDate::currentDate();
    int age = today.year() - date.year();

    // 如果今年还没过生日，减 1 岁
    if (today.month() < date.month() || (today.month() == date.month() && today.day() < date.day()))
    {
        age--;
    }

    // 把年龄显示到 lineEdit_age
    ui->lineEdit_age->setText(QString::number(age));
}

//设置年龄同步生日
void ServerWindow::on_lineEdit_age_textChanged(const QString &arg1)
{
    bool ok;
    int age = arg1.toInt(&ok);
    if (!ok || age <= 0)   // 非数字或非法年龄
    {
        // QMessageBox::warning(this, "警告", "请输入合法的年龄！");
        ui->lineEdit_age->clear();
        ui->lineEdit_age->setFocus();
        return;
    }

    QDate today = QDate::currentDate();
    int birthYear = today.year() - age;

    // 默认用今天的月日
    QDate birthday(birthYear, today.month(), today.day());

    // 如果生日不存在（比如2月29日，非闰年），用当年最后一天兜底
    if (!birthday.isValid())
    {
        birthday = QDate(birthYear, 2, 28);
    }

    ui->dateEdit_birthday->setDate(birthday);
}

//入职设置按钮
void ServerWindow::on_btn_set_career_clicked()
{
    ui->comboBox_department->setDisabled(false);
    ui->comboBox_position->setDisabled(false);
    ui->dateEdit_join_date->setDisabled(false);
    ui->lineEdit_salary->setReadOnly(false);

    ui->btn_set_career_finish->setDisabled(false);
}

//部门下拉框
void ServerWindow::on_comboBox_department_currentIndexChanged(int index)
{
    ui->comboBox_position->clear();
    ui->comboBox_position->addItems(position[index]);
}

//职位下拉框
void ServerWindow::on_comboBox_position_currentIndexChanged(int index)
{
    int salary = 3000 + 1000 * index;
    ui->lineEdit_salary->setText(QString::number(salary));
}

//入职设置保存按钮
void ServerWindow::on_btn_set_career_finish_clicked()
{
    QString department = ui->comboBox_department->currentText();
    QString position = ui->comboBox_position->currentText();
    QString salary = ui->lineEdit_salary->text();
    QDate join_date = ui->dateEdit_join_date->date();

    if(QMessageBox::question(this, "提示", "是否完成职位设置？") == QMessageBox::Yes)
    {

        db.change_t_info_career(user, department, position, salary, join_date);
        ui->label_career_state->setPixmap(QPixmap(":/imgs/check.png"));
        ui->label_is_in->setText("已入职");
        QMessageBox::information(this, "提示", "入职成功！");
    }

    ui->btn_set_career_finish->setDisabled(true);

    ui->comboBox_department->setDisabled(true);
    ui->comboBox_position->setDisabled(true);
    ui->dateEdit_join_date->setDisabled(true);
    ui->lineEdit_salary->setReadOnly(true);
}

//查询员工
void ServerWindow::on_btn_search_employee_clicked()
{
    QString keyword = ui->lineEdit_serch_employee->text().trimmed();

    // 如果搜索框为空，提示用户
    if(keyword.isEmpty())
    {
        QMessageBox::warning(this, "提示", "请输入搜索关键词！");
        return;
    }

    // 清空之前的搜索结果
    tableView_employee_model->clear();

    // 重新设置表头
    QStringList headers;
    headers << "账户" << "姓名" << "性别" << "年龄" << "入职时间" << "部门" << "职位" << "手机号"<< "Face ID";
    tableView_employee_model->setHorizontalHeaderLabels(headers);

    ui->tableView_employee->resizeColumnsToContents();
    // 执行搜索
    QList<QMap<QString, QString>> employees = db.searchEmployees(keyword);

    if(employees.isEmpty())
    {
        QMessageBox::information(this, "提示", "未找到匹配的员工信息！");
        return;
    }

    // 将搜索结果显示到表格中
    for(int i = 0; i < employees.size(); i++)
    {
        const QMap<QString, QString> &emp = employees.at(i);

        tableView_employee_model->setItem(i, 0, new QStandardItem(emp["user"]));
        tableView_employee_model->setItem(i, 1, new QStandardItem(emp["name"]));
        tableView_employee_model->setItem(i, 2, new QStandardItem(emp["gender"]));
        tableView_employee_model->setItem(i, 3, new QStandardItem(emp["age"]));
        tableView_employee_model->setItem(i, 4, new QStandardItem(emp["join_date"]));
        tableView_employee_model->setItem(i, 5, new QStandardItem(emp["department"]));
        tableView_employee_model->setItem(i, 6, new QStandardItem(emp["position"]));
        tableView_employee_model->setItem(i, 7, new QStandardItem(emp["tel"]));
        tableView_employee_model->setItem(i, 8, new QStandardItem(emp["face_id"]));
    }

    //显示搜索结果数量
    ui->label_count_employees->setText(QString("找到 %1 条员工记录").arg(employees.size()));
}


void ServerWindow::on_btn_search_anttendance_clicked()
{
    QString keyword = ui->lineEdit_serch_attendance->text().trimmed();
    // 如果搜索框为空，提示用户
    if(keyword.isEmpty())
    {
        QMessageBox::warning(this, "提示", "请输入搜索关键词！");
        return;
    }
    // 清空之前的搜索结果
    tableView_model->clear();
    // 重新设置表头
    QStringList headers;
    headers << "账户" << "姓名" << "部门" << "职位" << "手机号" << "累计打卡次数";
    tableView_model->setHorizontalHeaderLabels(headers);

    QStringList list = db.searchAttendance(keyword);
    if(list.isEmpty())
    {
        QMessageBox::information(this, "提示", "未找到匹配的员工考勤信息！");
        return;
    }
    //搜索考勤记录
    for (int i = 0; i < list.size(); i++)
    {
        QString line = list.at(i);
        QStringList fields = line.split(","); // 按逗号分割

        for (int j = 0; j < fields.size(); j++)
        {
            tableView_model->setItem(i, j, new QStandardItem(fields.at(j)));
        }
    }
}


void ServerWindow::on_btn_get_shot_clicked()
{
    // 获取当前帧
    cv::Mat current_frame;
    if(!capture.read(current_frame))
    {
        QMessageBox::warning(this, "警告", "无法读取摄像头画面，请检查摄像头！");
        return;
    }

    if(current_frame.empty())
    {
        QMessageBox::warning(this, "警告", "摄像头画面为空！");
        return;
    }

    qDebug() << "开始人脸注册，图像大小：" << current_frame.cols << "x" << current_frame.rows;

    // 直接使用当前帧进行人脸注册
    int64_t face_id = face_object.faceRegister(current_frame);

    if(face_id == -1)
    {
        QMessageBox::warning(this, "警告", "录入人脸数据失败，请重新拍照！\n可能原因：\n1. 图像中没有检测到人脸\n2. 人脸不够清晰\n3. 光线不足");
        return;
    }

    qDebug() << "人脸注册成功，face_id：" << face_id;

    // 人脸注册成功，保存到数据库
    if(!db.setFaceID(user, face_id))
    {
        QMessageBox::warning(this, "警告", "员工信息更新失败，请检查数据是否正确，或联系管理员！");
        return;
    }

    // 创建用户图像目录（如果不存在）
    QDir dir;
    if(!dir.exists("face"))
    {
        dir.mkdir("face");
    }

    // 保存用户照片
    QString img_path = QString("face/%1.jpg").arg(user);
    if(cv::imwrite(img_path.toStdString(), current_frame))
    {
        qDebug() << "用户照片保存成功：" << img_path;
    }
    else
    {
        qDebug() << "用户照片保存失败：" << img_path;
    }

    // 更新界面状态
    ui->label_is_face->setText("已录入");
    ui->label_face_state->setPixmap(QPixmap(":/imgs/check.png"));

    QMessageBox::information(this, "成功", "员工信息录入成功！");
    on_btn_turn_off_camera_clicked();
}


void ServerWindow::on_btn_show_all_employees_clicked()
{
    // 清空之前的搜索结果
    tableView_employee_model->clear();

    // 重新设置表头
    QStringList headers;
    headers << "账户" << "姓名" << "性别" << "年龄" << "入职时间" << "部门" << "职位" << "手机号"<< "Face ID";
    tableView_employee_model->setHorizontalHeaderLabels(headers);

    //显示所有员工
    QStringList employees = db.getAllUserInfo();

    for(int i = 0; i < employees.size(); i++)
    {
        QStringList fields = employees.at(i).split(",");

        for(int j = 0; j < fields.size(); j++)
        {
            tableView_employee_model->setItem(i, j, new QStandardItem(fields.at(j)));
        }
    }
}


void ServerWindow::on_btn_attendance_all_clicked()
{
    // 清空之前的搜索结果
    tableView_model->clear();
    // 重新设置表头
    QStringList headers;
    headers << "编号" << "账户" << "姓名" << "部门" << "职位" << "打卡时间";
    tableView_model->setHorizontalHeaderLabels(headers);
    ui->tableView_attendance->setColumnWidth(0, 60);
    // ui->tableView_attendance->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    QStringList list = db.getAllAttendanceInfo();
    //搜索考勤记录
    for (int i = 0; i < list.size(); i++)
    {
        QString line = list.at(i);
        QStringList fields = line.split(","); // 按逗号分割

        for (int j = 0; j < fields.size(); j++)
        {
            tableView_model->setItem(i, j, new QStandardItem(fields.at(j)));
        }
    }

}


void ServerWindow::on_btn_attendance_by_time_clicked()
{
    QDate date = ui->dateEdit_attendance->date();
    // 清空之前的搜索结果
    tableView_model->clear();
    // 重新设置表头
    QStringList headers;
    headers << "账户" << "姓名" << "部门" << "职位" << "手机号" << "累计打卡次数";
    tableView_model->setHorizontalHeaderLabels(headers);

    QStringList list = db.getAttendanceByDate(date);
    if(list.isEmpty())
    {
        QMessageBox::information(this, "提示", "未找到匹配的员工考勤信息！");
        return;
    }
    //搜索考勤记录
    for (int i = 0; i < list.size(); i++)
    {
        QString line = list.at(i);
        QStringList fields = line.split(","); // 按逗号分割

        for (int j = 0; j < fields.size(); j++)
        {
            tableView_model->setItem(i, j, new QStandardItem(fields.at(j)));
        }
    }
}

