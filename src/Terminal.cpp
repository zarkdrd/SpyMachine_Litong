/*************************************************************************
	> File Name: src/Terminal.cpp
	> Author: ARTC
	> Descripttion:
	> Created Time: 2023-10-16
 ************************************************************************/
#include <string>
#include "Terminal.h"
#include "SpyMachine.h"
#include "Log_Message.h"

bool SpyMachine::PostRequest(struct postData *Data, string &resultStr)
{
	try
	{
		// 指定服务器地址和访问路径
		//        std::string path = "/special/device/service?sign=";
		std::string path = "/special/device/service";
		Poco::URI uri;
		uri.setScheme("http");
		uri.setHost(RemoteHost);
		uri.setPort(RemotePort);
		//        uri.setPath(path + Data->sign);
		uri.setPath(path);
		uri.setQuery("sign=" + Data->sign);
		// 打印日志
		std::cout << "Generated URI: " << uri.toString() << std::endl;
		// 定义客户端
		Poco::Net::HTTPClientSession *http_session = new Poco::Net::HTTPClientSession();
		http_session->setHost(uri.getHost());
		http_session->setPort(uri.getPort());
		http_session->setKeepAlive(true);
		// 定义POST请求
		Poco::Net::HTTPRequest request(Poco::Net::HTTPRequest::HTTP_POST, uri.getPathAndQuery(), Poco::Net::HTTPMessage::HTTP_1_1);
		request.add("Accept", "application/json");
		request.add("Content-type", "application/json;charset=UTF-8");
		request.add("channel", Data->channel);
		request.add("deviceId", Data->deviceId);
		request.add("timestamp", Data->timestamp);
		request.add("token", Data->token);
		request.setExpectContinue(true);
		request.add("Connection", "Keep-Alive");

		request.setContentLength(Data->body.length());
		/**超时5s设置**/
		Poco::Timespan timeout(5000000);
		http_session->setTimeout(timeout);

		http_session->sendRequest(request) << Data->body;

		Poco::Net::HTTPResponse response;
		std::istream &streamIn = http_session->receiveResponse(response);

		if (response.getStatus() != Poco::Net::HTTPResponse::HTTP_OK)
		{
			delete http_session;
			http_session = nullptr;
			log_message(ERROR, "Http 校验返回结果错误: %d", response.getStatus());
			return false;
		}

		std::ostringstream responseStream;
		Poco::StreamCopier::copyStream(streamIn, responseStream);
		resultStr = responseStream.str();

		delete http_session;
		http_session = nullptr;
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "Http Post出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "Http Post出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "Http Post出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequest001(void)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("sendTime", GetchrLocaltimeSec1());
	bodyObj.set("cmdType", "001");
	bodyObj.set("deviceId", deviceId);
	std::ostringstream body;
	bodyObj.stringify(body);

	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅应答: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();
		if (errorCode != "0000")
		{
			string errorMsg = object->get("errorMsg").toString();
			log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
			return false;
		}
		// deviceId = object->get("deviceId").toString();
		areaId = object->get("areaId").toString();
		laneId = object->get("laneId").toString();
		provinceId = object->get("provinceId").toString();
		sectionId = object->get("sectionId").toString();
		stationId = object->get("stationId").toString();
		stationName = object->get("stationName").toString();
		// 这里增加校时
		string sysTimeStr = object->get("sysTime").toString(); // 获取sysTime字符串
		struct tm timeStruct = {};

		// 使用 sscanf 手动解析时间字符串
		int year, month, day, hour, minute, second;
		int ret = sscanf(sysTimeStr.c_str(), "%4d-%2d-%2d %2d:%2d:%2d",
						 &year, &month, &day, &hour, &minute, &second);
		if (ret != 6)
		{
			log_message(ERROR, "解析 sysTime 字符串失败: %s", sysTimeStr.c_str());
			return false;
		}

		// 填充 tm 结构
		timeStruct.tm_year = year - 1900; // tm_year 是从1900年开始计算的
		timeStruct.tm_mon = month - 1;	  // tm_mon 是从0开始的
		timeStruct.tm_mday = day;
		timeStruct.tm_hour = hour;
		timeStruct.tm_min = minute;
		timeStruct.tm_sec = second;
		timeStruct.tm_isdst = -1; // 自动判断是否夏令时

		// 将 tm 结构转换为 time_t（秒级时间戳）
		time_t rawTime = mktime(&timeStruct);
		if (rawTime == -1)
		{
			log_message(ERROR, "将 sysTime 转换为时间戳失败: %s", sysTimeStr.c_str());
			return false;
		}

		// 设置系统时间
		struct timeval tv;
		tv.tv_sec = rawTime;
		tv.tv_usec = 0; // 微秒设为0
		if (settimeofday(&tv, nullptr) != 0)
		{
			perror("settimeofday");
			log_message(ERROR, "设置系统时间失败");
			return false;
		}

		log_message(INFO, "系统时间已设置为: %s", sysTimeStr.c_str());

		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequest003(class ICReader *ICReader)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("sendTime", GetchrLocaltimeSec1());
	bodyObj.set("cmdType", "003");
	bodyObj.set("deviceId", deviceId);
	bodyObj.set("terminalNo", ICReader->terminalNo);
	bodyObj.set("psamNo", ICReader->psamNo);
	bodyObj.set("psamVersion", ICReader->psamVersion);
	bodyObj.set("keyType", ICReader->keyType);
	// bodyObj.set("areaCode", ICReader->areaCode);
	bodyObj.set("areaCode", "04040001");
	bodyObj.set("random", ICReader->random);
	std::ostringstream body;
	bodyObj.stringify(body);
	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();

		if (errorCode != "0000")
		{
			string errorMsg = object->get("errorMsg").toString();
			if (errorCode == "-1" && errorMsg == "国标卡")
			{
				log_message(INFO, "此国标卡无需授权");
			}
			else
			{
				log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
				return false;
			}
		}
		// deviceId = object->get("deviceId").toString();
		ICReader->psamNo = object->get("psamNo").toString();
		ICReader->authInstruction = object->get("authInstruction").toString();
		ICReader->authListNo = object->get("authListNo").toString();
		ICReader->authType = object->get("authType").toString();
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequest004(class ICReader *ICReader)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("sendTime", GetchrLocaltimeSec1());
	bodyObj.set("cmdType", "004");
	bodyObj.set("deviceId", deviceId);
	bodyObj.set("authResult", ICReader->authResult);
	bodyObj.set("psamNo", ICReader->psamNo);
	bodyObj.set("msgCode", ICReader->msgCode);
	bodyObj.set("authListNo", ICReader->authListNo);

	std::ostringstream body;
	bodyObj.stringify(body);

	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅应答: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();
		if (errorCode != "0000")
		{
			if (errorCode == "-100")
			{
				log_message(INFO, "PSAM无需授权");
				return true;
			}
			else
			{
				string errorMsg = object->get("errorMsg").toString();
				log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
				return false;
			}
		}
		// deviceId = object->get("deviceId").toString();
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequest006(class ICReader *ICReader)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("cmdType", "006");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("deviceId", deviceId);
	bodyObj.set("exListId", exListId);
	bodyObj.set("card0015", ICReader->card0015);
	bodyObj.set("card0019", ICReader->card0019);
	bodyObj.set("card0002", ICReader->card0002);
	std::ostringstream body;
	bodyObj.stringify(body);

	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅应答: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();
		if (errorCode != "0000")
		{
			string errorMsg = object->get("errorMsg").toString();
			log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
			return false;
		}
		// deviceId = object->get("deviceId").toString();
		// specialEventNo = object->get("specialEventNo").toString();
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequest008(class ICReader *ICReader)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("cmdType", "008");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("deviceId", deviceId);

	bodyObj.set("payMethod", payMethod);
	bodyObj.set("payResult", payResult);

	if (payMethod == "1")
	{
		bodyObj.set("psamTerminalNo", ICReader->psamTerminalNo);
		bodyObj.set("psamTerminalTransNo", ICReader->psamTerminalTransNo);
		bodyObj.set("cpuCardTransNo", ICReader->cpuCardTransNo);
		bodyObj.set("cpuCardSnNo", ICReader->cpuCardSnNo);
		bodyObj.set("etcCardType", ICReader->etcCardType);
		bodyObj.set("cardBalance", ICReader->cardBalance);
		bodyObj.set("tac", ICReader->tac);
	}
	else
	{
		if (!qrCode.empty() && qrCode.back() == '\r')
		{
			qrCode.pop_back(); // 删除最后一个字符
		}
		bodyObj.set("qrCode", qrCode);
	}
	bodyObj.set("exListId", exListId);
	std::ostringstream body;
	bodyObj.stringify(body);

	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅应答: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();
		if (errorCode != "0000")
		{
			string errorMsg = object->get("errorMsg").toString();
			log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
			return false;
		}
		// deviceId = object->get("deviceId").toString();
		// specialEventNo = object->get("specialEventNo").toString();
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequest013(class ICReader *ICReader)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("cmdType", "013");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("deviceId", deviceId);
	bodyObj.set("cardMethod", cardMethod);
	bodyObj.set("executeResult", ICReader->executeResult);
	bodyObj.set("psamTerminalNo", ICReader->psamTerminalNo);
	bodyObj.set("psamTerminalTransNo", ICReader->psamTerminalTransNo);
	bodyObj.set("cpuCardTransNo", ICReader->cpuCardTransNo);
	bodyObj.set("cpuCardSnNo", ICReader->cpuCardSnNo);
	bodyObj.set("tac", ICReader->tac);
	bodyObj.set("exListId", exListId);
	std::ostringstream body;
	bodyObj.stringify(body);

	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅应答: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();
		if (errorCode != "0000")
		{
			string errorMsg = object->get("errorMsg").toString();
			log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
			return false;
		}
		// deviceId = object->get("deviceId").toString();
		// specialEventNo = object->get("specialEventNo").toString();
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequest014(void)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("cmdType", "014");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("deviceId", deviceId);
	std::ostringstream body;
	bodyObj.stringify(body);

	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅应答: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();
		if (errorCode != "0000")
		{
			string errorMsg = object->get("errorMsg").toString();
			log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
			return false;
		}
		// deviceId = object->get("deviceId").toString();
		// specialEventNo = object->get("specialEventNo").toString();
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}

bool SpyMachine::PostRequestHeartBit(void)
{
	string resultStr;
	struct postData Data;

	Poco::JSON::Object bodyObj;
	bodyObj.set("cmdType", "018");
	bodyObj.set("deviceId", deviceId);
	bodyObj.set("status", "1");
	bodyObj.set("version", "202502111230");

	std::ostringstream body;
	bodyObj.stringify(body);

	Data.body = body.str();
	Data.channel = CHANNEL;
	Data.deviceId = deviceId;
	Data.timestamp = GetchrLocaltimeSec();
	Data.token = getTerminalHeaderToken(Data.channel, Data.deviceId, Data.timestamp);
	Data.sign = getTerminalContentToken(Data.channel, Data.deviceId, Data.timestamp, Data.body);

	log_message(INFO, "特情终端请求: %s", Data.body.c_str());
	if (PostRequest(&Data, resultStr) == false)
	{
		return false;
	}
	log_message(INFO, "云上收费厅应答: %s", resultStr.c_str());

	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(resultStr).extract<Poco::JSON::Object::Ptr>();
	try
	{
		string errorCode = object->get("errorCode").toString();
		if (errorCode != "0000")
		{
			string errorMsg = object->get("errorMsg").toString();
			log_message(ERROR, "PostRequest 状态错误: [errorCode] = %s, [errorMsg] = %s", errorCode.c_str(), errorMsg.c_str());
			return false;
		}
		return true;
	}
	catch (Poco::Exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception &exc)
	{
		log_message(ERROR, "解析JSON数据出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "解析JSON数据出错: 未知错误类型");
	}

	return false;
}
