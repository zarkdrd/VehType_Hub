#include "Cmd_Handler.h"
#include "Log_Message.h"
#include "convert.h"
#include "Get_Time.h"
#include "Serial.h"
#include "Udp.h"

extern class Serial* g_serial;
extern class Udp* g_udp;

string stringToHexstr(uint8_t *srcStr,int len)
{
	string outStr;
	char tmp[2]={0};

	for(int i = 0; i<len; i++){
		sprintf(tmp,"%02X ",srcStr[i]);
		outStr.append(tmp);;
	}

	return outStr;
}

/*BCC异或校验码*/
uint8_t BCC(uint8_t *data,int len)
{
    uint8_t result = 0;
    for(int i=0; i<len; i++){
        result ^= data[i];
    }
    return result;
}

// 发送数据接口
bool SendData(const void *data, int len)
{
    int ret;
#if COMMUNICATION
    ret = g_serial->writeData(data,len);
#else
    ret = g_udp->UdpSend(data,len);
#endif

    if(ret<0){
        log_message(INFO,"发送失败,返回值为%d",ret);
        return false;
    }
	uint8_t *sbuf = (uint8_t *)data;
	if(sbuf[1]==0x32){
        log_message(INFO,"成功发送主动上传信息帧%d字节:",ret);
    }else if(sbuf[1]==0x34){
        log_message(INFO,"成功发送头车的信息帧%d字节:",ret);
    }else if(sbuf[1]==0x35){
        log_message(INFO,"成功发送固定车牌信息帧%d字节:",ret);
    }else if(sbuf[1]==0x33){
        return true;    //提前返回，不打印心跳
        log_message(INFO,"成功发送心跳帧%d字节:",ret);
    }

    hex_message(INFO,"",sbuf,ret);

    return true;
}

// 接收数据
int ReadData(void *buf, int len, int sec, int msec)
{
    int ret;
#if COMMUNICATION
    ret = g_serial->readData(buf,len,sec,msec);
#else
    ret = g_udp->UdpRecv(buf,len,sec,msec);
#endif
    return ret;
}

/*解析接收到的数据帧*/
void Parsing_DataFrame(uint8_t *data,int len)
{
    if(len < 16){
        log_message(ERROR,"串口接收的数据异常:数据长度小于最少16字节，len=%d",len);
        return ;
    }

    for(int i=0; i<len-15;i++){
        if(data[i]==0x3C && data[i+15]==0x3E){

            uint8_t bcc = BCC(data+i+1,13);
            if(bcc == 0x3C || bcc == 0x3E)
                bcc++;
            if(bcc != data[i+14]){
                log_message(ERROR,"接收的BCC校验码错误,应为%02X",bcc);
                return ;
            }

            if(data[i+1] == 0x30){
                log_message(INFO,"接收到头车信息的请求");
                HandleHeadVehRequest(data+2,12);
            }else if(data[i+1]==0x31){
                log_message(INFO,"接收到固定车牌车辆信息的请求");
                HandleFixedVehRequest(data+2,12);
            }else{
                log_message(ERROR,"未知命令号：%02X",data[i+1]);
                return ;
            }

        }
    }
}

/*处理头车信息的请求*/
void HandleHeadVehRequest(uint8_t *vehPlateData,int len)
{
    for(int i = 0; i<len; i++){
        if(vehPlateData[i] != 0x20){
            log_message(ERROR,"请求头车信息的车牌不全为0x20");
            return ;
        }
    }
    //从队列获取头部的车辆数据
    Response_Info info = AIVehTypeMng::Instance().getHeadVehicleInfo();
    if(info.vehPlate.empty())
        return ;
    Send_VehicleFrame(HEAD,info);
    return ;
}

/*处理固定车牌车型信息的请求*/
void HandleFixedVehRequest(uint8_t *vehPlateData,int len)
{
    char vehPlateGBK[12]  = {0};
    char vehPlateUTF8[20] = {0};
    for(int i = 0; i<len; i++){
        if(vehPlateData[i] == 0x20)
            break;
        vehPlateGBK[i] = vehPlateData[i];
    }
    charset_convert_GBK_TO_UTF8(vehPlateGBK,strlen(vehPlateGBK),vehPlateUTF8,sizeof(vehPlateUTF8));

    // log_message(INFO,"vehPlateUTF8 %d字节:%s",strlen(vehPlateUTF8),vehPlateUTF8);
    //根据车牌，从队列获取车辆数据
    Response_Info info = AIVehTypeMng::Instance().UploadResult(vehPlateUTF8,PLATE);
    if(info.vehPlate.empty())
        return ;
    Send_VehicleFrame(FIXED,info);
    return ;
}

/*发送车辆信息*/
int Send_VehicleFrame(uint8_t type, Response_Info info)
{
    uint8_t sbuf[32] = {0};
    memset(sbuf,0x20,sizeof(sbuf));

    //设置帧起始标志
    sbuf[0] = 0x3C;     
    //设置命令号
    if(type!=0x32 && type!=0x34 && type!=0x35){
        log_message(ERROR,"发送车型信息的命令号有误，type：0x%02X",type);
        return -1;
    }
    sbuf[1] = type; 
    // log_message(INFO,"发送车型信息的命令号正确，type：0x%02X",type);

    //设置车牌
    char vehPlate_utf8[12] = {0};
    char vehPlate_GBK[12]  = {0};
    memcpy(vehPlate_utf8,info.vehPlate.c_str(),info.vehPlate.length());
    charset_convert_UTF8_TO_GBK(vehPlate_utf8,sizeof(vehPlate_utf8),vehPlate_GBK,sizeof(vehPlate_GBK));
    memcpy(sbuf+2,vehPlate_GBK,strlen(vehPlate_GBK));

    //设置颜色
    int vehColorNum = -1;
    if(info.vehPlateColor == "蓝"){
        vehColorNum = 0;
    }else if(info.vehPlateColor == "黄"){
        vehColorNum = 1;
    }else if(info.vehPlateColor == "黑"){
        vehColorNum = 2;
    }else if(info.vehPlateColor == "白"){
        vehColorNum = 3;
    }else if(info.vehPlateColor == "黄绿"){
        vehColorNum = 5;
    }else if(info.vehPlateColor == "绿"){
        vehColorNum = 11;
    }else {
        log_message(ERROR,"颜色未知，发送失败。info.vehColor：%s",info.vehPlateColor.c_str());
        return -1;
    }
    sbuf[14] = vehColorNum/10 + 48; //正整数转字符
    sbuf[15] = vehColorNum%10 + 48;

    //设置轴数
    int axleCountNum = atoi(info.axleCount.c_str());
    if (axleCountNum == 0){
        log_message(ERROR,"轴数转换整数失败\n");
        return -1;
    }
    sbuf[16] = axleCountNum/10 + 48;
    sbuf[17] = axleCountNum%10 + 48;

    //设置车型
    int vehTypeNum = atoi(info.vehType.c_str());
    if(vehTypeNum == 0){
        log_message(ERROR,"车型转换整数失败\n");
        return -1;
    }
    sbuf[18] = vehTypeNum/10 + 48;
    sbuf[19] = vehTypeNum%10 + 48;

    //10字节备用
    memset(sbuf+20,0x20,10);

    //设置BCC校验
    sbuf[30] = BCC(sbuf+1,29); 
    if(sbuf[30] == 0x3C || sbuf[30] == 0x3E)
        sbuf[30] ++;

    //设置帧结束标志
    sbuf[31] = 0x3E;

    //发送数据
    bool ret = SendData(sbuf,sizeof(sbuf));
    if(!ret)
        return -1;

    return 0;
}

/*发送心跳帧*/
int Send_HeartBeat(void)
{
    uint8_t sbuf[23] = {0};
    uint8_t timebuf[20] = {0};
    Getchr_LocaltimeSec(timebuf);
    // printf("时间字符串timebuf：%s\n",timebuf);

    //设置帧起始标志
    sbuf[0] = 0x3C;
    //设置命令号
    sbuf[1] = 0x33;
    //设置数据（时间字符串）
    memcpy(sbuf+2,timebuf,19);
    //设置BCC校验
    sbuf[21] = BCC(sbuf+1,20); 
    if(sbuf[21] == 0x3C || sbuf[21] == 0x3E)
        sbuf[21] ++;
    //设置帧结束标志
    sbuf[22] = 0x3E;

    //发送数据
    bool ret = SendData(sbuf,sizeof(sbuf));
    return 0;
}

/*定时发送心跳线程*/
void *HeartBeatThread(void *arg)
{
    bool* pIsRunning = (bool*) arg;

    log_message(INFO,"定时发送心跳线程启动！");
    timeval t_start,t_end;
    gettimeofday(&t_start,NULL);
    while(*pIsRunning){
        gettimeofday(&t_end,NULL);
        //定时5秒
        if(Run_Timecnt(&t_start,&t_end) > 5*1000){
            t_start = t_end;
            Send_HeartBeat();
        }
        usleep(100*1000);
    }
    log_message(INFO,"定时发送心跳线程结束...");
}

/*接收线程*/
void *RecvDataThread(void* arg)
{
    bool* pIsRunning = (bool*) arg;
    log_message(INFO,"等待请求上传的接收线程启动！");
	unsigned char rbuf[1024];
	int ret = -1;
	while(*pIsRunning)
	{
		memset(rbuf,0,sizeof(rbuf));
		ret = ReadData(rbuf,sizeof(rbuf)-1,1,0);	//非阻塞，等待一秒读取数据
		if(ret >0){	
			hex_message(INFO,"收到上位机数据:",rbuf,ret);
			Parsing_DataFrame(rbuf,ret);
		}
	}
    log_message(INFO,"等待请求上传的接收线程结束...");
	return NULL;
}

/*获取"2021-09-10 16:17:00"字符串*/
int Getchr_LocaltimeSec(unsigned char *chrLTime)
{
    unsigned char local_time[20] = {0};
    struct tm *tmlocal;
    struct timeval m_tv;

    // 获取日历时间
    gettimeofday(&m_tv, NULL);
    tmlocal = localtime(&m_tv.tv_sec);

    // 以下几条语句经过测试耗时7us(微秒)左右
    tmlocal->tm_year += 1900;
    tmlocal->tm_mon += 1;

    local_time[0] = (tmlocal->tm_year / 1000) + 48;         // +48是整数0转成字符'0'
    local_time[1] = ((tmlocal->tm_year % 1000) / 100) + 48;
    local_time[2] = ((tmlocal->tm_year % 100) / 10) + 48;
    local_time[3] = (tmlocal->tm_year % 10) + 48;
    local_time[4] = '-';
    local_time[5] = (tmlocal->tm_mon / 10) + 48;
    local_time[6] = (tmlocal->tm_mon % 10) + 48;
    local_time[7] = '-';
    local_time[8] = (tmlocal->tm_mday / 10) + 48;
    local_time[9] = (tmlocal->tm_mday % 10) + 48;
    local_time[10] = ' ';

    local_time[11] = (tmlocal->tm_hour / 10) + 48;
    local_time[12] = (tmlocal->tm_hour % 10) + 48;
    local_time[13] = ':';
    local_time[14] = (tmlocal->tm_min / 10) + 48;
    local_time[15] = (tmlocal->tm_min % 10) + 48;
    local_time[16] = ':';
    local_time[17] = (tmlocal->tm_sec / 10) + 48;
    local_time[18] = (tmlocal->tm_sec % 10) + 48;

    local_time[19] = '\0';

    memcpy(chrLTime, local_time, 20);

    return 0;
}

