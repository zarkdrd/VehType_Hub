/*************************************************************************
    > File Name: Serial.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#include <iostream>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/select.h>
#include <string.h>
#include "Serial.h"
#include "Log_Message.h"
#include "Cmd_Handler.h"

using namespace std;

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

Serial::Serial()
{
	fd = -1;
	RecvThreadFlag = false;
	SendMutex = PTHREAD_MUTEX_INITIALIZER;	//使用静态初始化互斥锁（在编译时完成）
}
Serial::~Serial()
{
	closeSerial();
	stopRecvThread();
}

bool Serial::openSerial(const char *path)
{
	fd = open(path, O_RDWR | O_NOCTTY);
	if(fd < 0){
		log_message(ERROR, "Open %s: %s", path, strerror(errno));
		return false;
	}
	portname = path;
	return true;
}
bool Serial::setSerial(speed_t speed)
{
	if(fd < 0){
		log_message(ERROR, "串口设备 [%s] 未打开", portname.c_str());
	}

	cfmakeraw(&myios);
	memset(&myios,0,sizeof(myios));

	cfsetispeed(&myios, speed);
	cfsetospeed(&myios, speed);

	myios.c_cflag |=CLOCAL;   /**Ignore serial port control line**/
	myios.c_cflag |=CREAD;    /**Set receive flag**/
	myios.c_cflag &=~CRTSCTS; /**Do not use flow control**/
	myios.c_cflag &= ~CSIZE;; /**Shield other data bits**/
	myios.c_cflag |=CS8;      /**Set 8 data bits**/
	myios.c_cflag &=~PARENB;  /**Set no parity bit**/
	myios.c_cflag &=~CSTOPB;  /**Set 1 stop bit**/
	myios.c_oflag &=~OPOST;   /**No processing, raw data output**/

	myios.c_cc[VTIME]=0;
	myios.c_cc[VMIN]=1;

	tcflush(fd,TCIOFLUSH);
	if(tcsetattr(fd,TCSANOW,&myios) < 0){
		log_message(ERROR, "tcsetattr : %s", strerror(errno));
		return false;
	}
	return true;
}

bool Serial::writeData(const void *data, int len)
{
	pthread_mutex_lock(&SendMutex);
	int ret = write(fd, data, len);
	pthread_mutex_unlock(&SendMutex);
	if(ret < len){
		log_message(ERROR, "write revalue = [%d]: %s", ret, strerror(errno));
		return false;
	}

	uint8_t *sbuf = (uint8_t *)data;
	if(sbuf[1]==0x32){
        log_message(INFO,"发送主动上传信息帧%d字节：",ret);
    }else if(sbuf[1]==0x34){
        log_message(INFO,"发送头车的信息帧%d字节：",ret);
    }else if(sbuf[1]==0x35){
        log_message(INFO,"发送固定车牌信息帧%d字节：",ret);
    }else if(sbuf[1]==0x33){
        log_message(INFO,"发送心跳帧%d字节：",ret);
    }

	string tmpStr = stringToHexstr((uint8_t *)data,ret);
	log_message(INFO,"%s",tmpStr.c_str());

	return true;
}
int Serial::readData(void *buf, int len, int sec, int msec)
{
	int ret, retval;
	fd_set rfds;
	struct timeval tv;

	FD_ZERO(&rfds);
	FD_SET(fd, &rfds);

	tv.tv_sec=sec;
	tv.tv_usec=msec * 1000;

	retval = select(fd+1, &rfds, NULL, NULL, &tv);
	if(retval > 0){
		if(FD_ISSET(fd, &rfds)){
			ret = read(fd, buf, len);
			return ret;
		}
	}else if(retval < 0){
		log_message(ERROR, "select : %s", strerror(errno));
		return -1;
	}

	return 0;
}
void Serial::closeSerial(void)
{
	close(fd);
	fd = -1;
}

void *RecvThread(void *arg)
{
	log_message(INFO,"串口接收线程启动！");
	Serial * serial = (Serial *)arg;
	unsigned char rbuf[1024];
	int ret = -1;
	while(serial->RecvThreadFlag)
	{
		memset(rbuf,0,sizeof(rbuf));
		ret = serial->readData(rbuf,sizeof(rbuf)-1,1,0);	//非阻塞，等待一秒读取数据
		if(ret >0){
			string tmpStr = stringToHexstr(rbuf,ret);
			log_message(INFO,"串口接收%d字节：%s",ret,tmpStr.c_str());
			Parsing_DataFrame(rbuf,ret);
		}
	}
	return NULL;
}

void Serial::startRecvThread(void)
{
	if(RecvThreadFlag)
		return ;
	RecvThreadFlag = true;
	pthread_create(&RecvId,NULL,RecvThread,this);
}
void Serial::stopRecvThread(void)
{
	if(!RecvThreadFlag)
		return ;
	RecvThreadFlag = false;
	pthread_join(RecvId,NULL);
}
