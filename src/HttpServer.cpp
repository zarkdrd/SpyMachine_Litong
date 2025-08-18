/*************************************************************************
    > File Name: HttpServer.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-08
 ************************************************************************/

#include "HttpServer.h"

#include <iostream>
#include <fstream>
#include <string>
#include <iterator>
#include <cstring>

#include "Log_Message.h"

using Poco::Net::HTTPServerParams;

using std::string;

HttpServer::HttpServer()
{
	m_ServerPort = 0;
	m_HTTPServer = nullptr;
}

HttpServer::~HttpServer()
{
}

string HttpServer::GetchrLocaltimeMs(void)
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

	return local_time;
}

string HttpServer::GetchrLocaltimeSec1(void)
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

    return local_time;
}
std::string HttpServer::GetchrLocaltimeSec(void)
{
    char local_time[20] = {0};  // yyyyMMddHHmmssSSS 共 17 位 + 终止符

    struct timeval m_tv;
    gettimeofday(&m_tv, NULL);

    struct tm tmlocal;
    localtime_r(&m_tv.tv_sec, &tmlocal);  // 线程安全的时间转换
    // 格式化年月日时分秒
    snprintf(local_time, sizeof(local_time), "%04d%02d%02d%02d%02d%02d%03ld",
             tmlocal.tm_year + 1900, tmlocal.tm_mon + 1, tmlocal.tm_mday,
             tmlocal.tm_hour, tmlocal.tm_min, tmlocal.tm_sec,
             m_tv.tv_usec / 1000);  // 转换微秒为毫秒（取前3位）
    log_message(INFO,"拼接的时间为：%s",local_time);
    return std::string(local_time);
}

void HttpServer::md5(const string &srcStr, string &encodedStr, string &encodedHexStr){
	unsigned char mdStr[33] = { 0 };
	MD5((const unsigned char *)srcStr.c_str(), srcStr.length(), mdStr);
	encodedStr = string((const char *)mdStr);
	char buf[65] = { 0 };
	char tmp[3] = { 0 };
	for (int i = 0; i < 32; i++){
		sprintf(tmp, "%02x", mdStr[i]);
		strcat(buf, tmp);
	}
	buf[32] = '\0';
	encodedHexStr = string(buf);
}
string HttpServer::getTerminalHeaderToken(string channel, string deviceId, string timestamp){
	string encryptText;
	string SECRETKEY;
	string TERMINAL_SECRETKEY = "ETCSPECIALDEVICE-API";
	md5("ETCSPECIALDEVICE-API", encryptText, SECRETKEY);
	log_message(TRACE, "md(%s) = %s", TERMINAL_SECRETKEY.c_str(), SECRETKEY.c_str());

	string tokenStr = channel + SECRETKEY + timestamp + channel + deviceId + timestamp;
    log_message(INFO,"报文头的tokenStr=%s",tokenStr.c_str());
	string encryptHexText;
	md5(tokenStr, encryptText, encryptHexText);
	log_message(TRACE, "md(%s) = %s", tokenStr.c_str(), encryptHexText.c_str());
	log_message(TRACE, "包头签名 : %s", encryptHexText.c_str());
	return encryptHexText;
}
string HttpServer::getTerminalContentToken(string channel, string deviceId, string timestamp, string bodyJsonStr){
	string encryptText;
	string SECRETKEY;
	string TERMINAL_SECRETKEY = "ETCSPECIALDEVICE-API";
	md5("ETCSPECIALDEVICE-API", encryptText, SECRETKEY);
	log_message(TRACE, "md(%s) = %s", TERMINAL_SECRETKEY.c_str(), SECRETKEY.c_str());

	string tokenStr = SECRETKEY + channel + timestamp + deviceId + bodyJsonStr;
    log_message(INFO,"报文体的tokenStr=%s",tokenStr.c_str());
	string encryptHexText;
	md5(tokenStr, encryptText, encryptHexText);
	log_message(TRACE, "md(%s) = %s", tokenStr.c_str(), encryptHexText.c_str());
	log_message(TRACE, "包体签名 : %s", encryptHexText.c_str());
	return encryptHexText;
}

void HttpServer::HttpInit(void)
{
	m_HTTPServer = new HTTPServer(new RequestHandlerFactory, ServerSocket(m_ServerPort), new HTTPServerParams);
}

void HttpServer::startHttpServer(void)
{
	try
	{
		m_HTTPServer->start();
		log_message(INFO, "启动http服务器");
	}
	catch (Poco::Exception& exc)
	{
		log_message(ERROR, "启动http服务器出错 code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception& exc)
	{
		log_message(ERROR, "启动http服务器出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "启动http服务器出错: 未知错误类型");
	}
}

void HttpServer::stopHttpServer(void)
{
	try
	{
		m_HTTPServer->stop();
		log_message(INFO, "关闭http服务器");
	}
	catch (Poco::Exception& exc)
	{
		log_message(ERROR, "关闭http服务器出错 code = %d, %s", exc.code(), exc.displayText().c_str());
	}
	catch (std::exception& exc)
	{
		log_message(ERROR, "关闭http服务器出错: %s", exc.what());
	}
	catch (...)
	{
		log_message(ERROR, "关闭http服务器出错: 未知错误类型");
	}
}

void HttpServer::handleRequest(HTTPServerRequest& request, HTTPServerResponse& response)
{
	std::istreambuf_iterator<char> eos;
	std::string data(std::istreambuf_iterator<char>(request.stream()), eos);

	string url = "/terminal/device/service";
	int urlLen = strlen(url.c_str());

	string URL = request.getURI();
	string sign = URL.c_str() + (URL.length() - 32);

	log_message(INFO, "URL: %s", URL.substr(0, urlLen).c_str());
	log_message(INFO, "sign: %s", sign.c_str());

	string channel1 = request.get("channel");
	string deviceId1 = request.get("deviceId");
	string timestamp1 = request.get("timestamp");

	string sign1 = getTerminalContentToken(channel1, deviceId1, timestamp1, data);

	if((sign == sign1) && (url == URL.substr(0, urlLen).c_str())){
		log_message(INFO, "URL与sign验证正确");
		handleRegResult(data, response);
	}else{
		if(sign != sign1){
			log_message(ERROR, "sign验证错误: %s", sign1.c_str());
		}else{
			log_message(ERROR, "URL错误");
		}

		Poco::JSON::Object bodyObj;
		bodyObj.set("errorCode", "-1");
		bodyObj.set("errorMsg", "http请求头错误");
		std::ostringstream body;
		bodyObj.stringify(body);
		response.setStatus(Poco::Net::HTTPResponse::HTTP_OK);
		response.setChunkedTransferEncoding(true);
		response.setContentType("application/json;charset=UTF-8");
		response.setContentLength(body.str().length());
		std::ostream& response_stream = response.send();
		response_stream << body.str();
		response_stream.flush();
	}
}


HTTPRequestHandler* RequestHandlerFactory::createRequestHandler(const HTTPServerRequest& request)
{
	return new HttpServer();
}

