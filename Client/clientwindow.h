#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QMainWindow>
#include <opencv.hpp>
#include <QTcpSocket>
#include <QTimer>
#include <QTime>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    bool init();
    void timerEvent(QTimerEvent *e);

private slots:
    void slotConnectToServer();
    void slotDisconnected();
    void slotConnected();
    void slotSocketReadyRead();

private:
    Ui::MainWindow *ui;
    cv::VideoCapture cap;
    cv::CascadeClassifier cascade;  //级联分类器对象

    QTcpSocket socket;  //网络套接字对象
    QTimer *timer;      //主界面时钟
    QTimer timer_connect_to_server;       //定时器对象，用来定时连接服务器
    bool recognition_finished;  //用来记录服务器的数据是否处理完成了

private:
    QTimer *face_send_timer;      // 控制人脸发送频率的定时器
    bool can_send_frame;          // 是否可以发送帧
    int64_t last_face_id;         // 上次识别的人脸ID
    QTime last_recognition_time;  // 上次识别成功的时间
    QTimer *recognition_timeout_timer;  // 识别超时定时器


};
#endif // CLIENTWINDOW_H
