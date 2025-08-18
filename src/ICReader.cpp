/*************************************************************************
  > File Name: src/ICReader.cpp
  > Author: ARTC
  > Descripttion:
  > Created Time: 2023-09-27
 ************************************************************************/

#include <time.h>
#include <sys/time.h>
#include <string.h>
#include <Poco/Util/IniFileConfiguration.h>

#include "ICReader.h"
#include "SpyMachine.h"
#include "Log_Message.h"

void ICReader::GetchrLocaltimeMs(string& chrLTime)
{
	char local_time[32] = {0};
	struct tm *tmlocal;
	struct timeval m_tv;

	gettimeofday(&m_tv, NULL);
	int msec = m_tv.tv_usec/1000;

	tmlocal = localtime(&m_tv.tv_sec);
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

	local_time[8]=  (tmlocal->tm_hour / 10) + 48;
	local_time[9] = (tmlocal->tm_hour % 10) + 48;

	local_time[10] = (tmlocal->tm_min / 10) + 48;
	local_time[11] = (tmlocal->tm_min % 10) + 48;

	local_time[12] = (tmlocal->tm_sec / 10) + 48;
	local_time[13] = (tmlocal->tm_sec % 10) + 48;

	local_time[14] = (msec / 100) + 48;
	local_time[15] = ((msec % 100) / 10) + 48;
	local_time[16] = (msec % 10)  + 48;
	local_time[17] = '\0';

	chrLTime = local_time;
}

void ICReader::GetchrLocaltimeSec(string& chrLTime)
{
	char local_time[32] = {0};
	struct tm *tmlocal;
	struct timeval m_tv;

	gettimeofday(&m_tv, NULL);

	tmlocal = localtime(&m_tv.tv_sec);
	tmlocal->tm_year += 1900;
	tmlocal->tm_mon += 1;

	local_time[0] = (tmlocal->tm_year / 1000) + 48;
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

	local_time[11]=  (tmlocal->tm_hour / 10) + 48;
	local_time[12] = (tmlocal->tm_hour % 10) + 48;
	local_time[13] = ':';

	local_time[14] = (tmlocal->tm_min / 10) + 48;
	local_time[15] = (tmlocal->tm_min % 10) + 48;
	local_time[16] = ':';

	local_time[17] = (tmlocal->tm_sec / 10) + 48;
	local_time[18] = (tmlocal->tm_sec % 10) + 48;
	local_time[19] = '\0';

	chrLTime = local_time;
}

double ICReader::Run_Timecnt(struct timeval *t_start, struct timeval *t_end)
{
	long int time_consumed_sec = 0;//单位秒
	long int time_consumed_usec = 0;//单位微秒
	double time_consumed;//单位秒

	time_consumed_sec = t_end->tv_sec - t_start->tv_sec;
	time_consumed_usec = t_end->tv_usec - t_start->tv_usec;
	time_consumed = (double)(time_consumed_sec + (time_consumed_usec * 0.000001));

	return time_consumed * 1000;
}

bool ICReader::ICReaderOpen(void)
{
	if(false == LoadLibrary(ICReaderlib)){
		log_message(ERROR, "加载动态库失败");
		return false;
	}
	return OpenReader(ICReaderMode, ICReaderPath);
}

bool ICReader::ICReaderGetSam(void)
{
	bool result = ICReaderPSAMInit();

	GetPsamAuthInfo(psamNo, random, psamVersion, terminalNo, areaCode, keyType);

	return result;
}

bool ICReader::ICReaderInitSam(void)
{
	bool result = PsamAuthorize(authInstruction.c_str(), msgCode);
	if(result == true){
		authResult = "0";
	}else{
		authResult = "1";
	}

	return result;
}

bool ICReader::ICReaderReadCard(void)
{
	ETCstatus = 0;
	int result = OpenCard(cardId);
	if(result != 0){
		return false;
	}

	log_message(INFO, "ECT卡卡号: %s", cardId.c_str());

	if(SelectCPUFile("3F00", 0x1001) == false){
		CloseCard();
		return false;
	}

	if(ReadETC0002File(card0002) == false){
		CloseCard();
		return false;
	}

	if(ReadETC0015File(0, 0x2B, card0015) == false){
		CloseCard();
		return false;
	}

	if(ReadETC0019File(0, 0x2B, card0019) == false){
		CloseCard();
		return false;
	}
	CloseCard();
	ETCstatus = 1;
	return true;
}

bool ICReader::ICReaderCardConsume(unsigned int money)
{
	int result;
	string newCardId;
	string sTransTime;

	log_message(INFO, "开始读取卡片卡号...");
	struct timeval t_start, t_end;
	double time_consumed;
	gettimeofday(&t_start, NULL);
	while(1){
		result = OpenCard(newCardId);
		if(result != 0){
			gettimeofday(&t_end, NULL);
			time_consumed = Run_Timecnt(&t_start, &t_end);
			if(time_consumed > 25 * 1000){
				log_message(ERROR, "寻卡超时 %dms 失败", time_consumed);
				return false;
			}
		}else{
			break;
		}
		usleep(5 * 1000);
	}
	log_message(INFO, "ECT卡卡号: %s", newCardId.c_str());

    if(ReadETC0015File(0,0x2B,card0015)==false){
        CloseCard();
        return false;
    }
    string strCardSnNo=card0015.substr(20,20);
    log_message(INFO,"strCardSnNo=%s",strCardSnNo.c_str());
    if(cardId != strCardSnNo){
		log_message(ERROR, "当前卡号与之前交易卡号对不上，不进行写卡操作");
        sleep(1);//这里不让他一直读失败的卡
        cpuCardSnNo = strCardSnNo;
		CloseCard();
		return false;
	}

	string TransTime;
	GetchrLocaltimeMs(TransTime);

	map<string,string> retinfo;
	if(CardConsume(0x19, money, TransTime, card0019, retinfo) == false){
        log_message(INFO,"计算失败");
		CloseCard();
		return false;
	}

	CloseCard();

    cpuCardSnNo = retinfo["cpuCardSnNo"];
    psamTerminalNo = retinfo["psamTerminalNo"];
	psamTerminalTransNo = retinfo["psamTerminalTransNo"];
	cpuCardTransNo = retinfo["cpuCardTransNo"];
	etcCardType = retinfo["etcCardType"];
	cardBalance = retinfo["cardBalance"];
	tac = retinfo["Tac"];

	return true;
}

bool ICReader::ICReaderWriteCard(string ETC0019)
{
	int result;
	string newCardId;

	log_message(INFO, "开始读取卡片卡号...");
	struct timeval t_start, t_end;
	double time_consumed;
	gettimeofday(&t_start, NULL);
	while(1){
		result = OpenCard(newCardId);
		if(result != 0){
			gettimeofday(&t_end, NULL);
			time_consumed = Run_Timecnt(&t_start, &t_end);
			if(time_consumed > 25 * 1000){
				log_message(ERROR, "寻卡超时 %dms 失败", time_consumed);
				return false;
			}
		}else{
			break;
		}
		usleep(5 * 1000);
	}
	log_message(INFO, "ECT卡卡号: %s", newCardId.c_str());

    if(cardId != newCardId){
		log_message(ERROR, "当前卡号与之前交易卡号对不上，不进行写卡操作");
        cpuCardSnNo = newCardId;
		CloseCard();
		return false;
	}

	map<string,string> retinfo;
	string TransTime;
	GetchrLocaltimeMs(TransTime);

	if(cardMethod == "1"){
		RefetchETCTAC(0x19, 0, TransTime, ETC0019, retinfo);
	}else if(cardMethod == "2"){
		WriteETCFile(0x19, 0, TransTime, ETC0019, retinfo);
	}else{
		log_message(INFO, "卡请求非取TAC码，也非清0019文件");
		CloseCard();
		return false;
	}

	CloseCard();

	return true;
}

void *UpICReaderThread(void *)
{
	log_message(INFO, "开启上工位读卡器线程成功");
	while(1){
		switch(myHttp->ICReaderStatus){
			case 0:
				break;
			case 1:
				if(myHttp->UpICReader->ICReaderReadCard() == true){
					myHttp->ICReaderStatus = 0;
					myHttp->PostRequest006(myHttp->UpICReader);
				}
				break;
			case 2:
				if(myHttp->UpICReader->ICReaderCardConsume(atoi(myHttp->fee.c_str())) == true){
					myHttp->ICReaderStatus = 0;
				}
				break;
			case 3:
				break;
			case 4:
				break;
		}
		usleep(5 * 1000);
	}

	return NULL;
}

void *DownICReaderThread(void *)
{
	log_message(INFO, "开启下工位读卡器线程成功");
	while(1){
		switch(myHttp->ICReaderStatus){
			case 0:
				break;
			case 1:
				if(myHttp->DownICReader->ICReaderReadCard() == true){
					myHttp->ICReaderStatus = 0;
					myHttp->PostRequest006(myHttp->DownICReader);
				}
				break;
			case 2:
                if(myHttp->DownICReader->ICReaderCardConsume(atoi(myHttp->fee.c_str())) == true)
                {
                    myHttp->payMethod = "1";
                    myHttp->payResult = "0";
                    myHttp->PostRequest008(myHttp->DownICReader);
                    myHttp->ICReaderStatus = 0;
                }
				break;
			case 3:
				break;
			case 4:
				break;
		}
        usleep(30 * 1000);
	}

	return NULL;
}

bool ICReader::ICReaderCheckCard(void)
{
    string sCardId="";
    int result = OpenCard(sCardId);
    if(result != 0){
        return false;
    }

    log_message(INFO, "寻到卡号: %s", cardId.c_str());
    return true;
}

