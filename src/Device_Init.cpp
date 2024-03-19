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

// 车型设备模式选择
int Select_Mode()
{
    int Select_Mode;
    try{
        Select_Mode = g_config.GetIntValue("MODE","Select_Mode",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[MODE.Select_Mode]:%u",Select_Mode);

    return Select_Mode;
}

