/*************************************************************************
    > File Name: src/Fee_Monitor.c
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-06-05
 ************************************************************************/

#include "Device_Init.h"
#include "Log_Message.h"
#include "Config.h"
using inifile::IniFile;
IniFile g_config("Config.ini");

// 读取串口文件路径
string SerialPath(void)
{
    string SerialPath;
    try{
        SerialPath = g_config.GetStringValue("SERIAL","SerialPath","/dev/ttyS3");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return NULL;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return NULL;
    }
    log_message(INFO,"读取到配置文件信息，[SERIAL.SerialPath]:%s",SerialPath.c_str());
    
    return SerialPath.c_str();
}

// 读取车型设备上传模式
int UploadMode()
{
    int UploadMode;
    try{
        UploadMode = g_config.GetIntValue("MODE","UploadMode",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[MODE.UploadMode]:%d",UploadMode);

    return UploadMode;
}

// 读取心跳开关
int HeatSwitch(void)
{
    int HeatSwitch;
    try{
        HeatSwitch = g_config.GetIntValue("MODE","HeatSwitch",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[MODE.HeatSwitch]:%d",HeatSwitch);

    return HeatSwitch;
}

// 读取本地Udp端口号
int LocalPort()
{
    int LocalPort;
    try{
        LocalPort = g_config.GetIntValue("UDP","LocalPort",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[UDP.LocalPort]:%d",LocalPort);

    return LocalPort;
}

// 读取对方Udp的IP
string RemoteIp(void)
{
    string RemoteIp;
    try{
        RemoteIp = g_config.GetStringValue("UDP","RemoteIp","getRemoteIp error");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return NULL;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return NULL;
    }
    log_message(INFO,"读取到配置文件信息，[UDP.RemoteIp]:%s",RemoteIp.c_str());
    
    return RemoteIp.c_str();
}

// 读取对方Udp端口号
int RemotePort()
{
    int RemotePort;
    try{
        RemotePort = g_config.GetIntValue("UDP","RemotePort",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[UDP.RemotePort]:%d",RemotePort);

    return RemotePort;
}

