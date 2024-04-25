#pragma once
#ifndef UDP_H
#define UDP_H

#include <string>
#include <thread>
#include <netinet/in.h>

using std::string;
using std::thread;

void *UdpRecvThread(void *arg);

class Udp{
public:
    Udp();
    void setUdp(int _localPort,string _destIpStr,int _destPort);
    void UdpStart();
    void UdpStop();
    int  UdpSend(const void *sbuf, int slen);
    int  UdpRecv(void *rbuf, int rlen,time_t sec,time_t msec);
    // void startRecvThread();
    // void stopRecvThread();
    // friend void *UdpRecvThread(void *arg);
    pthread_mutex_t udpSendMutex;
private:
    thread* t;
    bool isRunning;
    int  m_sockFd;
    int  localPort;
    string destIpStr;
    int  destPort;
	struct sockaddr_in destAddr;    //定义ipv4地址结构体变量保存对方的ip和端口号
    struct sockaddr_in bindAddr;    //定义ipv4地址结构体变量绑定本地主机自己的ip和端口号
};
#endif