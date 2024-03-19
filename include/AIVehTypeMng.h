#pragma once
#include "AIVehType_HttpServer.h"
#include "Datadef.h"
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPServer.h>
#include <list>
#include <string>

using namespace std;
using Poco::Net::HTTPServer;

#define PLATE 1
#define GUID 2

// 上传信息
typedef struct RESPONSE_INFO {
    string deviceId;      // deviceId   String  厂家编号
    string checkTime;     // checkTime  String  检测时间
    string vehPlate;      // vehPlate	String	车牌号
    string vehPlateColor; // vehPlateColor String 车牌颜色
    string vehType;       // vehType	String	车型
    string vehicleLengthMeter;  //vehicleLengthMeter    String 车长cm
    string vehicleWidthMeter;   //vehicleWidthMeter     String 车宽cm
    string vehicleHeightMeter;  //vehicleHeightMeter    String 车高cm
    string vehSize;       // vehSize    String  车辆尺寸
    string vehColor;      // vehColor   String  车辆颜色
    string axleCount;     // axleCount  String  轴数
    string guid;          // guid       String  车型识别设备车辆信息标识
    string platePic;      // platePic	String	车牌图片信息
    string headPic;       // headPic	String	车头图片信息
    string tailPic;       // tailPic	String	车尾图片信息
    string wholePic;      // wholePic	String	车身图像信息
    string vehVideo;      // vehVideo	String	五秒短视频信息

    time_t nDelTime;

    RESPONSE_INFO() = default; // 默认构造函数

    // 自定义拷贝构造函数
    RESPONSE_INFO(const RESPONSE_INFO &other)
    {
        // 使用拷贝构造函数逐个复制成员变量
        deviceId = other.deviceId;
        checkTime = other.checkTime;
        vehPlate = other.vehPlate;
        vehPlateColor = other.vehPlateColor;
        vehType = other.vehType;
        vehicleLengthMeter = other.vehicleLengthMeter;
        vehicleWidthMeter = other.vehicleWidthMeter;
        vehicleHeightMeter = other.vehicleHeightMeter;
        vehSize = other.vehSize;
        vehColor = other.vehColor;      
        axleCount = other.axleCount;     
        guid = other.guid;
        platePic = other.platePic;
        headPic = other.headPic;
        tailPic = other.tailPic;
        wholePic = other.wholePic;
        vehVideo = other.vehVideo;
    }

    RESPONSE_INFO &operator=(const RESPONSE_INFO &other)
    {
        if (this != &other) { // 检查是否为自我赋值
            deviceId = other.deviceId;
            checkTime = other.checkTime;
            vehPlate = other.vehPlate;
            vehPlateColor = other.vehPlateColor;
            vehType = other.vehType;
            vehicleLengthMeter = other.vehicleLengthMeter;
            vehicleWidthMeter = other.vehicleWidthMeter;
            vehicleHeightMeter = other.vehicleHeightMeter;
            vehSize = other.vehSize;
            vehColor = other.vehColor;      
            axleCount = other.axleCount;     
            guid = other.guid;
            platePic = other.platePic;
            headPic = other.headPic;
            tailPic = other.tailPic;
            wholePic = other.wholePic;
            vehVideo = other.vehVideo;
            return *this;
        }

        return *this;
    }

    void clearData()
    {
        *this = RESPONSE_INFO(); // 创建一个新实例并赋值给当前实例
    }

} Response_Info;

typedef struct
{
    time_t nDelTime;         // 删除时间
    Response_Info stVehInfo; // 车型信息
} SVehDel;

// AIVehTypeMng类，用于管理AIVehTypeMng实例
class AIVehTypeMng
{
public:
    // AIVehTypeMng(const AIVehTypeMng&) = delete;
    // AIVehTypeMng& operator=(const AIVehTypeMng&) = delete;
    static AIVehTypeMng &Instance()
    {
        static AIVehTypeMng instance;
        return instance;
    }

    // 初始化AIVehTypeMng实例
    int Init();

    // 处理接收的tcp数据
    static void DealRecvTcpDataThread();

    // 启动http服务器
    int StartHttpServer();

    // 停止http服务器
    void StopHttpServer();

    // 设置摄像头IP地址
    void SetCameraIP(std::string sCameraIP);

    // 获取设备号
    int GetDeviceNo();

    // 设置回调函数
    void SetCallBack(pAIVTCb AIVTCb);

    // 上传结果(从队列获取车辆信息)
    Response_Info UploadResult(string param, int method);

    //获取队列头部的车辆信息
    Response_Info getHeadVehicleInfo();

    // 获取所有车型信息
    Poco::JSON::Array getAllVehicleInfo();

    // 获取状态
    int GetState();

    // 将注册结果放入队列
    void PushRegResult(Response_Info stVehInfo);

    // // 调用回调函数
    // void InvokeCallBack(Response_Info *pVehicleInfo);

    // 清除超时列表
    void ClearTimeoutList();

private:
    AIVehTypeMng();
    ~AIVehTypeMng();

    // 读取ini配置文件
    void readIniCfg();
    // 根据车牌号获取车型信息
    Response_Info getVehicleInfoFromPlate(string strPlateNo, int method);
    // 根据车牌号获取车型信息
    Response_Info getVehicleInfoFromDelList(string strPlateNo, int method);
    // 求两个字符串的最大公共子串
    int findMaxCommonStr(string s1, string s2);
    // 求两个字符串的最大公共子串，考虑字符串长度
    int findMaxCommonStrInBit(string s1, string s2);

private:
    int m_nServerPort;
    int m_nDeviceNo;
    HTTPServer *m_pHTTPServer;
    std::string m_sCameraIP;

    pAIVTCb m_pAIVTCb;
    int m_nStatus;

    list<Response_Info> m_queRegResult;
    list<SVehDel> m_queRegResultDel;

    int m_nMatchCount;

public:
    bool m_bExit;
};

// ResponseVehType类，用于管理ResponseVehType实例
class ResponseVehType
{
public:
    // ResponseVehType(const ResponseVehType&) = delete;
    // ResponseVehType& operator=(const ResponseVehType&) = delete;
    static ResponseVehType &Response()
    {
        static ResponseVehType response;
        return response;
    }

    // 初始化ResponseVehType实例
    int Init();

    // 处理接收的tcp数据
    static void DealRecvTcpDataThread();

    // 启动http服务器
    void StartHttpServer();

    // 停止http服务器
    void StopHttpServer();

private:
    ResponseVehType();
    ~ResponseVehType();

    // 读取ini配置文件
    void readIniCfg();

private:
    int m_nResponsePort;
    HTTPServer *m_pHTTPServer;

public:
    bool m_bExit;
};
