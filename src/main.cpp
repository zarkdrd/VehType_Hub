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
#include "AIVehType_Interface.h"
#include "Device_Init.h"
#include "Log_Message.h"
#include "Serial.h"
#include "Cmd_Handler.h"

class Serial *g_serial = new Serial();
int g_select_mode = 0;

int main()
{
    // 先初始化一个日志
    LOG_INIT("ArtcLog");

    g_select_mode = Select_Mode();
    string serial_path = SerialPath();
    printf("serial_path:%s\n",serial_path.c_str());

    int result = -1;

    //初始化串口
    g_serial->openSerial(serial_path.c_str());
    g_serial->setSerial(9600);

    pthread_t VehType_ID,HeartBeat_ID;
    // 车型设备
    result = pthread_create(&VehType_ID, NULL, http_server, NULL);
    if (result != 0) {
        printf("车型识别设备线程创建失败\n");
        log_message(ERROR, "车型识别设备线程创建失败");
        return -1;
    }
    // 发送心跳线程
    // result = pthread_create(&HeartBeat_ID, NULL, HeartBeatThread, NULL);
    // if (result != 0) {
    //     printf("定时发送心跳线程创建失败\n");
    //     log_message(ERROR, "定时发送心跳线程创建失败");
    //     return -1;
    // }

    // 判断设备是否为主动上传模式/等待请求上传模式
    if (g_select_mode == 1) {
        //不需要创建串口接收线程
        log_message(INFO, "设备此时为默认主动上传模式");

    } else if(g_select_mode == 2){
        //创建串口接收线程
        g_serial->startRecvThread();
        log_message(INFO, "设备此时为等待请求上传模式");
    }else {
        log_message(ERROR, "Config.ini中Select_Mode参数错误");
    }

    // 停一停
    pause();

    while (1) {
        sleep(1);
    }

    return 0;
}