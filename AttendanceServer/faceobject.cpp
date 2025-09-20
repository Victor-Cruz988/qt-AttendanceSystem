#include "faceobject.h"
#include <QDebug>

FaceObject::FaceObject(QObject *parent): QObject{parent}
{
    init();
}

FaceObject::~FaceObject()
{
    delete face_engine;
}

void FaceObject::init()
{
    seeta::ModelSetting FD_model("D:/environment/SeetaFace/bin/model/fd_2_00.dat");
    seeta::ModelSetting PD_model("D:/environment/SeetaFace/bin/model/pd_2_00_pts5.dat");    //人脸特征模型
    seeta::ModelSetting FR_model("D:/environment/SeetaFace/bin/model/fr_2_10.dat");    //人脸识别模型
    face_engine = new seeta::FaceEngine(FD_model,PD_model,FR_model);
    //加载已有的数据库数据
    face_engine->Load("face.db");
}

int64_t FaceObject::faceRegister(cv::Mat &face_img)
{
    //将opencv中的Mat数据转换为seeta中的图像数据
    SeetaImageData seeta_img;
    seeta_img.data = face_img.data; //图像数据
    seeta_img.width = face_img.cols;    //图像宽度
    seeta_img.height = face_img.rows;   //图像高度
    seeta_img.channels = face_img.channels();   //颜色通道数
    //注册人脸，如果成功，返回这个人脸注册后的id，否则返回-1
    int64_t face_id = face_engine->Register(seeta_img);
    if(face_id >= 0)
    {
        //将人脸数据保存到人脸数据库中去
        face_engine->Save("face.db");
    }
    return face_id;
}

int64_t FaceObject::faceQuery(cv::Mat &face_img)
{
    // qDebug() << "接收到图像尺寸：" << face_img.cols << "x" << face_img.rows<< "，通道数：" << face_img.channels();
    //将opencv中的Mat数据转换为seeta中的图像数据
    SeetaImageData seeta_img;
    seeta_img.data = face_img.data; //图像数据
    seeta_img.width = face_img.cols;    //图像宽度
    seeta_img.height = face_img.rows;   //图像高度
    seeta_img.channels = face_img.channels();   //颜色通道数
    //查询人脸，如果查询到了，返回这个人脸所对应的人脸id，否则返回-1
    float similarity = 0;   //人脸匹配度(相似度)
    int64_t face_id = face_engine->Query(seeta_img,&similarity);
    //判断匹配度是否大于百分之80，如果大于百分之80，则判定为匹配成功
    if(similarity < 0.8)
    {
        face_id = -1;
    }
    //通知服务器发送数据给客户端
    emit sendFaceID(face_id);
    return face_id;
}


