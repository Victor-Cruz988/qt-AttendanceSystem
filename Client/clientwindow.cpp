#include "clientwindow.h"
#include "ui_clientwindow.h"
#include <QDebug>
#include <QMessageBox>
#include <QDate>
#include <QString>
#include <QJsonObject>
#include <QJsonDocument>

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent), ui(new Ui::MainWindow),recognition_finished(false)
{
    ui->setupUi(this);

    ui->label_cap->setScaledContents(true);
    ui->label_cap->setPixmap(QPixmap(":/icon/face.png"));

    ui->label_date->setText(QDate::currentDate().toString("yyyy-MM-dd ")
                            + QLocale(QLocale::Chinese).toString(QDate::currentDate(), "dddd"));
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this,
            [this](){ui->label_time->setText(QTime::currentTime().toString("hh:mm:ss"));});
    // 启动定时器，每秒更新一次
    timer->start(1000);
    // 立即显示当前时间（避免第一秒的延迟）
    ui->label_time->setText(QTime::currentTime().toString("hh:mm:ss"));

    // 创建识别超时定时器
    recognition_timeout_timer = new QTimer(this);
    recognition_timeout_timer->setSingleShot(true);  // 单次触发
    connect(recognition_timeout_timer, &QTimer::timeout, this,[this]()
            {
                qDebug() << "识别超时，重置识别状态";
                recognition_finished = true;
                can_send_frame = true;
            });

    if(!init())
    {
        qDebug() << "init error!";
        exit(-1);
    }

}

MainWindow::~MainWindow()
{
    if (cap.isOpened())
        cap.release();
    if(face_send_timer)
        face_send_timer->stop();
    if(recognition_timeout_timer)
        recognition_timeout_timer->stop();
    delete ui;
}

bool MainWindow::init()
{
    if(!cap.open(0))
    {
        QMessageBox::critical(this, "错误", "摄像头初始化错误！");
        return false;
    }
    startTimer(33);

    can_send_frame = true;
    last_face_id = -1;

    // 创建控制发送频率的定时器（每2秒最多发送一次）
    face_send_timer = new QTimer(this);
    face_send_timer->setSingleShot(true);  // 单次触发
    connect(face_send_timer, &QTimer::timeout, this, [this](){can_send_frame = true;});

    cascade.load("D:/environment/opencv452/etc/haarcascades/haarcascade_frontalface_alt2.xml");
    //设置定时器的超时时间(每3秒钟连接一次服务器)
    timer_connect_to_server.setInterval(3000);
    //连接信号与槽：当定时器定时器的定时时间到了，就连接服务器
    connect(&timer_connect_to_server, SIGNAL(timeout()), this, SLOT(slotConnectToServer()));
    //当客户端和服务器断开连接，套接字就会发出 disconnected() 的信号
    connect(&socket, SIGNAL(disconnected()), this, SLOT(slotDisconnected()));
    //当客户端成功连接到服务器，套接字就会发出 connected() 的信号
    connect(&socket, SIGNAL(connected()), this, SLOT(slotConnected()));
    //当服务器发送了数据过来的时候，套接字会发出 readyRead() 的信号
    connect(&socket, SIGNAL(readyRead()), this, SLOT(slotSocketReadyRead()));
    //如果客户端没有连上服务器，就启动定时器连接服务器
    if(socket.state() != QAbstractSocket::ConnectedState)
    {
        slotConnectToServer();
        timer_connect_to_server.start();
    }
    //隐藏识别结果状态图标
    ui->label_ckeck_icon->hide();
    return true;
}

void MainWindow::timerEvent(QTimerEvent *e)
{
    (void)e;

    cv::Mat frame;
    if(!cap.isOpened())
    {
        qDebug() << "摄像头未打开！";
        return;
    }
    if(!cap.read(frame))
    {
        qDebug() << "画面读取失败！";
        return;
    }
    if (frame.empty())
    {
        qDebug() << "未读取到画面！";
        return;
    }

    cv::Mat frame_gray;
    cv::cvtColor(frame, frame_gray, cv::COLOR_BGR2GRAY);
    std::vector<cv::Rect> faces;    //用来保存图像中所有人脸位置信息的矩形容器
    cascade.detectMultiScale(frame_gray,faces);

    //识别到了人脸，标记每个人脸的位置，遍历容器
    for(unsigned int i = 0; i < faces.size(); i++)
    {
        //获取一个人脸的矩形区域
        cv::Rect rect = faces.at(i);
        //画矩形
        cv::rectangle(frame,rect,cv::Scalar(255,205,96), 3);
    }

    //将含有人脸数据的画面发送给服务器
    //如果服务器处理完了前面发送的数据，发送新的数据
    if(recognition_finished and can_send_frame)
    {
        //发送画面给服务器
        //将opencv::mat转换为Qt::QByteArray
        std::vector<uchar> buf;
        cv::imencode(".jpg",frame_gray,buf);
        //将图像数据转换为二进制数据
        QByteArray byte_data((const char*)buf.data(),buf.size());
        //计算数据包大小
        quint64 data_size = byte_data.size();
        QByteArray send_data;   //用来保存最终发送的数据

        //构建一个数据流对象(方便添加数据头等信息 -> 打包数据)，并绑定到字节数据对象
        QDataStream data_stream(&send_data, QIODevice::WriteOnly);
        //考虑服务器版本兼容性的问题，在打包数据的时候，指定Qt版本
        data_stream.setVersion(QDataStream::Qt_6_9);
        //打包数据
        data_stream << data_size << byte_data;
        //发送数据
        socket.write(send_data);
        qDebug() << "send frame to server!";
        // 设置发送状态
        recognition_finished = false;
        can_send_frame = false;

        // 启动识别超时定时器（8秒超时）
        recognition_timeout_timer->start(8000);

        // 启动定时器，1秒后才能再次发送
        face_send_timer->start(1000);  // 1秒间隔
    }



    // 左右镜像
    cv::flip(frame, frame, 1);

    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

    QImage img(frame.data,frame.cols, frame.rows,frame.step,QImage::Format_RGB888);

    ui->label_cap->setPixmap(QPixmap::fromImage(img).scaled(ui->label_cap->size(),
                            Qt::KeepAspectRatio,Qt::SmoothTransformation));
}

void MainWindow::slotConnectToServer()
{
    socket.connectToHost("127.0.0.1", 45678);
    ui->label_state->setText("正在连接至服务器...");
    qDebug() << "ConnectToServer";
}

void MainWindow::slotDisconnected()
{
    ui->label_state->setText("尝试重连中...");

    // 停止超时定时器
    if(recognition_timeout_timer && recognition_timeout_timer->isActive())
    {
        recognition_timeout_timer->stop();
    }

    // 重置所有状态
    recognition_finished = false;
    can_send_frame = false;

    if(face_send_timer && face_send_timer->isActive())
        face_send_timer->stop();

    if(!timer_connect_to_server.isActive())
    {
        timer_connect_to_server.start();
    }

    qDebug() << "Disconnected - 开始重连";
}

void MainWindow::slotConnected()
{
    //与服务器连接成功，修改界面上的提示文本
    ui->label_state->setText("成功连接到服务器");
    //停止定时器
    timer_connect_to_server.stop();
     // 重置状态
    recognition_finished = true;  // 允许发送数据
    can_send_frame = true;
    last_face_id = -1;

    qDebug() << "Connected";
}

void MainWindow::slotSocketReadyRead()
{
    // 停止超时定时器
    if(recognition_timeout_timer->isActive())
    {
        recognition_timeout_timer->stop();
    }

    QByteArray rest = socket.readLine();
    QString message = QString::fromUtf8(rest);

    // 检查是否为连接确认信息
    if(message == "READY")
    {
        qDebug() << "Received connection confirmation from server";
        recognition_finished = true;
        return;
    }
    // 解析JSON数据
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(rest, &err);
    if(err.error != QJsonParseError::NoError)
    {
        qDebug() << "Json数据解析错误：" << err.errorString();
        qDebug() << QString(rest);
        // 即使解析失败也要重置状态
        recognition_finished = true;
        can_send_frame = true;
        return;
    }

    QJsonObject json_obj = doc.object();
    QString user_id = json_obj.value("user_id").toString();

    if(user_id == "-2")
    {
        // 没有检测到人脸
        qDebug() << "没有检测到人脸,清空显示";
        ui->label_check_text->clear();
        ui->label_ckeck_icon->hide();
        ui->label_user->setText("---");
        ui->label_name->setText("---");
        ui->label_department->setText("---");
        ui->label_position->setText("---");

        // 重置识别状态
        recognition_finished = true;
        // 没有人脸时，1秒后可以重新尝试
        face_send_timer->start(1000);
    }
    else if(user_id == "-1")
    {
        // 识别失败
        ui->label_check_text->setText("识别失败");
        ui->label_ckeck_icon->setStyleSheet("border-image: url(:/icon/cross.png);");
        ui->label_ckeck_icon->show();
        last_face_id = -1;

        //重置识别状态
        recognition_finished = true;

        // 识别失败时，2秒后可以重新尝试
        face_send_timer->start(2000);
    }
    else
    {
        // 识别成功
        int64_t current_face_id = user_id.toLongLong();

        //识别成功，显示员工信息
        ui->label_user->setText(user_id);
        ui->label_name->setText(json_obj.value("name").toString());
        ui->label_department->setText(json_obj.value("department").toString());
        ui->label_position->setText(json_obj.value("position").toString());

        ui->label_check_text->setText("打卡成功");
        ui->label_ckeck_icon->setStyleSheet("border-image: url(:/icon/check.png);");
        ui->label_ckeck_icon->show();

        //重置识别状态
        recognition_finished = true;

        // 如果是同一个人，延长显示时间
        if(current_face_id == last_face_id)
        {
            qDebug() << "同一用户，延长显示时间";
            face_send_timer->start(5000);  // 5秒后才能重新识别
        }
        else
        {
            qDebug() << " 新用户，正常间隔";
            face_send_timer->start(3000);  // 3秒后可以重新识别
        }

        last_face_id = current_face_id;
        last_recognition_time = QTime::currentTime();
    }


}
