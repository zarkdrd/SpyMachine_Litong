/*************************************************************************
    > File Name: Scan.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#ifndef _SCAN_H_
#define _SCAN_H_

#include <time.h>
#include <sys/time.h>
#include <iostream>

#include "Serial.h"

using namespace std;

class Scan : public Serial
{
	public:
		bool setInit(const char *path, speed_t speed);
		bool setStart(void);
		bool setStop(void);
		bool setExit(void);
		double Run_Timecnt(struct timeval *t_start, struct timeval *t_end);
	public:
		string ScanPath;
};

void *ScanUpThread(void *arg);
void *ScanDownThread(void *arg);

#endif //_SCAN_H_
