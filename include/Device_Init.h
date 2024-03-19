/*************************************************************************
    > File Name: DEVICE_INIT.h
    > Author: Routine
    > Description:
    > Created Time: 2023-09-22
 ************************************************************************/
#pragma once
#ifndef _DEVICE_INIT_H_
#define _DEVICE_INIT_H_

#include <string>

using std::string;

string SerialPath(void);    //读取串口文件路径

int Select_Mode(void);      //车型设备模式选择

#endif //_DEVICE_INIT_H_
