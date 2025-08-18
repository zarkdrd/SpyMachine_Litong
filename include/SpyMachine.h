/*************************************************************************
    > File Name: include/SpyMachine.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-11
 ************************************************************************/

#ifndef _INCLUDE_SPYMACHINE_H_
#define _INCLUDE_SPYMACHINE_H_

#include "widget.h"
#include <QObject>

#include "Scan.h"
#include "ICReader.h"
#include "HttpServer.h"
#include "aspeakerthread.h"
#include "IODevice.h"
#include <thread>

extern class SpyMachine *myHttp;

class SpyMachine : public QObject, public HttpServer, public Remote, public Terminal
{
    Q_OBJECT
	public:
        SpyMachine(QObject *parent = nullptr);
		~SpyMachine();
		void readCfg(void);
		void SpyMachineInit(void);
		double Run_Timecnt(struct timeval *t_start, struct timeval *t_end);
		bool PayStatus;
	public:
		int ScanNum;
		bool ScanStatus;

		pthread_mutex_t PayMutex;
		struct timeval Scant_start, Scant_end;

		string UpScanPath;
		string DownScanPath;
		class Scan *UpScan;
		class Scan *DownScan;

		void ScanStart(void);
		void ScanStop(void);
		int ScanRemoteControl(class ICReader *myICReader, char *ScanData, int DataLen);
		bool ScanCreatThread(void);

        void initSpeaker();

        void SetUI(Widget *ui);
	public:
		int   ICReaderNum;
        QAtomicInt  ICReaderStatus;	/**读卡器操作0-空闲 1-读卡 2-支付 3-重取TAC 4-清入口信息**/
		class ICReader *UpICReader;
		class ICReader *DownICReader;
		bool  CreateICReaderThread(void);

    public:
        class Gpio *UpButton, *DownButton;
        int INUp, INDown;
    private:
        std::thread buttonThread;
        std::thread heartbeatThread;
   signals:
    void SigShowPage1();
    void SigShowPage2(QString sTitile,QString sBottom,int nGifNo);
    void SigShowPage3(QString sTitile,QStringList lsCarInfo,QString sBottom,int nGifNo);
    void SigShowPage4(QString sTextInfo);

	public:
		bool PostRequest(struct postData *Data, string& resultStr);
		bool PostRequest001(void);
		bool PostRequest003(class ICReader *ICReader);
		bool PostRequest004(class ICReader *ICReader);
		bool PostRequest006(class ICReader *ICReader);
		bool PostRequest008(class ICReader *ICReader);
		bool PostRequest013(class ICReader *ICReader);
		bool PostRequest014(void);
        bool PostRequestHeartBit(void);
	public:
		void handleRegResultSend(std::string body, HTTPServerResponse& response);
		void handleRegResult002(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult005(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult007(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult009(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult010(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult011(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult012(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult015(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
		void handleRegResult016(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);
        void handleRegResult019(Poco::JSON::Object::Ptr object, HTTPServerResponse& response);

private:
        Widget *m_pWidgetUI;

        ASpeakerThread* m_pSpeaker;

};

void SpyMachineInit(void);
void ButtonThread(class SpyMachine *myHttp);
void HeartBeatThread(class SpyMachine *myHttp);
#endif //_INCLUDE_SPYMACHINE_H_
