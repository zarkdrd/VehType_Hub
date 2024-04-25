/*************************************************************************
    > File Name: .h
    > Author: Routine
    > Description:
    > Created Time: 2024-03-18
 ************************************************************************/
#pragma once
#ifndef _CMD_HANDLER_H_
#define _CMD_HANDLER_H_

#define COMMUNICATION   1   // 选择通信方式，1-串口，0-网口

#include "AIVehTypeMng.h"

enum {
    ACTIVE  = 0x32,
    HEAD    = 0x34,
    FIXED   = 0x35
};

//解析接收的数据帧
void Parsing_DataFrame(uint8_t *data,int len);
//处理头车信息的请求
void HandleHeadVehRequest(uint8_t *vehPlate,int len);
//处理固定车牌车型信息的请求
void HandleFixedVehRequest(uint8_t *vehPlate,int len);
//封装与发送车型信息帧
int Send_VehicleFrame(uint8_t type, Response_Info info);
//封装发送心跳帧
int Send_HeartBeat(void);
//获取时间字符串
int Getchr_LocaltimeSec(unsigned char *chrLTime);
//发送心跳帧线程
void *HeartBeatThread(void *arg);
//接收数据线程
void *RecvDataThread(void* arg);
#endif //_DEVICE_INIT_H_
