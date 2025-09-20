#ifndef FACEOBJECT_H
#define FACEOBJECT_H

#include <QObject>
#include <opencv.hpp>
#include <FaceEngine.h>

class FaceObject : public QObject
{
    Q_OBJECT
public:
    explicit FaceObject(QObject *parent = nullptr);
    ~FaceObject();
    void init();    //初始化人脸模型

public slots:
    //注册人脸(返回人脸id)
    int64_t faceRegister(cv::Mat& face_img);
    //查询人脸(返回匹配到的人脸id)
    int64_t faceQuery(cv::Mat& face_img);

signals:
    int64_t sendFaceID(int64_t);    //检测完人脸，通知服务器发送结果给客户端

private:
    seeta::FaceEngine *face_engine; //人脸引擎对象指针
};

#endif // FACEOBJECT_H
