/*************************************************************************
    > File Name: Scan.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-26
 ************************************************************************/

#include "Scan.h"
#include "SpyMachine.h"
#include "HttpServer.h"
#include "Log_Message.h"

bool Scan::setInit(const char *path, speed_t speed)
{
	if(!openSerial(path)){
		log_message(ERROR, "打开扫码枪串口号失败");
		return false;
	}

	if(!setSerial(speed)){
		log_message(ERROR, "设置扫码枪串口波特率出错");
		return false;
	}

	log_message(INFO, "Open %s success", path);
	return true;
}
bool Scan::setStart(void)
{
	unsigned char buf[32] = {0};
	buf[0] = 0x1A;
	buf[1] = 0x54;
	buf[2] = 0x0D;

	if(!writeData(buf, 3)){
		log_message(ERROR, "打开扫码枪失败");
		return false;
	}

	return true;
}
bool Scan::setStop(void)
{
	unsigned char buf[32];
	buf[0] = 0x1A;
	buf[1] = 0x55;
	buf[2] = 0x0D;

	if(!writeData(buf, 3)){
		log_message(ERROR, "关闭扫码枪失败");
		return false;
	}

	return true;
}
bool Scan::setExit(void){
	closeSerial();
	return true;
}
void* ScanUpThread(void *)
{
	int DataLen;
	double time_consumed;
	char ScanData[256] = {0};

	log_message(INFO, "创建上工位扫码枪线程成功");
	while(1){
		DataLen = myHttp->UpScan->readData(ScanData, 64, 0, 100);
		if(DataLen < 0){
			log_message(ERROR, "获取扫码枪数据失败");
			break;
		}else if(DataLen == 0){
			gettimeofday(&myHttp->Scant_end, NULL);
			time_consumed = myHttp->Run_Timecnt(&myHttp->Scant_start, &myHttp->Scant_end);
			if(time_consumed < 6000 * 10){
				continue;
			}
		}else if(DataLen > 0){
			log_message(INFO, "上工位扫码枪获取数据: %s", ScanData);
		}

		pthread_mutex_lock(&myHttp->PayMutex);

		if(myHttp->ScanStatus == true){
			myHttp->ScanRemoteControl(myHttp->UpICReader, ScanData, DataLen);
		}

		pthread_mutex_unlock(&myHttp->PayMutex);

		memset(ScanData, 0, sizeof(ScanData));
	}

	return NULL;
}

void* ScanDownThread(void *)
{
	int DataLen;
	double time_consumed;
	char ScanData[256] = {0};

	log_message(INFO, "创建下工位扫码枪线程成功");
	while(1){
		DataLen = myHttp->DownScan->readData(ScanData, 64, 0, 100);
		if(DataLen < 0){
			log_message(ERROR, "获取扫码枪数据失败");
			break;
		}else if(DataLen == 0){
			gettimeofday(&myHttp->Scant_end, NULL);
			time_consumed = myHttp->Run_Timecnt(&myHttp->Scant_start, &myHttp->Scant_end);
			if(time_consumed < 6000 * 10){
				continue;
			}
		}else if(DataLen > 0){
			log_message(INFO, "下工位扫码枪获取数据: %s", ScanData);
		}

		pthread_mutex_lock(&myHttp->PayMutex);

		if((myHttp->ScanStatus == true) && (myHttp->PayStatus == false)){
			myHttp->ScanRemoteControl(myHttp->DownICReader, ScanData, DataLen);
		}else if((myHttp->ScanStatus == true) && (myHttp->PayStatus == true)){
			myHttp->ScanStop();
		}

		pthread_mutex_unlock(&myHttp->PayMutex);

		memset(ScanData, 0, sizeof(ScanData));
	}

	return NULL;
}

void SpyMachine::ScanStart(void)
{
	DownScan->setStart();
	log_message(INFO, "打开下工位扫码枪");
	if(ScanNum != 1){
		UpScan->setStart();
		log_message(INFO, "打开上工位扫码枪");
	}
	gettimeofday(&Scant_start, NULL);
	ScanStatus = true;
}

void SpyMachine::ScanStop(void)
{
	DownScan->setStop();
	log_message(INFO, "关闭下工位扫码枪");
	if(ScanNum != 1){
		UpScan->setStop();
		log_message(INFO, "关闭上工位扫码枪");
	}
	ScanStatus = false;
}

int SpyMachine::ScanRemoteControl(class ICReader *myICReader, char *ScanData, int DataLen)
{
	ScanStop();
	if(DataLen > 0){
		log_message(INFO, "获取到扫码枪数据为 %s", ScanData);
		qrCode = ScanData;
		payMethod = "2";
		payResult = "0";
		myHttp->PayStatus = true;
        PostRequest008(myICReader);
	}else{
		qrCode = "";
		payMethod = "2";
		payResult = "-1";
		log_message(ERROR, "扫码枪超时未获取数据");
	}
	return 0;
}
