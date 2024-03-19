/*************************************************************************
    > File Name: src/Get_Time.c
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-05-08
 ************************************************************************/

#include <stdio.h>
#include <string.h>

#include "Get_Time.h"

int Getchr_Localtime(unsigned char *chrLTime)
{
    unsigned char local_time[18] = {0};
    struct tm *tmlocal;
    struct timeval m_tv;

    // 获取日历时间
    gettimeofday(&m_tv, NULL);
    int msec = m_tv.tv_usec / 1000;
    tmlocal = localtime(&m_tv.tv_sec);

    // 以下几条语句经过测试耗时7us(微秒)左右
    tmlocal->tm_year += 1900;
    tmlocal->tm_mon += 1;

    local_time[0] = (tmlocal->tm_year / 1000) + 48;
    local_time[1] = ((tmlocal->tm_year % 1000) / 100) + 48;
    local_time[2] = ((tmlocal->tm_year % 100) / 10) + 48;
    local_time[3] = (tmlocal->tm_year % 10) + 48;

    local_time[4] = (tmlocal->tm_mon / 10) + 48;
    local_time[5] = (tmlocal->tm_mon % 10) + 48;
    local_time[6] = (tmlocal->tm_mday / 10) + 48;
    local_time[7] = (tmlocal->tm_mday % 10) + 48;
    local_time[8] = (tmlocal->tm_hour / 10) + 48;
    local_time[9] = (tmlocal->tm_hour % 10) + 48;
    local_time[10] = (tmlocal->tm_min / 10) + 48;
    local_time[11] = (tmlocal->tm_min % 10) + 48;
    local_time[12] = (tmlocal->tm_sec / 10) + 48;
    local_time[13] = (tmlocal->tm_sec % 10) + 48;

    local_time[14] = (msec / 100) + 48;
    local_time[15] = ((msec % 100) / 10) + 48;
    local_time[16] = (msec % 10) + 48;
    local_time[17] = '\0';

    memcpy(chrLTime, local_time, 17);

    return 1;
}

double Run_Timecnt(struct timeval *t_start, struct timeval *t_end)
{
    long int time_consumed_sec = 0;  // 单位秒
    long int time_consumed_usec = 0; // 单位微秒
    double time_consumed;            // 单位毫秒

    time_consumed_sec = (t_end->tv_sec - t_start->tv_sec);
    time_consumed_usec = t_end->tv_usec - t_start->tv_usec;
    time_consumed = (double)(time_consumed_sec + (time_consumed_usec * 0.000001)) * 1000;

    return time_consumed;
}

struct my_timeval {
    __time_t tv_sec;
    __suseconds_t tv_usec;
};

/*************************************************
*函数名       :    System_SetTime
*功能         :    写入系统时间
*使用方法      :    char* dt = "2016-04-15 21:00:00";
                   System_SetTime(dt);
**************************************************/
int System_SetTime(char *dt)
{
    struct rtc_time tm;
    struct tm _tm;
    struct my_timeval tv;
    time_t timep;

    sscanf(dt, "%d-%d-%d %d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min, &tm.tm_sec);
    // sscanf(dt, "%4d%2d%2d%2d%2d%2d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min, &tm.tm_sec);
    _tm.tm_sec = tm.tm_sec;
    _tm.tm_min = tm.tm_min;
    _tm.tm_hour = tm.tm_hour;
    _tm.tm_mday = tm.tm_mday;
    _tm.tm_mon = tm.tm_mon - 1;
    _tm.tm_year = tm.tm_year - 1900;
    // printf("_tm.tm_sec:%d,tm.tm_sec:%d\n", _tm.tm_sec, tm.tm_sec);
    // printf("_tm.tm_min:%d,tm.tm_min:%d\n", _tm.tm_min, tm.tm_min);
    // printf("_tm.tm_hour:%d,tm.tm_hour:%d\n", _tm.tm_hour, tm.tm_hour);
    // printf("_tm.tm_mday:%d,tm.tm_mday:%d\n", _tm.tm_mday, tm.tm_mday);
    // printf("_tm.tm_mon:%d,tm.tm_mon:%d\n", _tm.tm_mon, tm.tm_mon);
    // printf("_tm.tm_year:%d,tm.tm_year:%d\n", _tm.tm_year, tm.tm_year);

    timep = mktime(&_tm);
    tv.tv_sec = timep;
    tv.tv_usec = 0;
    if (settimeofday((struct my_timeval *)&tv, (struct timezone *)0) < 0) {
        printf("Set system datetime error!\n");
        return -1;
    }
    return 0;
}

void ChrTimeToNumTime(char *inTime, char *outTime)
{
    struct tm tm;
    char output[15];

    strptime(inTime, "%Y-%m-%d %H:%M:%S", &tm);            // 将输入字符串转换为tm结构体
    strftime(output, sizeof(output), "%Y%m%d%H%M%S", &tm); // 将tm结构体转换为输出字符串

    memcpy(outTime, output, sizeof(output));
}

void NumTimeToChrTime(char *inTime, char *outTime)
{

    // 将年月日时分秒分别提取出来
    char year[5], month[3], day[3], hour[3], minute[3], second[3];
    strncpy(year, inTime, 4);
    year[4] = '\0';
    strncpy(month, inTime + 4, 2);
    month[2] = '\0';
    strncpy(day, inTime + 6, 2);
    day[2] = '\0';
    strncpy(hour, inTime + 8, 2);
    hour[2] = '\0';
    strncpy(minute, inTime + 10, 2);
    minute[2] = '\0';
    strncpy(second, inTime + 12, 2);
    second[2] = '\0';

    // 将提取出来的年月日时分秒组成新的字符串
    sprintf(outTime, "%s-%s-%s %s:%s:%s", year, month, day, hour, minute, second);
}

void SetSyncTime(time_t timestamp)
{
    char str[100];
    struct tm *time;
    int year, yday;
    int month, day, week, hour, minute, second;
    // time_t timestamp = 1698999920;  /*北京时间2020-06-24 01:16:51*/
    /*
        几个用于测试的时间戳和北京时间对应
        1592932611 = 2020-06-24 01:16:51(北京时间)
        1593541011 = 2020-07-01 02:16:51
        1593526611 = 2020-06-30 22:16:51
    */

    /* 北京时间补偿 */
    // timestamp += 8*60*60;
    /* 调用系统函数 */
    time = localtime(&timestamp);

    year = time->tm_year;  /* 自1900年算起 */
    month = time->tm_mon;  /* 从1月算起，范围0-11 */
    week = time->tm_wday;  /* 从周末算起，范围0-6 */
    yday = time->tm_yday;  /* 从1月1日算起，范围0-365 */
    day = time->tm_mday;   /* 日: 1-31 */
    hour = time->tm_hour;  /* 小时:0-23点,UTC+0时间 */
    minute = time->tm_min; /* 分钟:0-59 */
    second = time->tm_sec; /* 0-60，偶尔出现的闰秒 */

    /* 时间校正 */
    year += 1900;
    month += 1;
    week += 1;

    // printf("UNIX时间戳:%ld\r\n", timestamp);
    printf("日期:%d-%d-%d 第%d天 星期%d 时间:%d:%d:%d\r\n",
           year, month, day, yday, week, hour, minute, second);

    /* 格式化时间字符串 */
    strftime(str, 100, "%F %T", time); /* 2020-07-01 02:16:51 */
    // strftime(str, 100, "%m-%d %H:%M", time); /* 06-30 22:16 */
    if (System_SetTime(str)) {
        printf("车道系统下发初始化指令时间同步失败\n");
    }
}

int DateTimeChange()
{
    time_t rawtime;
    struct tm *timeinfo;
    static int prev_day = -1; // 静态变量用于保存上一次的日期

    time(&rawtime);
    timeinfo = localtime(&rawtime);
    int current_day = timeinfo->tm_mday; // 获取当前的日期

    if (current_day != prev_day) {
        // 日期发生了变化
        prev_day = current_day; // 更新prev_day为当前日期
        return 1;
    }

    // int hour = timeinfo->tm_hour;  // 获取当前的小时
    // int minute = timeinfo->tm_min; // 获取当前的分钟
    // int second = timeinfo->tm_sec; // 获取当前的秒
    // printf("Current time: %02d:%02d:%02d\n", hour, minute, second);

    return 0;
}

void UnixToChrTime(time_t timestamp, char *outTime)
{
    char str[100];
    struct tm *time;
    /* 调用系统函数 */
    time = localtime(&timestamp);
    /* 格式化时间字符串 */
    strftime(str, 100, "%F %T", time); /* 2020-07-01 02:16:51 */
    memcpy(outTime, str, 32);
}

void UnixToNumTime(time_t timestamp, char *outTime)
{
    char str[100];
    struct tm *time;
    /* 调用系统函数 */
    time = localtime(&timestamp);
    /* 格式化时间字符串 */
    //strftime(str, 100, "%F %T", time); /* 2020-07-01 02:16:51 */
    strftime(str, sizeof(str), "%Y%m%d%H%M%S", time); // 将tm结构体转换为输出字符串
    memcpy(outTime, str, 32);
}