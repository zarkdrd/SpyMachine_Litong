/*************************************************************************
    > File Name: HttpServer.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-08
 ************************************************************************/

#ifndef _HTTPSERVER_H_
#define _HTTPSERVER_H_

#include <Poco/Util/IniFileConfiguration.h>
#include <Poco/Net/HTTPRequestHandlerFactory.h>
#include <Poco/Net/HTTPServerResponse.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/Net/HTTPServerParams.h>
#include <Poco/Net/ServerSocket.h>
#include <Poco/Net/HTTPServer.h>
#include <Poco/JSON/Parser.h>

#include <string>
#include <time.h>
#include <sys/time.h>
#include <openssl/md5.h>
#include <unordered_map>

#include "Remote.h"
#include "Terminal.h"

using Poco::Net::ServerSocket;
using Poco::Net::HTTPRequestHandler;
using Poco::Net::HTTPRequestHandlerFactory;

using Poco::Net::HTTPServerRequest;
using Poco::Net::HTTPServerResponse;
using Poco::Net::HTTPServer;

#define BUFLEN 204800
using namespace std;


class HttpServer :public HTTPRequestHandler
{
	public:
		HttpServer();
		~HttpServer();
		void HttpInit(void);
		void startHttpServer(void);
		void stopHttpServer(void);
		void handleRequest(HTTPServerRequest& request, HTTPServerResponse& response);

	public:
		void md5(const string &srcStr, string &encodedStr, string &encodedHexStr);
		string GetchrLocaltimeMs(void);
		string GetchrLocaltimeSec(void);
        string GetchrLocaltimeSec1(void);
		string getTerminalHeaderToken(string channel, string deviceId, string timestamp);
		string getTerminalContentToken(string channel, string deviceId, string timestamp, string bodyJsonStr);

	public:
		unsigned short m_ServerPort;
	private:
		HTTPServer* m_HTTPServer;
};

class RequestHandlerFactory :public HTTPRequestHandlerFactory
{
	public:
		HTTPRequestHandler* createRequestHandler(const HTTPServerRequest& request);
};

#endif //_HTTPSERVER_H_
