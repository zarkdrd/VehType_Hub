#include "AIVehType_Interface.h"
#include "AIVehTypeMng.h"
#include "Log_Message.h"
#include "Device_Init.h"
#include "Poco/Util/IniFileConfiguration.h"
#include <Poco/Util/ServerApplication.h>
#include <string>

using namespace std;
using namespace Poco::Net;
using namespace Poco::Util;

std::string g_IniFileName = "./Config.ini";

bool D_CALLTYPE AIVT_Init()
{
    //LOG_INIT("AIVTLog");
    AIVehTypeMng::Instance().Init();

    return true;
}

int D_CALLTYPE AIVT_Connect()
{
    // AIVehTypeMng::Instance().SetCameraIP(lpszIP);
    AIVehTypeMng::Instance().StartHttpServer();
    return AIVehTypeMng::Instance().GetDeviceNo();
}

int D_CALLTYPE AIVT_DisConnect(int nCroNO)
{
    AIVehTypeMng::Instance().StopHttpServer();
    return 0;
}

int D_CALLTYPE AIVT_GetState(int nCroNO)
{
    return AIVehTypeMng::Instance().GetState();
}

class MyServerApp : public ServerApplication
{
public:
    MyServerApp()
    {
        AIVT_Init();                      // HTTP初始化
        DeviceNo = AIVT_Connect();        // 连接摄像头
    }

    ~MyServerApp()
    {
        AIVT_DisConnect(DeviceNo);             // 断开连接
        log_message(INFO,"RECEIVE HTTP SERVER CLOSE"); // 关闭日志
    }

    void WaitForQuit()
    {
        waitForTerminationRequest();
    }

private:
    int DeviceNo;
};

void *http_server(void *arg)
{
    MyServerApp app;
    app.WaitForQuit();

    return NULL;
}
