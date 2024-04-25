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

int UploadMode(void);

int HeatSwitch(void);   

string SerialPath(void);   

int LocalPort();

string RemoteIp(void);

int RemotePort();

#endif //_DEVICE_INIT_H_
