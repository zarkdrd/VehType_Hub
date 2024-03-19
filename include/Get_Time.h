/*************************************************************************
    > File Name: include/Get_Time.h
    > Author: ARTC
    > Description:
    > Created Time: 2023-05-08
 ************************************************************************/

#ifndef _INCLUDE_GET_TIME_H_
#define _INCLUDE_GET_TIME_H_

#ifdef __cplusplus
extern "C" {
#endif

#if (defined(__GNUC__) && defined(INCLUDE_GET_TIME__LIBRARY))
#define INCLUDE_GET_TIME__PUBLIC __attribute__((visibility("default")))
#else
#define INCLUDE_GET_TIME__PUBLIC
#endif

#include <bits/types.h>
#include <linux/rtc.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

int Getchr_Localtime(unsigned char *chrLTime);
/**返回ms单位**/
double Run_Timecnt(struct timeval *t_start, struct timeval *t_end);

// 设置系统时间
int System_SetTime(char *dt);

// -时间格式转纯数字
void ChrTimeToNumTime(char *inTime, char *outTime);

// 纯数字时间格式转-
void NumTimeToChrTime(char *inTime, char *outTime);

//Unix时间转-
void UnixToChrTime(time_t timestamp, char *outTime);

//Unix时间戳同步时间
void SetSyncTime(time_t timestamp);

//日期时间变化
int DateTimeChange();

#ifdef __cplusplus
}
#endif

#endif //_INCLUDE_GET_TIME_H_
