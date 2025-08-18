#include <dlfcn.h>
#include <cstring>
#include <sstream>
#include <string.h>
#include <errno.h>

#include "Convert.h"
#include "Log_Message.h"
#include "ICReaderHandler.h"

#define MAX_LEN 1024         //最大长度
#define READER_MAX_BUFF 1024
#define READ_MAX_LEN 128    //单次允许读取的最大长度

std::string StringToHex(const std::string& data)
{
	const std::string hex = "0123456789ABCDEF";
	std::stringstream ss;

	for (std::string::size_type i = 0; i < data.size(); ++i)
	  ss << hex[(unsigned char)data[i] >> 4] << hex[(unsigned char)data[i] & 0xf];
	return ss.str();
}

std::string HexToStr(const std::string& str)
{
	std::string result;
	for (size_t i = 0; i < str.length(); i += 2)
	{
		std::string byte = str.substr(i, 2);
		char chr = (char)(int)strtol(byte.c_str(), NULL, 16);
		result.push_back(chr);
	}
	return result;
}

ICReaderHandler::ICReaderHandler()
{

}

ICReaderHandler::~ICReaderHandler()
{

}

void ICReaderHandler::SetSockID(int nSockID)
{
	m_nSockID = nSockID;
}

void ICReaderHandler::SetPSAMProtocol(int nPSAMProtocol)
{
	m_nPSAMProtocol = nPSAMProtocol;
}

bool ICReaderHandler::ICReaderPSAMInit(void)
{
	int  nRspLen=0;
	char cRsp[MAX_LEN+1] = {0};
	if(true)
	{
		if(SAM_Reset(&nRspLen, cRsp)==false)
		{
			log_message(ERROR, "PSAM卡复位失败, 卡槽号：%d", m_nSockID);
		}
		else
		{
			log_message(INFO, "PSAM卡复位成功, 卡槽号：%d", m_nSockID);
			//testIsNeedPsamAuth();
		}
	}
	return InitPsamInfo();
}

bool ICReaderHandler::LoadLibrary(string strLibraryPath)
{
	m_libIsLoaded = false;
	m_hLibraryHandle = dlopen(strLibraryPath.c_str(), RTLD_LAZY);
	if(!m_hLibraryHandle)
	{
		log_message(ERROR, "读卡器动态库 [%s] 加载失败", strLibraryPath.c_str());
		return false;
	}
	JT_OpenReader = (FJT_OpenReader) dlsym(m_hLibraryHandle, "JT_OpenReader");
	JT_CloseReader = (FJT_CloseReader) dlsym(m_hLibraryHandle, "JT_CloseReader");
	JT_SetInitPPS = (FJT_SetInitPPS) dlsym(m_hLibraryHandle, "JT_SetInitPPS");
	JT_SetInitTimeOut = (FJT_SetInitTimeOut) dlsym(m_hLibraryHandle, "JT_SetInitTimeOut");
	JT_LEDDisplay = (FJT_LEDDisplay) dlsym(m_hLibraryHandle, "JT_LEDDisplay");
	JT_AudioControl = (FJT_AudioControl) dlsym(m_hLibraryHandle, "JT_AudioControl");
	JT_GetStatus = (FJT_GetStatus) dlsym(m_hLibraryHandle, "JT_GetStatus");
	JT_ReaderVersion = (FJT_ReaderVersion) dlsym(m_hLibraryHandle, "JT_ReaderVersion");
	JT_GetVersion = (FJT_GetVersion) dlsym(m_hLibraryHandle, "JT_GetVersion");
	JT_GetStatusMsg = (FJT_GetStatusMsg) dlsym(m_hLibraryHandle, "JT_GetStatusMsg");
	JT_OpenCard = (FJT_OpenCard) dlsym(m_hLibraryHandle, "JT_OpenCard");
	JT_CloseCard = (FJT_CloseCard) dlsym(m_hLibraryHandle, "JT_CloseCard");
	JT_CPUCommand = (FJT_CPUCommand) dlsym(m_hLibraryHandle, "JT_CPUCommand");
	JT_SamReset = (FJT_SamReset) dlsym(m_hLibraryHandle, "JT_SamReset");
	JT_SamCommand = (FJT_SamCommand) dlsym(m_hLibraryHandle, "JT_SamCommand");
	JT_LoadKey = (FJT_LoadKey) dlsym(m_hLibraryHandle, "JT_LoadKey");
	JT_ReadBlock = (FJT_ReadBlock) dlsym(m_hLibraryHandle, "JT_ReadBlock");
	JT_WriteBlock = (FJT_WriteBlock) dlsym(m_hLibraryHandle, "JT_WriteBlock");
	if(JT_OpenReader == nullptr || JT_CloseReader == nullptr || JT_SetInitPPS == nullptr
				|| JT_SetInitTimeOut == nullptr || JT_LEDDisplay == nullptr || JT_AudioControl == nullptr
				|| JT_GetStatus == nullptr || JT_ReaderVersion == nullptr || JT_GetVersion == nullptr
				|| JT_GetStatusMsg == nullptr || JT_OpenCard == nullptr || JT_CloseCard == nullptr
				|| JT_CPUCommand == nullptr || JT_SamReset == nullptr || JT_SamCommand == nullptr
				|| JT_LoadKey == nullptr || JT_ReadBlock == nullptr || JT_WriteBlock == nullptr)
	{
		log_message(ERROR, "读卡器加载动态库 [%s] 函数不全", strLibraryPath.c_str());
		return false;
	}
	m_libIsLoaded = true;
	log_message(INFO, "读卡器加载动态库 [%s] 成功", strLibraryPath.c_str());
	return true;
}

bool ICReaderHandler::FreeLibrary()
{
	dlclose(m_hLibraryHandle);
	return true;
}

int ICReaderHandler::OpenCard(string& sPhyNo)
{
	if(!m_isInited)
	{
		log_message(ERROR, "读卡器未初始化或者初始化失败");
		return false;
	}
	char cardId[32] = {0};
	char sStatusMsg[256] = {0};
	char Msg[256];
	std::lock_guard<std::mutex> locker(m_mutexCallLib);
	int nOpenRet = JT_OpenCard(m_nReaderHandle, &m_nCardPlace, cardId);
	if(nOpenRet != 0)
	{
		/*
		   JT_GetStatusMsg(nOpenRet, sStatusMsg, sizeof(sStatusMsg));
		   GBK_TO_UTF8(sStatusMsg, Msg);
		   log_message(INFO, "OpenCard返回: %s", Msg);
		*/
	}

	sPhyNo = cardId;
	return nOpenRet;
}

int ICReaderHandler::CloseCard(void)
{
	if(!m_isInited)
	{
		log_message(ERROR, "读卡器未初始化或者初始化失败");
		return false;
	}

	std::lock_guard<std::mutex> locker(m_mutexCallLib);
	int nOpenRet = JT_CloseCard(m_nReaderHandle);
	return nOpenRet;
}

bool ICReaderHandler::OpenReader(int mode, string strUartName)
{
	m_strUartName = strUartName;
	m_isInited = false;
	m_nPSAMProtocol = 0;
	m_nSockID = 1;

	if(!m_libIsLoaded)
	{
		log_message(ERROR, "读卡器动态库未加载或加载失败");
		return false;
	}

	char sUartName[16]={0};
	std::lock_guard<std::mutex> locker(m_mutexCallLib);
	stpcpy(sUartName,m_strUartName.c_str());
	m_nReaderHandle = JT_OpenReader(mode, sUartName);
	if(m_nReaderHandle>0)
	{
		log_message(INFO, "打开读卡器 [%s] 成功，返回值：%d", sUartName, m_nReaderHandle);
		if(JT_GetVersion)
		{
			char sDevDllVersion[31] = {0};
			if(0 == JT_GetVersion(sDevDllVersion, 31))
			  log_message(INFO, "读卡器设备动态库版本: %s", sDevDllVersion);
			else{
				log_message(WARN, "读卡器获取不到设备动态库版本信息");
			}
		}

		if(JT_ReaderVersion)
		{
			char cRDVersion[512]  = {0};
			char cAPIVersion[512] = {0};
			int  nRDVerLen        = sizeof(cRDVersion);
			int  nAPIVerLen       = sizeof(cAPIVersion);
			if(0 == JT_ReaderVersion(m_nReaderHandle, cRDVersion, nRDVerLen, cAPIVersion, nAPIVerLen))
			{
				log_message(INFO, "读卡器设备版本: %s", cRDVersion);
				log_message(INFO, "读卡器接口函数版本信息: %s", cAPIVersion);
			}
			else{
				log_message(WARN, "读卡器获取不到设备版本信息");
			}
		}
		m_isInited = true;
		//JT_AudioControl(m_nReaderHandle, 1, 5);

		return true;
	}
	else
	{
		log_message(ERROR, "打开读卡器[%s]失败，返回值：%d", sUartName, m_nReaderHandle);
	}

	return false;
}

int ICReaderHandler::SAM_Command(const char *sCommand, int nCmdLen, char *sReply, int *nReplylen, char *sSW12)
{
	if(!m_isInited)
	{
		log_message(ERROR, "读卡器未初始化或者初始化失败");
		return EXE_RET_ERR;
	}

	char cRetBuf[READER_MAX_BUFF] = {0};
	int  nRetLen = sizeof(cRetBuf);
	std::lock_guard<std::mutex> locker(m_mutexCallLib);
	int nRet = JT_SamCommand(m_nReaderHandle, m_nSockID, (char*)sCommand, nCmdLen, cRetBuf, &nRetLen);
	if(0 == nRet)
	{
		*nReplylen = nRetLen-4; //后4字符为指令执行状态
		memcpy(sReply, cRetBuf,             nRetLen-4);
		memcpy(sSW12,  cRetBuf+(nRetLen-4), 4);
		if(0 == strcmp(cRetBuf+(nRetLen-4), "9000")) //有些厂家动态库的指令执行结果非9000其返回值也为0，因此加上执行状态的判断
		{
			return EXE_RET_SUCCESS;
		}
		else
		{
			return EXE_RET_FAIL;
		}
	}
	else
	{
		log_message(WARN, "JT_SAMCommand接口返回错误，错误码：%d", nRet);
		if(nRetLen<4)
		{
			log_message(ERROR, "T_SAMCommand接口返回内容小于4字节，异常");
			return EXE_RET_ERR;
		}
		*nReplylen = nRetLen-4; //后4字符为指令执行状态
		memcpy(sReply, cRetBuf,             nRetLen-4);
		memcpy(sSW12,  cRetBuf+(nRetLen-4), 4);
	}

	return EXE_RET_FAIL;
}

int ICReaderHandler::SAM_Reset(int *nLength, char *sReply)
{
	if(!m_isInited)
	{
		log_message(ERROR, "读卡器未初始化或者初始化失败");
		return false;
	}

	int nLen = 0;
	try
	{
		std::lock_guard<std::mutex> locker(m_mutexCallLib);
		if(0 == JT_SamReset(m_nReaderHandle, m_nSockID, m_nPSAMProtocol) ) ////0则代表T=0协议，为1则代表T=1协议
		{
			*nLength = nLen;
			return true;
		}
	}
	catch (exception &e)
	{
		log_message(ERROR, "复位PSAM卡时出现异常，exception: %s", e.what());
	}
	catch (...)
	{
		log_message(ERROR, "复位PSAM卡时出现异常");
	}

	log_message(ERROR, "标准化接口未返回SAM卡复位信息");
	return false;
}

//bool ICReaderHandler::InitPsamInfo()
//{
//    m_sPsamNo = "";
//    m_sPsamRand = "";

//    if(false == m_isInited)
//    {
//        return false;
//    }
//    int           nRspLen;
//    char          cRsp[MAX_LEN+1] = {0};
//    char          csw12[4+1]      = {0};

//    char cCmd[32] = {0};
//    strcpy(cCmd , "00A40000023F00");
//    log_message(INFO, "SAM Command: %s", cCmd);
//    int nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
//    log_message(INFO, "SAM Command SW12: %s", csw12);
//    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
//    {
//        log_message(INFO, "选择SAM卡3F00目录成功: %s", cRsp);
//    }
//    else
//    {
//        log_message(ERROR, "选择SAM卡3F00目录失败");
//        return false;
//    }

//    memset(cCmd,0,sizeof(cCmd));
//    memset(cRsp,0,sizeof(cRsp));
//    memset(csw12,0,sizeof(csw12));
//    unsigned char nP1    = 0x16 | 0x80;
//    sprintf(cCmd,"00B0%02X%02X%02X", nP1, 0, 6);
//    log_message(INFO, "SAM Command: %s", cCmd);
//    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
//    log_message(INFO, "SAM Command SW12: %s", csw12);
//    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
//    {
//        m_strTermNo  = string(cRsp);      //终端编号
//        log_message(INFO, "读取SAM卡0016文件成功: %s", cRsp);
//        log_message(INFO, "卡槽[%d] 终端编号: %s ", m_nSockID, m_strTermNo.c_str());
//    }
//    else
//    {
//        log_message(ERROR, "读取SAM卡0016文件失败");
//        return false;
//    }


//    memset(cCmd,0,sizeof(cCmd));
//    memset(cRsp, 0, sizeof(cRsp));
//    strcpy(cCmd , "00B095000C");
//    memset(cRsp,0,sizeof(cRsp));
//    memset(csw12,0,sizeof(csw12));
//    log_message(INFO, "SAM Command: %s", cCmd);
//    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
//    log_message(INFO, "SAM Command result: %s", cRsp);
//    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
//    {
//        m_sPsamNo = string(cRsp,20);
//        m_sPsamkeyType = string(cRsp + 22,2);
//        m_psamVerNo = stoi(string(cRsp+20,2),0,16);
//        log_message(INFO, "读取SAM卡0015文件成功: %s", cRsp);
//        log_message(INFO, "卡槽[%d] 版本号: %d ", m_nSockID, m_psamVerNo);
//        log_message(INFO, "卡槽[%d] 卡序列号：%s", m_nSockID, m_sPsamNo.c_str());
//        log_message(INFO, "卡槽[%d] 卡秘钥类型：%s", m_nSockID, m_sPsamkeyType.c_str());
//    }
//    else
//    {
//        log_message(ERROR, "读取SAM卡0015文件失败");
//        return false;
//    }

//    if(m_psamVerNo >= 0x05)
//    {
//        memset(cCmd,0,sizeof(cCmd));
//        memset(cRsp, 0, sizeof(cRsp));
//        strcpy(cCmd , "00A4000002DF01");
//        log_message(INFO, "SAM Command: %s", cCmd);
//        nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
//        log_message(INFO, "SAM Command SW12: %s", csw12);
//        if(0 == nRet && strncmp(csw12,"9000",4) == 0)
//        {
//            log_message(INFO, "选择SAM卡DF01目录成功: %s", cRsp);
//        }
//        else
//        {
//            log_message(ERROR, "选择SAM卡DF01目录失败");
//            return false;
//        }

//        memset(cCmd,0,sizeof(cCmd));
//        memset(cRsp, 0, sizeof(cRsp));
//        strcpy(cCmd , "00B097001B");
//        memset(cRsp,0,sizeof(cRsp));
//        memset(csw12,0,sizeof(csw12));
//        log_message(INFO, "SAM Command: %s", cCmd);
//        nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
//        log_message(INFO, "SAM Command SW12: %s", csw12);
//        if(0 == nRet && strncmp(csw12,"9000",4) == 0)
//        {
//            m_sPsamFlag = string(cRsp + 18, 8);
//            m_psam0017Flag = stoi(string(cRsp+50,2),0,16);
//            log_message(INFO, "读取SAM卡0017文件成功: %s", cRsp);
//            log_message(INFO, "卡槽[%d] 应用区域标识：%s", m_nSockID, m_sPsamFlag.c_str());
//            log_message(INFO, "卡槽[%d] 0017文件消费密钥标识：%d", m_nSockID, m_psam0017Flag);
//        }
//        else
//        {
//            log_message(INFO, "读取SAM卡0017文件失败");
//            return false;
//        }
//    }

//    memset(cCmd,0,sizeof(cCmd));
//    memset(cRsp, 0, sizeof(cRsp));
//    strcpy(cCmd , "00A40000023F00");
//    log_message(INFO, "SAM Command: %s", cCmd);
//    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
//    log_message(INFO, "SAM Command result: %s", cRsp);
//    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
//    {

//    }
//    else
//    {
//        return false;
//    }

//    memset(cCmd,0,sizeof(cCmd));
//    memset(cRsp, 0, sizeof(cRsp));
//    strcpy(cCmd , "0084000008");
//    memset(cRsp,0,sizeof(cRsp));
//    memset(csw12,0,sizeof(csw12));
//    log_message(INFO, "SAM Command: %s", cCmd);
//    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
//    log_message(INFO, "SAM Command SW12: %s", csw12);
//    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
//    {
//        m_sPsamRand = string(cRsp,16);
//        log_message(INFO, "获取SAM卡槽[%d] 随机数：%s", m_nSockID, m_sPsamRand.c_str());
//    }
//    else
//    {
//        log_message(ERROR, "获取SAM卡随机数失败");
//        return false;
//    }
//    return true;
//}

bool ICReaderHandler::InitPsamInfo()
{
    m_sPsamNo = "";
    m_sPsamRand = "";

    if(false == m_isInited)
    {
        return false;
    }
    int           nRspLen;
    char          cRsp[MAX_LEN+1] = {0};
    char          csw12[4+1]      = {0};

    char cCmd[32] = {0};
    strcpy(cCmd , "00A40000023F00");
    log_message(INFO, "SAM Command: %s", cCmd);
    int nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
    log_message(INFO, "SAM Command SW12: %s", csw12);
    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
    {
        log_message(INFO, "选择SAM卡3F00目录成功: %s", cRsp);
    }
    else
    {
        log_message(ERROR, "选择SAM卡3F00目录失败");
        return false;
    }

    memset(cCmd,0,sizeof(cCmd));
    memset(cRsp,0,sizeof(cRsp));
    memset(csw12,0,sizeof(csw12));
    unsigned char nP1    = 0x16 | 0x80;
    sprintf(cCmd,"00B0%02X%02X%02X", nP1, 0, 6);
    log_message(INFO, "SAM Command: %s", cCmd);
    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
    log_message(INFO, "SAM Command SW12: %s", csw12);
    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
    {
        m_strTermNo  = string(cRsp);      //终端编号
        log_message(INFO, "读取SAM卡0016文件成功: %s", cRsp);
        log_message(INFO, "卡槽[%d] 终端编号: %s ", m_nSockID, m_strTermNo.c_str());
    }
    else
    {
        log_message(ERROR, "读取SAM卡0016文件失败");
        return false;
    }


    memset(cCmd,0,sizeof(cCmd));
    memset(cRsp, 0, sizeof(cRsp));
    strcpy(cCmd , "00B095000C");
    memset(cRsp,0,sizeof(cRsp));
    memset(csw12,0,sizeof(csw12));
    log_message(INFO, "SAM Command: %s", cCmd);
    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
    log_message(INFO, "SAM Command result: %s", cRsp);
    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
    {
        m_sPsamNo = string(cRsp,20);
        m_sPsamkeyType = string(cRsp + 22,2);
        m_psamVerNo = stoi(string(cRsp+20,2),0,16);
        log_message(INFO, "读取SAM卡0015文件成功: %s", cRsp);
        log_message(INFO, "卡槽[%d] 版本号: %d ", m_nSockID, m_psamVerNo);
        log_message(INFO, "卡槽[%d] 卡序列号：%s", m_nSockID, m_sPsamNo.c_str());
        log_message(INFO, "卡槽[%d] 卡秘钥类型：%s", m_nSockID, m_sPsamkeyType.c_str());
    }
    else
    {
        log_message(ERROR, "读取SAM卡0015文件失败");
        return false;
    }

    memset(cCmd,0,sizeof(cCmd));
    memset(cRsp, 0, sizeof(cRsp));
    strcpy(cCmd , "00A4000002DF01");
    log_message(INFO, "SAM Command: %s", cCmd);
    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
    log_message(INFO, "SAM Command SW12: %s", csw12);
    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
    {
        log_message(INFO, "选择SAM卡DF01目录成功: %s", cRsp);
    }
    else
    {
        log_message(ERROR, "选择SAM卡DF01目录失败");
        return false;
    }

    memset(cCmd,0,sizeof(cCmd));
    memset(cRsp, 0, sizeof(cRsp));
    if(m_psamVerNo >= 0x05)
    {
        strcpy(cCmd , "00B097001B");
    }
    else
    {
        strcpy(cCmd , "00B0970019");
    }
    memset(cRsp,0,sizeof(cRsp));
    memset(csw12,0,sizeof(csw12));
    log_message(INFO, "SAM Command: %s", cCmd);
    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
    log_message(INFO, "SAM Command SW12: %s", csw12);
    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
    {
        log_message(INFO, "读取SAM卡0017文件成功: %s", cRsp);
        m_sPsamFlag = string(cRsp + 18, 8);
        log_message(INFO, "卡槽[%d] 应用区域标识：%s", m_nSockID, m_sPsamFlag.c_str());
        if(m_psamVerNo >= 0x05)
        {
            m_psam0017Flag = stoi(string(cRsp+50,2),0,16);
            log_message(INFO, "卡槽[%d] 0017文件消费密钥标识：%d", m_nSockID, m_psam0017Flag);
        }
    }
    else
    {
        log_message(INFO, "读取SAM卡0017文件失败");
        return false;
    }

    memset(cCmd,0,sizeof(cCmd));
    memset(cRsp, 0, sizeof(cRsp));
    strcpy(cCmd , "00A40000023F00");
    log_message(INFO, "SAM Command: %s", cCmd);
    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
    log_message(INFO, "SAM Command result: %s", cRsp);
    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
    {

    }
    else
    {
        return false;
    }

    memset(cCmd,0,sizeof(cCmd));
    memset(cRsp, 0, sizeof(cRsp));
    strcpy(cCmd , "0084000008");
    memset(cRsp,0,sizeof(cRsp));
    memset(csw12,0,sizeof(csw12));
    log_message(INFO, "SAM Command: %s", cCmd);
    nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
    log_message(INFO, "SAM Command SW12: %s", csw12);
    if(0 == nRet && strncmp(csw12,"9000",4) == 0)
    {
        m_sPsamRand = string(cRsp,16);
        log_message(INFO, "获取SAM卡槽[%d] 随机数：%s", m_nSockID, m_sPsamRand.c_str());
    }
    else
    {
        log_message(ERROR, "获取SAM卡随机数失败");
        return false;
    }
    return true;
}

bool ICReaderHandler::GetPsamAuthInfo(string& sPsamNo, string& sPsamRandom, string& psamVerNo, string& strTermNo, string& sPsamFlag, string& keyType)
{
    if(m_sPsamNo.empty() || m_sPsamRand.empty() || m_strTermNo.empty() || m_sPsamFlag.empty() || m_sPsamkeyType.empty())
//    if(m_sPsamNo.empty() || m_sPsamRand.empty() || m_strTermNo.empty() || m_sPsamkeyType.empty())
	{
        if(m_sPsamNo.empty())
        {
            log_message(ERROR,"m_sPsamNo.empty()");
        }
        if(m_sPsamRand.empty())
        {
            log_message(ERROR,"m_sPsamRand.empty()");
        }
        if(m_strTermNo.empty())
        {
            log_message(ERROR,"m_strTermNo.empty()");
        }
        if(m_sPsamFlag.empty())
        {
            log_message(ERROR,"m_sPsamFlag.empty()");
        }
        if(m_sPsamkeyType.empty())
        {
            log_message(ERROR,"m_sPsamkeyType.empty()");
        }
		log_message(ERROR, "获取PSAM卡状态失败");
		return false;
	}
	char buf[8] = {0};

	sPsamNo = m_sPsamNo;
	sPsamRandom = m_sPsamRand;
	sprintf(buf, "%02X", m_psamVerNo);
	psamVerNo = buf;
	strTermNo = m_strTermNo;
	sPsamFlag = m_sPsamFlag;
	keyType = m_sPsamkeyType;

	return true;
}

bool ICReaderHandler::PsamAuthorize(const char *sAuthData, string& status)
{
	if(false == m_isInited)
	{
		return false;
	}
	int           nRspLen;
	char          cRsp[MAX_LEN+1] = {0};
	char          csw12[4+1]      = {0};

	memset(cRsp,0,sizeof(cRsp));
	memset(csw12,0,sizeof(csw12));
	log_message(INFO, "SAM Command: %s", sAuthData);
	int nRet = SAM_Command(sAuthData, strlen(sAuthData), cRsp, &nRspLen, csw12);
	log_message(INFO, "SAM Command csw12: %s", csw12);
	status = csw12;
	if(0 == nRet && strncmp(csw12,"9000",4) == 0)
	{
		log_message(INFO, "PSAM外部认证成功");
		return true;
	}
	log_message(ERROR, "PSAM外部认证失败，状态码: %s", csw12);
	return false;
}

bool ICReaderHandler::testIsNeedPsamAuth()
{
	int           nRspLen;
	char          cRsp[MAX_LEN+1] = {0};
	char          csw12[4+1]      = {0};

	char cCmd[64] = {0};
	memset(cRsp, 0, sizeof(cRsp));
	strcpy(cCmd , "00A40000023F00");
	log_message(INFO, "SAM Command: %s", cCmd);
	int nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "SAM Command result: %s", cRsp);
	if(0 == nRet && strncmp(csw12,"9000",4) == 0)
	{

	}
	else
	{
		log_message(ERROR, "检查PSAM是否需要授权时选择3F00目录失败，返回需要授权");
		return true;
	}

	memset(cCmd,0,sizeof(cCmd));
	memset(cRsp, 0, sizeof(cRsp));
	strcpy(cCmd , "00A4000002DF01");
	log_message(INFO, "SAM Command: %s", cCmd);
	nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "SAM Command result: %s", cRsp);
	if(0 == nRet && strncmp(csw12,"9000",4) == 0)
	{
		memset(cCmd,0,sizeof(cCmd));
		memset(cRsp, 0, sizeof(cRsp));
		strcpy(cCmd , "801A4844104301000000000001BAFEC4CFBAFEC4CF");
		log_message(INFO, "SAM Command: %s", cCmd);
		nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
		log_message(INFO, "SAM Command result: %s", cRsp);

		if(0 == nRet && strncmp(csw12,"9000",4) == 0)
		{
			log_message(INFO, "检查PSAM是否需要授权时执行密钥分散成功，返回不需要授权");
			return false;
		}
		else
		{
			log_message(INFO, "检查PSAM是否需要授权时执行密钥分散失败，返回需要授权");
			return true;
		}
	}
	else
	{
		log_message(INFO, "检查PSAM是否需要授权时选择DF01目录失败，返回需要授权");
		return true;
	}
}


int ICReaderHandler::CPU_Command(const char *sCommand, int nCmdLen, char *sReply, int *nReplylen, char *sSW12)
{
	if(!m_isInited)
	{
		log_message(ERROR, "读卡器未初始化或者初始化失败");
		return EXE_RET_ERR;
	}

	char cRetBuf[READER_MAX_BUFF] = {0};
	int  nRetLen = sizeof(cRetBuf);
	std::lock_guard<std::mutex> locker(m_mutexCallLib);
	int nRet;
	//log_message(INFO, "JT_CPUCommand: %s", sCommand);
	nRet = JT_CPUCommand(m_nReaderHandle, (char*)sCommand, nCmdLen, cRetBuf, &nRetLen);
	//log_message(INFO, "JT_CPUCommand result: %s", cRetBuf);
	if(0 == nRet)
	{
		*nReplylen = nRetLen-4; //后4字符为指令执行状态
		memcpy(sReply, cRetBuf,             nRetLen-4);
		memcpy(sSW12,  cRetBuf+(nRetLen-4), 4);

		if(0 == strcmp(cRetBuf+(nRetLen-4), "9000")) //有些厂家动态库的指令执行结果非9000其返回值也为0，因此加上执行状态的判断
		{
			return EXE_RET_SUCCESS;
		}
		else
		{
			return EXE_RET_FAIL;
		}
	}
	else
	{
		if(nRetLen<4)
		{
			log_message(ERROR, "JT_CPUCommand接口返回内容小于4字节，异常");
			return EXE_RET_ERR;
		}
		*nReplylen = nRetLen-4; //后4字符为指令执行状态
		memcpy(sReply, cRetBuf,             nRetLen-4);
		memcpy(sSW12,  cRetBuf+(nRetLen-4), 4);
	}

	return EXE_RET_FAIL;
}

bool ICReaderHandler::ChangeSAMCardDir(string dir)
{
	if(!m_isInited)
	{
		log_message(ERROR, "读卡器未初始化或者初始化失败");
		return false;
	}
	int           nRspLen;
	char          cRsp[MAX_LEN+1] = {0};
	char          csw12[4+1]      = {0};

	char cCmd[64] = {0};
	sprintf(cCmd , "00A4000002%4s",dir.c_str());
	log_message(INFO, "SAM Command: %s", cCmd);
	//std::lock_guard<std::mutex> locker(m_mutexCallLib);
	int nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "SAM Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000")==0)
	{
		return true;
	}
	else
	{
		log_message(INFO, "CPU Command csw12: %s", csw12);
		return false;
	}
}

bool ICReaderHandler::SelectSAMFile(string dir, int nFileNo)
{

	if(ChangeSAMCardDir(dir)== false)
	{
		log_message(INFO, "选择SAM%s目录失败", dir.c_str());
		return false;
	}
	else
	{
		char cCmd[8] = {0};
		sprintf(cCmd , "%04X",nFileNo);
		log_message(INFO, "选择SAM%s目录成功", dir.c_str());
		if(ChangeSAMCardDir(string(cCmd)) == false){
			log_message(INFO, "选择SAM%s目录失败", cCmd);
			return false;
		}
		log_message(INFO, "选择SAM%s目录成功", cCmd);
	}
	return true;
}

bool ICReaderHandler::ChangeCPUCardDir(string dir)
{
	if(!m_isInited)
	{
		log_message(ERROR, "读卡器未初始化或者初始化失败");
		return false;
	}
	int           nRspLen;
	char          cRsp[MAX_LEN+1] = {0};
	char          csw12[4+1]      = {0};

	char cCmd[64] = {0};
	sprintf(cCmd , "00A4000002%4s",dir.c_str());
	log_message(INFO, "CPU Command: %s", cCmd);
	//std::lock_guard<std::mutex> locker(m_mutexCallLib);
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000") == 0)
	{
		return true;
	}
	else
	{
		log_message(INFO, "CPU Command csw12: %s", csw12);
		return false;
	}
}

bool ICReaderHandler::SelectCPUFile(string dir, int nFileNo)
{
	if(ChangeCPUCardDir(dir) == false)
	{
		log_message(INFO, "选择卡片%s目录失败", dir.c_str());
		return false;
	}
	else
	{
		char cCmd[8] = {0};
		sprintf(cCmd , "%04X",nFileNo);
		log_message(INFO, "选择卡片%s目录成功", dir.c_str());
		if(ChangeCPUCardDir(string(cCmd)) == false){
			log_message(INFO, "选择卡片%s目录失败", cCmd);
			return false;
		}
		log_message(INFO, "选择卡片%s目录成功", cCmd);
	}
	return true;
}

bool ICReaderHandler::ReadCPCFile(string dir, int nFileNo, int offset, int len, string &content)
{
	log_message(INFO, "ReadCPCFile: %s/%d", dir, nFileNo);
	if(!SelectCPUFile(dir,nFileNo))
	{
		log_message(INFO, "选择文件失败");
		return false;
	}
	int        nOffset       = offset;
	unsigned short       nP1P2;
	char cCmd[64] = {0};
	int           nRspLen;
	char          cRsp[MAX_LEN+1] = {0};
	char          csw12[4+1]      = {0};
	while(1)
	{
		if( nOffset<0 || nOffset >0x7FFF)
		{
			log_message(ERROR, "输入的偏移地址[%d] 超出范围(0~0x7FFF)", nOffset);
			return false;
		}


		nP1P2 = 0x7FFF & nOffset;
		int        nSizeOfRead   = min(len -( nOffset - offset),0x80);      //Le

		memset(cCmd,0,sizeof(cCmd));
		memset(cRsp,0,sizeof(cRsp));
		sprintf(cCmd, "00B0%04X%02X", nP1P2, nSizeOfRead);
		log_message(INFO, "CPU Command: %s", cCmd);
		m_mutexCallLib.lock();
		int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
		m_mutexCallLib.unlock();
		log_message(INFO, "CPU Command cRsp: %s, csw12: %s", cRsp, csw12);

		if(strcmp(csw12,"9000")!=0)
		{
			string nErrType = string(csw12,2);
			if(nErrType == "6C")
			{
				memcpy(cCmd+strlen(cCmd)-2,csw12+2,2);
				memset(cRsp,0,sizeof(cRsp));
				log_message(INFO, "CPU Command: %s", cCmd);
				m_mutexCallLib.lock();
				nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
				m_mutexCallLib.unlock();
				log_message(INFO, "CPU Command cRsp: %s, csw12: %s", cRsp, csw12);
				if(strcmp(csw12,"9000")!=0)
				{
					log_message(ERROR, "指令:[%s] 执行失败，SW12: %s", cCmd, csw12);
					return false;
				}
				else
				{
					log_message(INFO, "指令:[%s] 执行成功， 响应: %s", cCmd, cRsp);
					content += cRsp;
					nOffset += strlen(cRsp)/2;
					break;
				}
			}
			else
			{
				log_message(ERROR, "指令:[%s] 执行失败，SW12: %s", cCmd, csw12);
				return false;
			}
		}
		else
		{
			log_message(INFO, "指令:[%s] 执行成功，响应: %s", cCmd, cRsp);
			content += cRsp;
			nOffset += strlen(cRsp)/2;     //偏移位置：+每次读取字节数
			if(nOffset == len)
			{
				break;
			}
		}
	}

	log_message(INFO, "读取[%d] 文件成功，长度: %d字节，内容：%s", nFileNo, content.length()/2, content.c_str());

	return true;
}

bool ICReaderHandler::ExternAuth()
{
	string sBaseInfo;
	if(false == ReadCPCFile("3F00",0xEF01, 0,30,sBaseInfo))
	{
		log_message(ERROR, "写文件：读取CPC系统信息失败");
		return false;
	}

	string strAreaCode = sBaseInfo.substr(0,8);   //区域代码
	string strCPCID    = sBaseInfo.substr(16,16);  //CPCID
	string strDivFactor = strCPCID + strAreaCode + strAreaCode;   //部省两级分散，第一级发行方前4字节（复制一次）分散，第二级卡号分散


	char cCmd[256] = {0};
	int nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1]      = {0};
	strcpy(cCmd , "0084000008");
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	if(nRet != EXE_RET_SUCCESS)
	{
		log_message(ERROR, "获取CPC卡随机数失败，SW12: %s", csw12);
		return false;
	}

	string strRsp = string(cRsp);
	string sRandHex = strRsp.substr(0,16) + "0000000000000000";
	log_message(INFO, "CPC卡随机数：%s", sRandHex);

	if(false == SelectSAMFile("",0xDF01))
	{
		log_message(ERROR, "打开PSAM卡目录DF01失败");
		return false;
	}

	//801A指令 ：密钥分散
	memset(cCmd,0,sizeof(cCmd));
	memset(cRsp,0,sizeof(cRsp));
	sprintf(cCmd, "801A484410%s", strDivFactor.c_str());
	nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	if(nRet != EXE_RET_SUCCESS)
	{
		log_message(ERROR, "SAM卡指令: %s, 执行失败, SW12: %s", cCmd, csw12);
		return false;
	}

	//80FA指令: 加密随机数
	memset(cCmd,0,sizeof(cCmd));
	memset(cRsp,0,sizeof(cRsp));
	sprintf(cCmd, "80FA000010%s", sRandHex.c_str());
	nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	if(nRet != EXE_RET_SUCCESS)
	{
		log_message(INFO, "SAM卡指令: %s, 执行失败，SW12：%s", cCmd, csw12);
		return false;
	}
	else if(strRsp.length() < 32)
	{
		log_message(ERROR, "加密随机数返回数据长度不足32位");
		return false;
	}


	//对于SM4算法，加密结果为16字节，卡片外部认证指令中认证数据为16字节加密结果前后8字节异或
	//前后8字节异或

	string sBaRand = HexToStr(strRsp.substr(0,32));
	char cRand[16];
	memcpy(cRand,sBaRand.c_str(),16);
	for(int i=0;i<8;++i)
	{
		cRand[i]^=cRand[8+i];
		cRand[8+i] = 0x00;
	}
	string sAuthData = StringToHex(string(cRand,8));
	log_message(INFO, "外部认证数据：%s", sAuthData.c_str());

	memset(cCmd,0,sizeof(cCmd));
	memset(cRsp,0,sizeof(cRsp));
	sprintf(cCmd, "0082000108%s", sAuthData.c_str());
	nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	if(nRet != EXE_RET_SUCCESS)
	{
		log_message(INFO, "外部认证指令: %s, 执行失败，SW12: %s", cCmd, csw12);
		return false;
	}
	log_message(INFO, "外部认证成功");
	return true;

}

bool ICReaderHandler::WriteCPCFile(string dir, int nFileNo, int offset, int len, string content)
{
	char cCmd[READER_MAX_BUFF] = {0};
	int  nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1]      = {0};

	int  iLen;
	int  iRet;
	unsigned short nP1P2;

	if(content.length()%2 !=0){
		log_message(INFO, "写文件：写入数据字符长度不为2的整数倍");
		return false;
	}


	if(false == SelectCPUFile(dir,nFileNo))
	{
		log_message(INFO, "选择文件失败");
		return false;
	}

	// 文件多次写入
	log_message(INFO, "开始写入：%s", content.c_str());
	int CmdMaxLen = 120*2;
	int nContentLen  = content.length();
	int nSendTimes = nContentLen/CmdMaxLen + ((nContentLen%CmdMaxLen==0)?0:1) ;
	string sWriteData;
	for(int i=0; i<nSendTimes;i++)
	{
		//写入数据长度大于CmdMaxLen的分多次
		int nCmdLen = (i==nSendTimes-1)? (nContentLen-CmdMaxLen*i) : CmdMaxLen ;
		int nP1P2 = 0x7FFF & (i*(CmdMaxLen/2)+offset);      //偏移
		sWriteData = content.substr(i*CmdMaxLen,nCmdLen);

		memset(cCmd,0,sizeof(cCmd));
		memset(cRsp,0,sizeof(cRsp));
		sprintf(cCmd, "00D6%04X%02X%s", nP1P2,nCmdLen/2,sWriteData.c_str());
		int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
		if(nRet != EXE_RET_SUCCESS)
		{
			log_message(ERROR, "写文件指令: %s, 执行失败，SW12：%s", cCmd, csw12);
			return false;
		}
	}

	return true;
}

bool ICReaderHandler::ReadETC0002File(string &content)
{
	/*if(!ChangeCPUCardDir("1001"))
	  {
	  return false;
	  }*/

	char cCmd[256] = {0};
	int nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1]      = {0};
	strcpy(cCmd , "805C000204");

	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command SW12: %s", csw12);

	if(nRet == EXE_RET_SUCCESS)
	{
		log_message(INFO, "读取0002文件成功: %s", cRsp);
		content = string(cRsp);
		return true;
	}
	else
	{
		log_message(INFO, "读取0002文件失败");
		return false;
	}
}

bool ICReaderHandler::ReadETC0015File(int offset, int len, string &content)
{
	/*if(!ChangeCPUCardDir("1001"))
	  {
	  return false;
	  }*/

	char cCmd[256] = {0};
	int  nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1] = {0};
	int nReadLen = len;


	unsigned char nP1    = 0x15 | 0x80;
	sprintf(cCmd,"00B0%02X%02X%02X", nP1, offset, len);

	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command SW12: %s", csw12);
	if(strcmp(csw12,"9000") == 0)
	{
		content = string(cRsp,nRspLen);
		m_ETCType = string(cRsp + 16, 2);
		log_message(INFO, "读取0015文件成功: %s", cRsp);
		return true;
	}
	else
	{
		log_message(INFO, "读取0015文件失败");
		return false;
	}
}

bool ICReaderHandler::ReadETC0019File(int offset, int len, string &content)
{
	/*if(!ChangeCPUCardDir("1001"))
	  {
	  return false;
	  }*/

	char cCmd[256] = {0};
	int  nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1] = {0};
	int nReadLen = len;


	unsigned char nP2    = 0x19 << 3 | 0x04;
	sprintf(cCmd,"00B201%02X%02X", nP2, len);

	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command SW12: %s", csw12);

	if(strcmp(csw12,"9000")==0)
	{
		content = string(cRsp,nRspLen);
		log_message(INFO, "读取0019文件成功: %s", cRsp);
		return true;
	}
	else
	{
		log_message(INFO, "读取0019文件失败");
		return false;
	}
}
/*"yyyyMMddHHmmss"*/
bool ICReaderHandler::CardConsume(char SFI, unsigned int money, string sTransTime, string content, map<string, string> &retinfo)
{
	/*if(!GetCardBaseInfo())
	  {
	  return false;
	  }*/

	if(!ChangeCPUCardDir(string("1001")))
	{
		log_message(INFO, "选择ETC1001文件失败");
		return false;
	}
	log_message(INFO, "选择ETC1001文件成功");

	string strFile0015;
	if(!ReadETC0015File(0,43,strFile0015))
	{
		return false;
	}

	string strCardIssuer = strFile0015.substr(0, 16);   //卡片发行方标识
	string strCardVerNo  = strFile0015.substr(18,2);    //卡片版本号
	string strCardNet    = strFile0015.substr(20,4);    //卡片网络编码
    string strCardNo     = strFile0015.substr(24,16);   //卡片编码
    string strCardNoTotal = strFile0015.substr(20,20);   //卡号
//    string strCardNo     = "05576EF7";   //卡片编码
    log_message(INFO,"strCardIssuer =%s",strCardIssuer.c_str());
    log_message(INFO,"strCardVerNo =%s",strCardVerNo.c_str());
    log_message(INFO,"strCardNet =%s",strCardNet.c_str());
    log_message(INFO,"strCardNo =%s",strCardNo.c_str());
	int  nWriteLen = content.length()/2;
	int  nTradeType;     //交易类型

	if( nWriteLen<3 || content.substr(4,2) != "00")
	{
		log_message(ERROR, "复合交易缓存数据内容: %s, 格式异常(长度、锁定标识等)", content.c_str());
		return false;
	}

	int nKeyFlag = 1;
	int nCardVerNo = stoi(strCardVerNo.c_str(),0,16);
	if(nCardVerNo >= 0x50 && nCardVerNo != 0xFF)
	{
		if(m_psamVerNo < 0x05)
		{
			log_message(ERROR, "非国密PSAM，不支持消费国密CPU卡");
			return false;
		}
		if(m_psam0017Flag > 0)
		{
			nKeyFlag = m_psam0017Flag;
		}
	}
	else
	{

		if(m_psamVerNo >= 0x05)
		{
			if(m_psam0017Flag > 0)
			{
				nKeyFlag = m_psam0017Flag & 0x0F;
			}
		}
	}

	string sTermNo = m_strTermNo;

	char cCmd[256] = {0};
	int  nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1] = {0};


	//卡片(复合)消费初始化
	sprintf(cCmd, "805003020B%02X%08X%12s0F", nKeyFlag, money, sTermNo.c_str());
	nTradeType = 0x09;

	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000")!=0)
	{
		log_message(ERROR, "复合消费初始化失败, SW12: %s", csw12);
		return false;
	}
	log_message(INFO, "复合消费初始化成功, 金额%d分", money);
	if(!SelectSAMFile("3F00",0xDF01))
	{
		return false;
	}

	char cKeyVer[4]={0};
	sprintf(cKeyVer,"%02X",nKeyFlag);
	string strRsp = string(cRsp);
	string strSerial = strRsp.substr(8, 4); //交易序号
	string strKeyVer = string(cKeyVer);		//密钥版本
    log_message(INFO,"strKeyVer =%s",strKeyVer.c_str());
	string strAlgTag = strRsp.substr(20,2); //算法标识
	string strRandom = strRsp.substr(22,8); //伪随机数
    log_message(INFO,"strRandom =%s",strRandom.c_str());
    log_message(INFO,"strSerial =%s",strSerial.c_str());
    log_message(INFO,"money =%d",money);
    log_message(INFO,"nTradeType =%d",nTradeType);
    log_message(INFO,"sTransTime =%s",sTransTime.c_str());
    log_message(INFO,"strKeyVer =%s",strKeyVer.c_str());
    log_message(INFO,"strAlgTag =%s",strAlgTag.c_str());
    log_message(INFO,"strCardNo =%s",strCardNo.c_str());
	memset(cCmd,0,sizeof(cCmd));
	//PSAM卡计算MAC1
	sprintf(cCmd,"8070000024%8s%4s%08X%02X%14s%2s%2s%16s%16s",
				strRandom.c_str(),  //伪随机数
				strSerial.c_str(),  //交易序号
				money,                           //交易金额
				nTradeType,                      //交易类型
                sTransTime.substr(0,14).c_str(), //交易时间
				strKeyVer.c_str(),  //密钥版本
				strAlgTag.c_str(),  //算法标识
				strCardNo.c_str(),//用户卡号
				(strCardIssuer.substr(0,8)+strCardIssuer.substr(0,8)).c_str() //发行方
		   );
	memset(cRsp,0,sizeof(cRsp));
	memset(csw12,0,sizeof(csw12));
	log_message(INFO, "SAM Command cCmd: %s", cCmd);
	nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "SAM Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000")!=0)
	{
		log_message(ERROR, "计算MAC1失败, SW12: %s", csw12);
		return false;
	}

	strRsp = string(cRsp);
	string strTermTradeSer = strRsp.substr(0,8); //终端交易序号
	string strMAC1         = strRsp.substr(8,8); //MAC1码
	log_message(INFO, "MAC1码: %s", strMAC1.c_str());
	//卡片消费
	//若是复合消费，更新复合数据缓存
	unsigned char  P2 = SFI << 3 | 0x00;

	memset(cCmd,0,sizeof(cCmd));
	sprintf(cCmd, "80DC%2s%02X%02X%s",content.substr(0,2).c_str(),P2,nWriteLen,content.c_str());
	//sprintf(cCmd, "%s", "80DCAAC82BAA290000000000000000000000040000000000000000000000000000000000000000000000000000000000");
	memset(cRsp,0,sizeof(cRsp));
	memset(csw12,0,sizeof(csw12));
	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command SW12: %s", csw12);
	if(strcmp(csw12,"9000") != 0)
	{
		log_message(ERROR, "清0019文件失败, SW12: %s", csw12);
		return false;
	}
	log_message(INFO, "清0019文件信息");

	memset(cCmd,0,sizeof(cCmd));
	sprintf(cCmd, "805401000F%8s%14s%8s08",
				strTermTradeSer.c_str(),                 //终端交易序号
                sTransTime.substr(0,14).c_str(), //交易时间
				strMAC1.c_str());                        //MAC1码

	memset(cRsp,0,sizeof(cRsp));
	memset(csw12,0,sizeof(csw12));
	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000")!=0)
	{
		log_message(ERROR, "ETC消费失败, SW12: %s", csw12);
		return false;
	}
	strRsp = string(cRsp);
	string strTAC   = strRsp.substr(0,8); //TAC码
	string strMAC2  = strRsp.substr(8,8); //MAC2码
	log_message(INFO, "TAC码：%s", strTAC.c_str());
	log_message(INFO, "MAC2码：%s", strMAC2.c_str());

	//PSAM卡验证MAC2
	memset(cCmd,0,sizeof(cCmd));
	sprintf(cCmd,"8072000004%8s", strMAC2.c_str());
	memset(cRsp,0,sizeof(cRsp));
	memset(csw12,0,sizeof(csw12));
	log_message(INFO, "SAM Command cCmd: %s", cCmd);
	nRet = SAM_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "SAM Command SW12: %s", csw12);
	if(strcmp(csw12,"9000")!=0)
	{
		log_message(ERROR, "验证MAC2失败, SW12: %s", csw12);
		return false;
	}
	log_message(INFO, "验证MAC2成功");
	JT_AudioControl(m_nReaderHandle, 1, 5);

	/*
	   if(!ChangeCPUCardDir(string("3F00")))
	   {
	   log_message(INFO, "选择ETC3F00文件失败");
	   return false;
	   }
	   log_message(INFO, "选择ETC3F00文件成功");
	   */
	/**读余额**/
	strcpy(cCmd, "805C000204");
	memset(cRsp,0,sizeof(cRsp));
	memset(csw12,0,sizeof(csw12));
	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command csw12: %s", csw12);
	if(strcmp(csw12,"9000") != 0)
	{
		log_message(ERROR, "读余额失败");
	}else{
		log_message(INFO, "读余额成功: %s", cRsp);
	}

	string balance = cRsp;

    // 使用 std::stoi 进行十六进制到十进制的转换
    unsigned int balanceTran = std::stoul(balance, nullptr, 16);
    // 将整数转换回字符串
     std::string balanceStr = std::to_string(balanceTran);
    log_message(INFO,"交易后余额（十进制）:%d",balanceTran);
    log_message(INFO,"交易后余额（字符串）:%s",balanceStr.c_str());
	int nStrSerial = stoi(strSerial,0,16);
	int etcType = stoi(m_ETCType,0,16);
	char cStrSerial[8] = {0};
	sprintf(cStrSerial,"%04X", nStrSerial+1); //交易序号加1后返回
											  //返回交易相关信息
    retinfo["psamTerminalNo"] = m_strTermNo;
    retinfo["cpuCardSnNo"] = string(strCardNoTotal);
	retinfo["psamTerminalTransNo"] = strTermTradeSer;
	retinfo["cpuCardTransNo"] = string(cStrSerial);
	retinfo["etcCardType"] = to_string(etcType - 0x15);
    retinfo["cardBalance"] = balanceStr;
	retinfo["Tac"]           = strTAC;

	log_message(INFO, "PSAM交易序号：%s", strTermTradeSer.c_str());
	log_message(INFO, "ETC卡交易序号：%s", cStrSerial);
	log_message(INFO, "ETC卡类型：%s", retinfo["etcCardType"].c_str());
    log_message(INFO, "交易后余额：%d", balanceTran);
	log_message(INFO, "交易TAC码：%s", strTAC.c_str());

	return true;
}

bool ICReaderHandler::RefetchETCTAC(char SFI, unsigned int money, string sTransTime, string content, map<string, string> &retinfo)
{
	/*if(!GetCardBaseInfo())
	  {
	  return false;
	  }*/

	if(!ChangeCPUCardDir(string("1001")))
	{
		log_message(INFO, "选择ETC1001文件失败");
		return false;
	}
	log_message(INFO, "选择ETC1001文件成功");

	string strFile0015;
	if(!ReadETC0015File(0,43,strFile0015))
	{
		return false;
	}

	string strCardIssuer = strFile0015.substr(0, 16);   //卡片发行方标识
	string strCardVerNo  = strFile0015.substr(18,2);    //卡片版本号
	string strCardNet    = strFile0015.substr(20,4);    //卡片网络编码
	string strCardNo     = strFile0015.substr(24,16);   //卡片编码



	int  nWriteLen = content.length()/2;
	int  nTradeType;     //交易类型

	if( nWriteLen<3 || content.substr(4,2) != "00")
	{
		log_message(ERROR, "复合交易缓存数据内容: %s, 格式异常(长度、锁定标识等)", content.c_str());
		return false;
	}

	int nKeyFlag = 1;
	int nCardVerNo = stoi(strCardVerNo.c_str(),0,16);
	if(nCardVerNo >= 0x50 && nCardVerNo != 0xFF)
	{
		if(m_psamVerNo < 0x05)
		{
			log_message(ERROR, "非国密PSAM，不支持消费国密CPU卡");
			return false;
		}
		if(m_psam0017Flag > 0)
		{
			nKeyFlag = m_psam0017Flag;
		}
	}
	else
	{
		if(m_psamVerNo >= 0x05)
		{
			if(m_psam0017Flag > 0)
			{
				nKeyFlag = m_psam0017Flag & 0x0F;
			}
		}
	}

	string sTermNo = m_strTermNo;

	char cCmd[256] = {0};
	int  nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1] = {0};


	//卡片(复合)消费初始化
	sprintf(cCmd, "805003020B%02X%08X%12s0F", nKeyFlag, money, sTermNo.c_str());
	nTradeType = 0x09;

	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000")!=0)
	{
		log_message(ERROR, "复合消费初始化失败, SW12: %s", csw12);
		return false;
	}
	log_message(INFO, "复合消费初始化成功, 金额%d分", money);
	if(!SelectSAMFile("3F00",0xDF01))
	{
		return false;
	}

	char cKeyVer[4]={0};
	sprintf(cKeyVer,"%02X",nKeyFlag);
	string strRsp = string(cRsp);
	string strSerial = strRsp.substr(8, 4); //交易序号
	string strKeyVer = string(cKeyVer);		//密钥版本
	string strAlgTag = strRsp.substr(20,2); //算法标识
	string strRandom = strRsp.substr(22,8); //伪随机数

	/**重取TAC码**/
	memset(cCmd, 0, sizeof(cCmd));
	memset(cRsp, 0, sizeof(cRsp));

	sprintf(cCmd, "805A000902%04X08", stoi(strSerial,0,16));

	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000")!=0)
	{
		log_message(ERROR, "重取TAC码失败, SW12: %s", csw12);
		return false;
	}
	strRsp = string(cRsp);
	string strTAC   = strRsp.substr(8, 8); //TAC码
										   //返回交易相关信息
	retinfo["Tac"]           = strTAC;

	log_message(INFO, "重取TAC码：%s", strTAC.c_str());

	return true;
}

bool ICReaderHandler::WriteETCFile(char SFI, unsigned int money, string sTransTime, string content, map<string, string> &retinfo)
{
	/*if(!GetCardBaseInfo())
	  {
	  return false;
	  }*/

	if(!ChangeCPUCardDir(string("1001")))
	{
		log_message(INFO, "选择ETC1001文件失败");
		return false;
	}
	log_message(INFO, "选择ETC1001文件成功");

	string strFile0015;
	if(!ReadETC0015File(0,43,strFile0015))
	{
		return false;
	}

	string strCardIssuer = strFile0015.substr(0, 16);   //卡片发行方标识
	string strCardVerNo  = strFile0015.substr(18,2);    //卡片版本号
	string strCardNet    = strFile0015.substr(20,4);    //卡片网络编码
	string strCardNo     = strFile0015.substr(24,16);   //卡片编码



	int  nWriteLen = content.length()/2;
	int  nTradeType;     //交易类型

	if( nWriteLen<3 || content.substr(4,2) != "00")
	{
		log_message(ERROR, "复合交易缓存数据内容: %s, 格式异常(长度、锁定标识等)", content.c_str());
		return false;
	}

	int nKeyFlag = 1;
	int nCardVerNo = stoi(strCardVerNo.c_str(),0,16);
	if(nCardVerNo >= 0x50 && nCardVerNo != 0xFF)
	{
		if(m_psamVerNo < 0x05)
		{
			log_message(ERROR, "非国密PSAM，不支持消费国密CPU卡");
			return false;
		}
		if(m_psam0017Flag > 0)
		{
			nKeyFlag = m_psam0017Flag;
		}
	}
	else
	{
		if(m_psamVerNo >= 0x05)
		{
			if(m_psam0017Flag > 0)
			{
				nKeyFlag = m_psam0017Flag & 0x0F;
			}
		}
	}

	string sTermNo = m_strTermNo;

	char cCmd[256] = {0};
	int  nRspLen;
	char cRsp[MAX_LEN+1] = {0};
	char csw12[4+1] = {0};


	//卡片(复合)消费初始化
	sprintf(cCmd, "805003020B%02X%08X%12s0F", nKeyFlag, money, sTermNo.c_str());
	nTradeType = 0x09;

	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	int nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command cRsp: %s", cRsp);
	if(strcmp(csw12,"9000")!=0)
	{
		log_message(ERROR, "复合消费初始化失败, SW12: %s", csw12);
		return false;
	}
	log_message(INFO, "复合消费初始化成功, 金额%d分", money);
	if(!SelectSAMFile("3F00",0xDF01))
	{
		return false;
	}

	char cKeyVer[4]={0};
	sprintf(cKeyVer,"%02X",nKeyFlag);
	string strRsp = string(cRsp);
	string strSerial = strRsp.substr(8, 4); //交易序号
	string strKeyVer = string(cKeyVer);		//密钥版本
	string strAlgTag = strRsp.substr(20,2); //算法标识
	string strRandom = strRsp.substr(22,8); //伪随机数

	unsigned char  P2 = SFI << 3 | 0x00;

	memset(cCmd,0,sizeof(cCmd));
	sprintf(cCmd, "80DC%2s%02X%02X%s",content.substr(0,2).c_str(),P2,nWriteLen,content.c_str());

	memset(cRsp,0,sizeof(cRsp));
	memset(csw12,0,sizeof(csw12));
	log_message(INFO, "CPU Command cCmd: %s", cCmd);
	nRet = CPU_Command(cCmd, strlen(cCmd), cRsp, &nRspLen, csw12);
	log_message(INFO, "CPU Command SW12: %s", csw12);
	if(strcmp(csw12,"9000") != 0)
	{
		log_message(ERROR, "清0019文件失败, SW12: %s", csw12);
		return false;
	}
	log_message(INFO, "清0019文件信息成功");


	//返回交易相关信息
	retinfo["PsamCode"]      = m_strTermNo;

	log_message(INFO, "PSAM卡终端号：%s", m_strTermNo.c_str());

	return true;
}
