/*************************************************************************
    > File Name: include/Terminal.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-16
 ************************************************************************/

#ifndef _INCLUDE_TERMINAL_H_
#define _INCLUDE_TERMINAL_H_

#include <iostream>

using namespace std;

struct postData{
	string sign;
	string body;
	string channel;
	string deviceId;
	string timestamp;
	string token;
};

class Terminal{
	public:
		string body;
		string deviceId;
		string timestamp;
		string CHANNEL;
		string RemoteHost;
		unsigned short RemotePort;
};


#endif //_INCLUDE_TERMINAL_H_
