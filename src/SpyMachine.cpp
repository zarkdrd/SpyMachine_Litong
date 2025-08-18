/*************************************************************************
    > File Name: src/SpyMachine.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-11
 ************************************************************************/

#include <iostream>
#include <fstream>
#include <pthread.h>
#include <Poco/Util/IniFileConfiguration.h>

#include "SpyMachine.h"
#include "Log_Message.h"

#include <QTimer>
#include <QEventLoop>

class SpyMachine *myHttp;

SpyMachine::SpyMachine(QObject *parent)
{
	UpScan = new class Scan();
	DownScan = new class Scan();
	UpICReader = new class ICReader();
	DownICReader = new class ICReader();

	readCfg();
//    initSpeaker();
	PayStatus = false;
	ScanStatus = false;

	ICReaderStatus = 0;
	UpICReader->authResult = "1";
	DownICReader->authResult = "1";
	PayMutex = PTHREAD_MUTEX_INITIALIZER;
}
SpyMachine::~SpyMachine()
{
	delete UpScan;
	delete DownScan;
	delete UpICReader;
	delete DownICReader;
    delete UpButton;
    delete DownButton;
}
void SpyMachine::readCfg(void)
{
	try
	{
		Poco::AutoPtr<Poco::Util::IniFileConfiguration> pConf(new Poco::Util::IniFileConfiguration("Config.ini"));
		deviceId = pConf->getString("SpyMachine.deviceId", "G04W34400111604010050D01");
		CHANNEL = pConf->getString("SpyMachine.CHANNEL", "ETCSPECIALDEVICE");
		log_message(INFO, "读取配置 [SpyMachine.deviceId] = %s", deviceId.c_str());
		log_message(INFO, "读取配置 [SpyMachine.CHANNEL] = %s", CHANNEL.c_str());

		m_ServerPort = pConf->getInt("HTTP.ServerPort", 10000);
		RemoteHost = pConf->getString("HTTP.RemoteHost", "192.168.1.2");
		RemotePort = pConf->getInt("HTTP.RemotePort", 9999);

		log_message(INFO, "读取配置 [HTTP.ServerPort] = %d", m_ServerPort);
		log_message(INFO, "读取配置 [HTTP.RemoteHost] = %s", RemoteHost.c_str());
		log_message(INFO, "读取配置 [HTTP.RemotePort] = %d", RemotePort);

		ScanNum = pConf->getInt("Scan.ScanNum", 1);
		log_message(INFO, "读取配置 [Scan.ScanNum] = %d", ScanNum);

		DownScanPath = pConf->getString("Scan.DownScanPath", "/dev/ttyS34");
		log_message(INFO, "读取配置 [Scan.DownScanPath] = %s", DownScanPath.c_str());

		if(ScanNum != 1){
			UpScanPath = pConf->getString("Scan.UpScanPath", "/dev/ttyS33");
			log_message(INFO, "读取配置 [Scan.UpScanPath] = %s", UpScanPath.c_str());
		}

        ICReaderNum = pConf->getInt("ICReader.ICReaderNum", 1);
        log_message(INFO, "读取配置 [ICReader.ICReaderNum] = %d", ICReaderNum);

        DownICReader->ICReaderMode = pConf->getInt("ICReader.ICReaderMode", 0);
        log_message(INFO, "读取配置 [ICReader.ICReaderMode] = %d", DownICReader->ICReaderMode);

        DownICReader->ICReaderlib = pConf->getString("ICReader.DownICReaderLib", "libARTCICReader.so");
        log_message(INFO, "读取配置 [ICReader.ICReaderLib1] = %s", DownICReader->ICReaderlib.c_str());

        DownICReader->ICReaderPath = pConf->getString("ICReader.DownICReaderPath", "/dev/ttyS35");
        log_message(INFO, "读取配置 [ICReader.DownICReaderPath] = %s", DownICReader->ICReaderPath.c_str());

        if(ICReaderNum != 1){
			UpICReader->ICReaderlib = pConf->getString("ICReader.DownICReaderLib", "libARTCICReader.so");
			log_message(INFO, "读取配置 [ICReader.ICReaderLib2] = %s", UpICReader->ICReaderlib.c_str());
			UpICReader->ICReaderMode = DownICReader->ICReaderMode;
            UpICReader->ICReaderPath = pConf->getString("ICReader.UpICReaderPath", "/dev/ttyS35");
            log_message(INFO, "读取配置 [ICReader.UpICReaderPath] = %s", UpICReader->ICReaderPath.c_str());
        }
        INUp = pConf->getInt("IODevice.UpButton", 2);
        log_message(INFO, "读取配置 [IODevice.UpButton] = %d", INUp);
        INDown = pConf->getInt("IODevice.DownButton", 1);
        log_message(INFO, "读取配置 [IODevice.DownButton] = %d", INDown);
        UpButton = new Gpio(INUp, IN);
        DownButton = new Gpio(INDown, IN);
	}
	catch (Poco::Exception& exc)
	{
		log_message(ERROR, "读取配置 [Scan] 出错 code = %d, %s", exc.code(), exc.displayText().c_str());
	}
}

double SpyMachine::Run_Timecnt(struct timeval *t_start, struct timeval *t_end)
{
	long int time_consumed_sec = 0;//单位秒
	long int time_consumed_usec = 0;//单位微秒
	double time_consumed;//单位毫秒

	time_consumed_sec = (t_end->tv_sec - t_start->tv_sec);
	time_consumed_usec = t_end->tv_usec - t_start->tv_usec;
	time_consumed = (double)(time_consumed_sec + (time_consumed_usec * 0.000001));

	return time_consumed * 1000;
}

void SpyMachine::initSpeaker()
{
    log_message(INFO, "initSpeaker");
    m_pSpeaker = new ASpeakerThread();
    m_pSpeaker->SetpeechSpeed(15);
    m_pSpeaker->SetpeechPitch(0);
    m_pSpeaker->SetpeechOverlap(0);
    m_pSpeaker->Init();
    m_pSpeaker->start();

    QTimer::singleShot(1000, this, [&](){

        log_message(INFO, "欢迎使用自助特情终端");
        m_pSpeaker->SpeechText(QString::fromLocal8Bit("欢迎使用自助特情终端"));
    });
}

bool SpyMachine::ScanCreatThread(void)
{
	pthread_t ID1, ID2;

	if(DownScan->setInit(DownScanPath.c_str(), B115200) == false){
		log_message(ERROR, "初始化是下工位扫码枪失败");
		return false;
	}
	DownScan->setStop();

	log_message(INFO, "初始化下工位扫码枪成功");
	pthread_create(&ID1, NULL, ScanDownThread, NULL);

	if(ScanNum != 1){
		if(UpScan->setInit(UpScanPath.c_str(), B115200) == false){
			log_message(ERROR, "初始化是上工位扫码枪失败, 将扫码枪数量减为1");
			ScanNum = 1;
			return false;
		}
		UpScan->setStop();
		log_message(INFO, "初始化是上工位扫码枪成功");
		pthread_create(&ID2, NULL, ScanUpThread, NULL);
	}

	return true;
}

bool SpyMachine::CreateICReaderThread(void)
{
	pthread_t ID1, ID2;

	if(DownICReader->ICReaderOpen() == false){
		log_message(INFO, "打开下工位读卡器失败");
		return NULL;
	}

	if(DownICReader->ICReaderGetSam() == false){
		log_message(ERROR, "下工位读卡器复位PSAM卡失败");
		return NULL;
	}
	usleep(1000 * 10);

	log_message(INFO, "下工位读卡器复位PSAM卡成功");

	if(PostRequest003(DownICReader) == false){
		log_message(INFO, "发送下工位PSAM授权请求成功");
        return NULL;
	}
    //如果无需授权的情况
    if(DownICReader->authInstruction == "")
    {
        log_message(INFO,"PostRequest003返回后authInstruction为空值，不进行授权");
    }
    else
    {
        if(DownICReader->ICReaderInitSam() == false){
            log_message(INFO, "下工位读卡器PSAM卡授权失败");
            PostRequest004(DownICReader);
            return NULL;
        }
        PostRequest004(DownICReader);
        log_message(INFO, "下工位读卡器PSAM卡授权成功");
    }
	pthread_create(&ID1, NULL, DownICReaderThread, NULL);

	if(ICReaderNum != 1){
		if(UpICReader->ICReaderOpen() == false){
			log_message(INFO, "打开上工位读卡器失败");
			return NULL;
		}

		if(UpICReader->ICReaderGetSam() == false){
			log_message(ERROR, "上工位读卡器复位PSAM卡失败");
			return NULL;
		}
		log_message(INFO, "上工位读卡器复位PSAM卡成功");

		if(PostRequest003(myHttp->UpICReader) == false){
			log_message(INFO, "发送上工位PSAM授权请求成功");
			return NULL;
		}

		if(UpICReader->ICReaderInitSam() == false){
			log_message(INFO, "上工位读卡器PSAM卡授权失败");
			PostRequest004(myHttp->UpICReader);
			return NULL;
		}
		PostRequest004(myHttp->UpICReader);
		log_message(INFO, "上工位读卡器PSAM卡授权成功");

		pthread_create(&ID2, NULL, UpICReaderThread, NULL);
	}

	return true;
}

void SpyMachine::SpyMachineInit(void)
{
    initSpeaker();
	HttpInit();
	startHttpServer();

	ScanCreatThread();
	while(1){
		if(PostRequest001() == true){
			log_message(INFO, "终端初始化请求成功");
			break;
		}
        //sleep(1);
        QEventLoop loop;
        QTimer::singleShot(1000,&loop,SLOT(quit()));
        loop.exec();
	}
	CreateICReaderThread();
    if (buttonThread.joinable() == false)
    {
        buttonThread = std::thread(ButtonThread, this);
    }
    if(heartbeatThread.joinable() == false)
    {
        heartbeatThread = std::thread(HeartBeatThread, this);
    }
}

void SpyMachine::SetUI(Widget *ui)
{
    m_pWidgetUI = ui;
    connect(this,&SpyMachine::SigShowPage1,m_pWidgetUI,&Widget::SltShowPage1);
    connect(this,&SpyMachine::SigShowPage2,m_pWidgetUI,&Widget::SltShowPage2);
    connect(this,&SpyMachine::SigShowPage3,m_pWidgetUI,&Widget::SltShowPage3);
    connect(this,&SpyMachine::SigShowPage4,m_pWidgetUI,&Widget::SltShowPage4);
    //connect(m_pServer,SIGNAL(newConnection()),m_pWidgetUI,SLOT(sltNewClientConnection()));
    //connect(m_pServer,SIGNAL(acceptError(QAbstractSocket::SocketError)),m_pWidgetUI,SLOT(sltServerAcceptError(QAbstractSocket::SocketError)));
}

void ButtonThread(class SpyMachine *myHttp)
{
    int IOStatus[9] = {0};
    log_message(INFO, "求助按钮上报线程已经启动。");
    while(1)
    {
        IOStatus[1] = myHttp->UpButton->GetIOValue();
        IOStatus[2] = myHttp->DownButton->GetIOValue();
        if(IOStatus[1] == 1 || IOStatus[2] == 1)
        {
            log_message(INFO, "司机按了求助按钮，发送报告给云厅。");
            myHttp->PostRequest014();
            sleep(1);
        }
        usleep(50 * 1000);
    }
}

void HeartBeatThread(class SpyMachine *myHttp)
{
    log_message(INFO, "心跳线程已经启动，开始上报设备心跳");
    while(1)
    {
        myHttp->PostRequestHeartBit();
        log_message(INFO, "上报心跳给云厅系统");
        sleep(30);
    }
}
