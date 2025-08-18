#ifndef _INCLUDE_ICREADERHANDLER_H_
#define _INCLUDE_ICREADERHANDLER_H_

#include <string>
#include <vector>
#include <mutex>
#include <map>

using namespace std;

typedef int (*FJT_OpenReader)(int nMode, char *sParas);
typedef int (*FJT_CloseReader)(int nHandle);
typedef int (*FJT_SetInitPPS)( int nHandle, char* sPPS);
typedef int (*FJT_SetInitTimeOut)( int nHandle, char* sTimeOut);

typedef int (*FJT_LEDDisplay)(int nHandle,int nRed,int nGreen, int nBlue);
typedef int (*FJT_AudioControl)(int nHandle,int nTimes, int nVoice);
typedef int (*FJT_GetStatus)(int nHandle, int* pStatusCode);
typedef int (*FJT_ReaderVersion)(int nHandle, char* sRDVersion, int nRDVerMaxLen, char* sAPIVersion, int nAPIVerMaxLen);
typedef int (*FJT_GetVersion)( char* sVersion,int nVerLen );
typedef int (*FJT_GetStatusMsg)(int nStatusCode,char* sStatusMsg,int nStatusMsgLen);

typedef int (*FJT_OpenCard)(int nHandle, int*pCardPlace, char* sPhysicsCardno);
typedef int (*FJT_CloseCard)(int nHandle);
typedef int (*FJT_CPUCommand)(int nHandle,char* sCommand,int nLenCom,char* sReply,int* pLenRep);

typedef int (*FJT_SamReset)(int nHandle, int nSockID, int nProtocolType);
typedef int (*FJT_SamCommand)(int nHandle,int nSockID,char* sCommand,int nLenCom,char* sReply,int* pLenRep);

typedef int (*FJT_LoadKey)(int nHandle,int iKeyType,int iSec,char *sKeyValue);
typedef int (*FJT_ReadBlock)(int nHandle,int iKeyType,int iBlockn, char *sReply);
typedef int (*FJT_WriteBlock)(int nHandle,int iKeyType,int iBlockn, char *sData);

//执行结果
enum  { EXE_RET_ERR=-1, EXE_RET_SUCCESS=0, EXE_RET_FAIL=1};

class ICReaderHandler
{
public:
	ICReaderHandler();
	~ICReaderHandler();

	void SetSockID(int nSockID);
	void SetPSAMProtocol(int nPSAMProtocol);

	bool ICReaderPSAMInit(void);

	bool LoadLibrary(string strLibraryPath);
	bool FreeLibrary();

	bool OpenReader(int mode, string strUartName);
	int OpenCard(string& sPhyNo);
	int CloseCard(void);
	bool InitPsamInfo();
	bool GetPsamAuthInfo(string& sPsamNo, string& sPsamRandom, string& psamVerNo, string& strTermNo, string& sPsamFlag, string& keyType);
	bool PsamAuthorize(const char *sAuthData, string& status);
	bool ChangeSAMCardDir(string dir);
	bool ChangeCPUCardDir(string dir);
	bool SelectCPUFile(string dir, int nFileNo);
	bool SelectSAMFile(string dir, int nFileNo);
	bool ReadCPCFile(string dir, int nFileNo, int offset, int len, string &content);
	bool ExternAuth();
	bool WriteCPCFile(string dir, int nFileNo, int offset, int len, string content);

	bool ReadETC0002File(string &content);
	bool ReadETC0015File(int offset, int len, string &content);
	bool ReadETC0019File(int offset, int len, string &content);

	bool CardConsume(char SFI, unsigned int money, string sTransTime, string content, map<string, string> &retinfo);
	bool RefetchETCTAC(char SFI, unsigned int money, string sTransTime, string content, map<string, string> &retinfo);
	bool WriteETCFile(char SFI, unsigned int money, string sTransTime, string content, map<string, string> &retinfo);

private:

	int SAM_Command(const char *sCommand, int nCmdLen, char *sReply, int *nReplylen, char *sSW12);

	bool testIsNeedPsamAuth();

	int SAM_Reset(int *nLength, char *sReply);

	int CPU_Command(const char *sCommand, int nCmdLen, char *sReply, int *nReplylen, char *sSW12);

private:
	string m_strUartName;		 //读卡器串口设备号
	int m_nSockID;				 //PSAM卡卡槽1~4
	int m_nPSAMProtocol;		 //PSAM卡协议T=0/1

	int m_psamVerNo;			 //PSAM卡版本号
	int m_psam0017Flag;			 //PSAM卡0017秘钥标识
	string m_sPsamNo;			 //PSAM卡号
	string m_sPsamRand;			 //PSAM卡随机数
	string m_strTermNo;          //PSAM卡终端号
	string m_sPsamFlag;          //PSAM应用区域标识
	string m_sPsamkeyType;       //密钥卡类型

	string m_ETCType;			 //用户卡类型

	bool m_libIsLoaded;
	bool m_isInited;
	std::mutex m_mutexCallLib;
	int m_nCardPlace;   //1:卡片放在1区;2:卡片放在2区;其他：选其他位置
	int m_nReaderHandle;


	void *m_hLibraryHandle;
	FJT_OpenReader JT_OpenReader;
	FJT_CloseReader JT_CloseReader;
	FJT_SetInitPPS JT_SetInitPPS;
	FJT_SetInitTimeOut JT_SetInitTimeOut;
	FJT_LEDDisplay JT_LEDDisplay;
	FJT_AudioControl JT_AudioControl;
	FJT_GetStatus JT_GetStatus;
	FJT_ReaderVersion JT_ReaderVersion;
	FJT_GetVersion JT_GetVersion;
	FJT_GetStatusMsg JT_GetStatusMsg;
	FJT_OpenCard JT_OpenCard;
	FJT_CloseCard JT_CloseCard;
	FJT_CPUCommand JT_CPUCommand;
	FJT_SamReset JT_SamReset;
	FJT_SamCommand JT_SamCommand;
	FJT_LoadKey JT_LoadKey;
	FJT_ReadBlock JT_ReadBlock;
	FJT_WriteBlock JT_WriteBlock;
};

void *OpenLibrary(string strLibraryPath);

#endif //_INCLUDE_ICREADER_H_
