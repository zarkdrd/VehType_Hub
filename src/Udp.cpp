#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include "Udp.h"
/*
	udp双向通信--单播
*/

/*发送和接收的缓冲区大小*/
#define SBUfSIZE 256
#define RBUfSIZE 256

/*构造函数初始化私有变量*/
Udp::Udp()
{
	t = nullptr;
	localPort = 0;
	destIpStr = "0";
	destPort  = 0;
	udpSendMutex = PTHREAD_MUTEX_INITIALIZER;	//使用静态初始化互斥锁（在编译时完成）
}

/*启动之前，需设置本地端口、对方IP、对方端口*/
void Udp::setUdp(int _localPort,string _destIpStr,int _destPort)
{
	localPort = _localPort;
	destIpStr = _destIpStr;
	destPort  = _destPort;
}

/*启动UDP*/
void Udp::UdpStart()
{
	int ret;
	// printf("localPort:%d\n",localPort);
	// printf("destIpStr:%s\n",destIpStr.c_str());
	// printf("destPort:%d\n",destPort);

	//设置对方IP和端口
	memset(&destAddr,0,sizeof(destAddr));
	destAddr.sin_family = AF_INET;
	destAddr.sin_addr.s_addr = inet_addr(destIpStr.c_str()); 	//对方的ip
	destAddr.sin_port = htons(destPort); 					  	//对方的端口号

	//设置本地IP与端口
	memset(&bindAddr,0,sizeof(bindAddr));
	bindAddr.sin_family = AF_INET;
	bindAddr.sin_addr.s_addr = htonl(INADDR_ANY); 	//INADDR_ANY宏定义可以匹配当前本地上任意ip地址
	bindAddr.sin_port = htons(localPort); 			//udp发送端自己的端口号

	//创建udp套接字--》
	m_sockFd = socket(AF_INET,SOCK_DGRAM,0);
	if(m_sockFd==-1)
	{
		perror("创建UDP套接字失败了!\n");
		return ;
	}
	
	//只能写在此位置，设置端口复用
	int on = 1;  //非零值
	setsockopt(m_sockFd,SOL_SOCKET,SO_REUSEADDR,&on,sizeof(on));
	
	//绑定ip和端口号
	ret = bind(m_sockFd,(struct sockaddr *)&bindAddr,sizeof(bindAddr));
	if(ret==-1)
	{
		perror("绑定ip和端口号失败了!\n");
		return ;
	}

	return ;
}

/*停止UDP*/
void Udp::UdpStop()
{
	close(m_sockFd);
}

/*UDP发送*/
int  Udp::UdpSend(const void *sbuf, int slen)
{
	int ret;
	pthread_mutex_lock(&udpSendMutex);
	ret = sendto(m_sockFd,sbuf,slen,0,(struct sockaddr *)&destAddr,sizeof(destAddr));
	pthread_mutex_unlock(&udpSendMutex);
	return ret;
}

/*多路复用，超时不阻塞接收*/
int  Udp::UdpRecv(void *rbuf, int rlen,time_t sec = 5,time_t msec = 0)
{
	int ret;
	fd_set readfds;
	struct timeval timeout;
	memset(&timeout,0,sizeof(timeout));
	timeout.tv_sec = sec;
	timeout.tv_usec = 1000*msec;

	FD_ZERO(&readfds);
	FD_SET(m_sockFd,&readfds);

	ret = select(m_sockFd+1,&readfds,NULL,NULL,&timeout);
	if(ret < 0){
		printf("Error in select\n");
	}else if(ret == 0){
		// printf("Timeout occurred\n");
	}else{
		if(FD_ISSET(m_sockFd,&readfds))
			ret = recvfrom(m_sockFd,rbuf,rlen,0,NULL,NULL); //第五,第六参数写成NULL表示我不想保存给我发送信息的那个主机的信息
	}
	
	return ret;
}

// /*启动接收线程*/
// void Udp::startRecvThread()
// {
// 	isRunning = true;
// 	t = new thread(UdpRecvThread,this);
// }

// /*停止接收线程*/
// void Udp::stopRecvThread()
// {
// 	isRunning = false;
// 	t->join();
// 	delete t;
// }

// /*UDP接收线程*/
// void *UdpRecvThread(void *arg)
// {
// 	printf("UDP线程启动！\n");
// 	int ret;
// 	class Udp *pUdp = (class Udp *)arg;
// 	char rbuf[RBUfSIZE];
// 	while(pUdp->isRunning)
// 	{
// 		memset(rbuf,0,sizeof(rbuf));
// 		ret = pUdp->UdpRecv(rbuf,sizeof(rbuf),2,0);	//2秒超时
// 		if(ret > 0)
// 			printf("对方发%d字节的信息是: %s\n",ret,rbuf);
// 	}
// 	printf("UDP接收线程退出...\n");
// 	return nullptr;
// }

// int main(int argc,char **argv)
// {
// 	class UDP Udp;
// 	Udp.setUdp(10000,"192.168.110.198",10001);
// 	Udp.UdpStart();
// 	Udp.startRecvThread();

// 	string sbuf = "123";
// 	for(int i=0; i<2; i++)
// 	{
// 		sleep(6);
// 		Udp.UdpSend(sbuf.c_str(),sbuf.length());
// 	}
// 	Udp.stopRecvThread();
// 	Udp.startRecvThread();
// 	sleep(10);
// 	Udp.stopRecvThread();
// 	Udp.UdpStop();
// 	return 0;
// }