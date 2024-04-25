/*************************************************************************
    > File Name: Serial.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#ifndef _SERIAL_H_
#define _SERIAL_H_

#include <termios.h>
#include <pthread.h>

class Serial{
	public:
		Serial();
		~Serial();

		bool openSerial(const char *path);
		bool setSerial(speed_t speed);
		int  writeData(const void *data, int len);
		int readData(void *buf, int len, int sec, int msec);
		void closeSerial(void);

		// void startRecvThread(void);
		// void stopRecvThread(void);
		// pthread_t RecvId;
		pthread_mutex_t SendMutex;
		bool RecvThreadFlag;
	private:
		int fd;
		std::string portname;
		struct termios  myios;
};


#endif //_SERIAL_H_
