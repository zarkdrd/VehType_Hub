/*************************************************************************
    > File Name: main.c
    > Author: ARTC
    > Description:  湖北车型设备
    > Created Time: 2024-03-18
 ************************************************************************/
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include "AIVehType_Interface.h"
#include "Device_Init.h"
#include "Log_Message.h"
#include "Serial.h"
#include "Udp.h"
#include "Cmd_Handler.h"

void MySignalHandler(int sig);

class Serial *g_serial = new Serial();
class Udp *g_udp = new Udp();
int g_upload_mode = 0;
bool g_isRunning = true;
pthread_t VehType_ID,HeartBeat_ID,RecvData_ID;

int main()
{   
    
    int ret = -1;
    // 先初始化一个日志
    LOG_INIT("ArtcLog");
    // 注册信号与处理函数
    signal(SIGINT, MySignalHandler);
	signal(SIGSEGV, MySignalHandler);
    // 获取上传模式和心跳开关
    g_upload_mode = UploadMode();
    int heatSwitch = HeatSwitch();

    // 判断通信方式，并初始化串口/网口
#if COMMUNICATION       
    string serial_path = SerialPath();
    // printf("serial_path:%s\n",serial_path.c_str());
    //初始化串口
    g_serial->openSerial(serial_path.c_str());
    g_serial->setSerial(9600);
#else
    int localPort = LocalPort();
    string remoteIp = RemoteIp();
    int remotePort = RemotePort();
    // 初始化网口
    g_udp->setUdp(localPort,remoteIp,remotePort);
    g_udp->UdpStart();
#endif

    g_isRunning = true;

    // 车型设备--对接小神瞳摄像头的http服务器线程
    ret = pthread_create(&VehType_ID, NULL, http_server, &g_isRunning);
    if (ret != 0) {
        printf("对接摄像头的http服务器线程创建失败\n");
        log_message(ERROR, "对接摄像头的http服务器线程创建失败");
        return -1;
    }

    // 判断是否启动心跳
    if(heatSwitch){
        // 发送心跳线程
        ret = pthread_create(&HeartBeat_ID, NULL, HeartBeatThread, &g_isRunning);
        if (ret != 0) {
            printf("定时发送心跳线程创建失败\n");
            log_message(ERROR, "定时发送心跳线程创建失败");
            return -1;
        }
    }else{
        log_message(INFO,"心跳不启动");
    }

    // 判断设备上传模式
    if (g_upload_mode == 1) {
        //不需要创建接收线程
        log_message(INFO, "设备此时为默认主动上传模式");
    }else if(g_upload_mode == 2){
        log_message(INFO, "设备此时为等待请求上传模式");
         //创建接收线程
        ret = pthread_create(&RecvData_ID, NULL, RecvDataThread, &g_isRunning);
        if (ret != 0) {
            printf("等待请求上传的接收线程创建失败\n");
            log_message(ERROR, "等待请求上传的接收线程创建失败");
            return -1;
        }
    }else {
        log_message(ERROR, "Config.ini中Upload_Mode参数错误");
    }

    // 停一停
    pause();

    while (1) {
        sleep(1);
    }

    return 0;
}

void MySignalHandler(int sig){
	if(sig == SIGINT){
		log_message(INFO, "应用程序接到 [SIGINT] 信号, 退出应用");
	}else if(sig == SIGSEGV){
		log_message(ERROR, "应用程序接到 [SIGSEGV] 信号, 退出应用");
	}
    g_isRunning = false;
    pthread_join(VehType_ID,NULL);
    pthread_join(HeartBeat_ID,NULL);
    pthread_join(RecvData_ID,NULL);
    delete g_serial;
    delete g_udp;
	log_message(INFO, "==================================LOG EXIT====================================");
	sleep(1);
	exit(0);
}