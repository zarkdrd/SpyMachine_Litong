/*************************************************************************
    > File Name: include/ICReader.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-09-27
 ************************************************************************/

#ifndef _INCLUDE_ICREADER_H_
#define _INCLUDE_ICREADER_H_

#include <iostream>
#include "ICReaderHandler.h"

using namespace std;

class ICReader: public ICReaderHandler
{
	public:
		//ICReader();
		//~ICReader();
		bool ICReaderOpen(void);
		bool ICReaderGetSam(void);
		bool ICReaderInitSam(void);
		bool ICReaderReadCard(void);
		bool ICReaderCardConsume(unsigned int money);
		bool ICReaderWriteCard(string ETC0019);
        bool ICReaderCheckCard(void);
	public:
		string terminalNo;            /**psam终端编号**/
		string psamNo;                /**psam序号**/
		string psamVersion;           /**版本号**/
		string keyType;               /**密钥卡类型**/
		string areaCode;              /**应用区域标识**/
		string random;                /**随机数**/

		string authInstruction;       /**认证指令**/
		string authListNo;            /**授权流水号, 32-40**/
		string authType;              /**授权结果 授权方式0-在线授权 1-离线授权**/
		string authResult;            /**0-授权成功 1-授权失败**/
		string msgCode;               /**授权状态返回码**/

		string cardId;                /**ETC卡ID**/
		string card0015;              /**ETC卡0015文件**/
		string card0019;              /**ETC卡0019文件**/
		string card0002;              /**ETC卡0002文件**/
		string cpuCardSnNo;           /**ETC卡卡号**/

		string psamTerminalNo;        /**PSAM卡号, ETC必填**/
		string psamTerminalTransNo;   /**PSAM卡交易序号, ETC必填**/
		string cpuCardTransNo;        /**ETC卡交易序号, ETC卡交易必读**/
		string etcCardType;           /**支付卡类型, 1-储值卡 2-记账卡**/
		string cardBalance;           /**交易后卡余额, ETC卡支付必填，回写卡后，再读卡内容**/
		string tac;                   /**TAC码, ETC卡支付必填, 重取TAC码必填**/

		string cardMethod;            /**1-重取TAC码 2-清入口**/
		string executeResult;         /**执行结果, 0表示成功**/
	public:
		int ETCstatus;				  /**0-读卡成功 1-读卡失败**/
		int ICReaderMode;
		string ICReaderPath;		  /**读卡器串口号***/
		string ICReaderlib;			  /**读卡器动态库路径**/
	private:
		void GetchrLocaltimeMs(string& chrLTime);
		void GetchrLocaltimeSec(string& chrLTime);
		double Run_Timecnt(struct timeval *t_start, struct timeval *t_end);
};

bool CreateICReaderThread(void);
void *UpICReaderThread(void *arg);
void *DownICReaderThread(void *arg);

/**读卡器消费线程**/
void *ICReaderConsumeThread(void *);
/**读卡器读卡线程**/
void *ICReaderReadThread(void *);
/**读卡器写卡线程**/
void *ICReaderWriteThread(void *);

#endif //_INCLUDE_ICREADER_H_
