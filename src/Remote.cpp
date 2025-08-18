/*************************************************************************
    > File Name: src/Remote.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-16
 ************************************************************************/

#include "Remote.h"
#include "Log_Message.h"
#include "SpyMachine.h"

void handleRegResult(std::string& data, HTTPServerResponse& response)
{
	Poco::JSON::Parser jsonParser;
	Poco::JSON::Object::Ptr object = jsonParser.parse(data).extract<Poco::JSON::Object::Ptr>();

	string cmdType = object->get("cmdType").toString();

	log_message(INFO, "云上收费厅请求: %s", data.c_str());
	switch(atoi(cmdType.c_str())){
		case 2:
			log_message(INFO, "特情开始接口");
			myHttp->handleRegResult002(object, response);
			break;
		case 5:
			log_message(INFO, "读卡请求接口");
			myHttp->handleRegResult005(object, response);
			break;
		case 7:
			log_message(INFO, "支付请求接口");
			myHttp->handleRegResult007(object, response);
			break;
		case 9:
			log_message(INFO, "支付结果展示接口");
			myHttp->handleRegResult009(object, response);
			break;
		case 10:
			log_message(INFO, "特情结束接口");
			myHttp->handleRegResult010(object, response);
			break;
		case 11:
			log_message(INFO, "特情信息展示和播报接口");
			myHttp->handleRegResult011(object, response);
			break;
		case 12:
			log_message(INFO, "写卡请求接口");
			myHttp->handleRegResult012(object, response);
			break;
		case 15:
			log_message(INFO, "设置终端设备编号接口");
			myHttp->handleRegResult015(object, response);
			break;
		case 16:
			log_message(INFO, "读取终端设备编号接口");
			myHttp->handleRegResult016(object, response);
			break;
        case 19:
            log_message(INFO, "读取终端设备编号接口");
            myHttp->handleRegResult016(object, response);
            break;
		default:
			log_message(ERROR, "不支持此数据接口");
			break;
	}
}

void SpyMachine::handleRegResultSend(std::string body, HTTPServerResponse& response)
{
	log_message(INFO, "特情终端应答: %s", body.c_str());
	response.setStatus(Poco::Net::HTTPResponse::HTTP_OK);
	response.setChunkedTransferEncoding(true);
	response.setContentType("application/json;charset=UTF-8");
	response.setContentLength(body.length());

	std::ostream& response_stream = response.send();
	response_stream << body;
	response_stream.flush();
}

void SpyMachine::handleRegResult002(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
    Poco::JSON::Object bodyObj;
	try{
        specialEventNo = object->get("specialEventNo").toString();
        deviceId = object->get("deviceId").toString();
        vehicleId = object->get("vehicleId").toString();
        vehPlate = object->get("vehPlate").toString();
        vehPlateColor = object->get("vehPlateColor").toString();
        eventDescribe = object->get("eventDescribe").toString();

//        string sVoiceContent = object->get("voiceContent").toString();
//        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        string sVoiceContent = "特情开始";//这里放默认的播放内容
        if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
        {
            sVoiceContent = object->get("voiceContent").toString();
        }
        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));

        string sEventDescribe = object->get("eventDescribe").toString();
        QString sShowInfo = QString::fromLocal8Bit("%1\n%2").arg(QString::fromLocal8Bit(vehPlate.c_str())).arg(QString::fromLocal8Bit(sEventDescribe.c_str()));
        log_message(INFO,"播放SigShowPage4");
        emit SigShowPage4(sShowInfo);


	}catch (Poco::Exception& exc){
        log_message(WARN, "取JSON键值对出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}catch (...){
		log_message(ERROR, "取JSON键值对出错: 未知错误类型");
	}

	bodyObj.set("cmdType", "002");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("roomId", roomId);
	bodyObj.set("publishStreamId", publishStreamId);
	bodyObj.set("pullStreamId", pullStreamId);
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "正确");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);
}

void SpyMachine::handleRegResult005(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
	Poco::JSON::Object bodyObj;


    try{
        specialEventNo = object->get("specialEventNo").toString();
        deviceId = object->get("deviceId").toString();
        exListId = object->get("exListId").toString();

//        string sVoiceContent = object->get("voiceContent").toString();
//        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        string sVoiceContent = "请放置卡片";//这里放默认的播放内容
        if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
        {
            sVoiceContent = object->get("voiceContent").toString();
        }
        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));

	}catch (Poco::Exception& exc){
        log_message(WARN, "取JSON键值对出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}catch (...){
		log_message(ERROR, "取JSON键值对出错: 未知错误类型");
	}

	bodyObj.set("cmdType", "005");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "正在执行读卡操作");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);
	log_message(INFO, "开始执行读卡操作...");
	ICReaderStatus = 1;
}

void SpyMachine::handleRegResult007(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
    Poco::JSON::Object bodyObj;
    try{
        specialEventNo = object->get("specialEventNo").toString();
        deviceId = object->get("deviceId").toString();
        vehPlate = object->get("vehPlate").toString();
        enStationName = object->get("enStationName").toString();
        payMethod = object->get("payMethod").toString();
        fee = object->get("fee").toString();
        exListId = object->get("exListId").toString();

//        string sVoiceContent = object->get("voiceContent").toString();
//        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        //修改为如果播放内容为空就播放默认内容
        string sVoiceContent = "收到支付请求";//这里放默认的播放内容
        if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
        {
            sVoiceContent = object->get("voiceContent").toString();
        }
        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));

        QStringList lsCarInfo;
        lsCarInfo.append(QString::fromLocal8Bit("车牌 : %1").arg(QString::fromLocal8Bit(vehPlate.c_str())));
        lsCarInfo.append(QString::fromLocal8Bit("入口 : %1").arg(QString::fromLocal8Bit(enStationName.c_str())));
        float nFee = atoi(myHttp->fee.c_str());
        nFee = nFee / 100;
        lsCarInfo.append(QString::fromLocal8Bit("金额 : %1元").arg(nFee));

        PayStatus = false;
        QString sBottom = QString::fromLocal8Bit("请支付");
        if(payMethod == "1"){
            log_message(INFO, "开启ETC支付功能");
            sBottom = QString::fromLocal8Bit("请刷ETC卡支付");
            cpuCardSnNo = object->get("cpuCardSnNo").toString();
            log_message(INFO,"007返回的cpuCardSnNo=%s",cpuCardSnNo.c_str());
            card0019 = object->get("card0019").toString();
            DownICReader->cardId = cpuCardSnNo;
            UpICReader->cardId = cpuCardSnNo;
            DownICReader->card0019 = card0019;
            UpICReader->card0019 = card0019;
            ICReaderStatus = 2;
        }else if(payMethod == "2"){
            log_message(INFO, "开启移动支付功能");
            sBottom = QString::fromLocal8Bit("请扫码支付");
            ICReaderStatus = 0;
            ScanStart();
        }else if(payMethod == "3"){
            log_message(INFO, "开启混合支付功能");
            sBottom = QString::fromLocal8Bit("请刷ETC卡或扫码支付");
            cpuCardSnNo = object->get("cpuCardSnNo").toString();
            card0019 = object->get("card0019").toString();
            DownICReader->cardId = cpuCardSnNo;
            UpICReader->cardId = cpuCardSnNo;
            DownICReader->card0019 = card0019;
            UpICReader->card0019 = card0019;
            ICReaderStatus = 2;
            ScanStart();
        }
        log_message(INFO,"播放SigShowPage3");
        emit SigShowPage3(QString::fromLocal8Bit("计费成功"),lsCarInfo,sBottom,GIF_NoShow);
    }catch (Poco::Exception& exc){
        log_message(WARN, "取JSON键值对出错: code = %d, %s", exc.code(), exc.displayText().c_str());
    }catch (...){
        log_message(ERROR, "取JSON键值对出错: 未知错误类型");
    }

    bodyObj.set("cmdType", "007");
    bodyObj.set("specialEventNo", specialEventNo);
    bodyObj.set("deviceId", deviceId);
    bodyObj.set("errorCode", "0000");
    bodyObj.set("errorMsg", "正在进行支付操作");

    std::ostringstream body;
    bodyObj.stringify(body);
    handleRegResultSend(body.str(), response);
}


void SpyMachine::handleRegResult009(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
	Poco::JSON::Object bodyObj;

	specialEventNo = object->get("specialEventNo").toString();
	deviceId = object->get("deviceId").toString();

	exListId = object->get("exListId").toString();
	try{
//        string sVoiceContent = object->get("voiceContent").toString();
//        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        string sVoiceContent = "支付中，请稍候";//这里放默认的播放内容
        if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
        {
            sVoiceContent = object->get("voiceContent").toString();
        }
        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        payResult = object->get("payResult").toString();
        if(payResult == "0")
        {
            log_message(INFO,"播放SigShowPage4");
            emit SigShowPage4(QString::fromLocal8Bit("支付成功"));
            string sVoiceContent = "支付成功，祝您一路顺风";//这里放默认的播放内容
            if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
            {
                sVoiceContent = object->get("voiceContent").toString();
            }
            m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        }
        else
        {
            log_message(INFO,"播放SigShowPage4");
            emit SigShowPage4(QString::fromLocal8Bit("支付失败"));
            string sVoiceContent = "支付失败，请稍后重试";//这里放默认的播放内容
            if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
            {
                sVoiceContent = object->get("voiceContent").toString();
            }
            m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        }
	}catch (Poco::Exception& exc){
		log_message(WARN, "取JSON键值对 [voiceContent] 出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}catch (...){
		log_message(ERROR, "取JSON键值对出错: 未知错误类型");
	}

	bodyObj.set("cmdType", "009");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "正在展示支付结果");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);
}

void SpyMachine::handleRegResult010(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
	Poco::JSON::Object bodyObj;

	specialEventNo = object->get("specialEventNo").toString();
	deviceId = object->get("deviceId").toString();
	payResult = object->get("payResult").toString();
	try{

        string sVoiceContent = "";//这里放默认的播放内容
        if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
        {
            sVoiceContent = object->get("voiceContent").toString();
        }
        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        payResult = object->get("payResult").toString();
        if(payResult == "0")
        {
            log_message(INFO,"播放SigShowPage4");
            emit SigShowPage4(QString::fromLocal8Bit("交易成功"));
        }
        else
        {
            log_message(INFO,"播放SigShowPage4");
            emit SigShowPage4(QString::fromLocal8Bit("交易失败"));
        }

	}catch (Poco::Exception& exc){
		log_message(WARN, "取JSON键值对 [voiceContent] 出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}catch (...){
		log_message(ERROR, "取JSON键值对出错: 未知错误类型");
	}

	bodyObj.set("cmdType", "010");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "特情结束");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);
    sleep(5);
    emit SigShowPage1();
    log_message(INFO,"播放SigShowPage1");
}

void SpyMachine::handleRegResult011(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
	Poco::JSON::Object bodyObj;

	specialEventNo = object->get("specialEventNo").toString();
	deviceId = object->get("deviceId").toString();
	showText = object->get("showText").toString();
	try{
        string sVoiceContent = "";//这里放默认的播放内容
        if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
        {
            sVoiceContent = object->get("voiceContent").toString();
        }
        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));
        emit SigShowPage4(QString::fromLocal8Bit(showText.c_str()));
	}catch (Poco::Exception& exc){
		log_message(WARN, "取JSON键值对 [voiceContent] 出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}catch (...){
		log_message(ERROR, "取JSON键值对出错: 未知错误类型");
	}

	bodyObj.set("cmdType", "011");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "特情信息展示与播报");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);
}

void SpyMachine::handleRegResult012(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
	Poco::JSON::Object bodyObj;

	specialEventNo = object->get("specialEventNo").toString();
	deviceId = object->get("deviceId").toString();
	cardMethod = object->get("cardMethod").toString();
	cpuCardSnNo = object->get("cpuCardSnNo").toString();
	card0019 = object->get("card0019").toString();
	vehPlate = object->get("vehPlate").toString();
	enStationName = object->get("enStationName").toString();
	fee = object->get("fee").toString();
	exListId = object->get("exListId").toString();
	try{
        string sVoiceContent = "";//这里放默认的播放内容
        if(object->has("voiceContent") && !object->get("voiceContent").isEmpty())
        {
            sVoiceContent = object->get("voiceContent").toString();
        }
        m_pSpeaker->SpeechText(QString::fromLocal8Bit(sVoiceContent.c_str()));

	}catch (Poco::Exception& exc){
		log_message(WARN, "取JSON键值对 [voiceContent] 出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}catch (...){
		log_message(ERROR, "取JSON键值对出错: 未知错误类型");
	}


	bodyObj.set("cmdType", "012");
	bodyObj.set("specialEventNo", specialEventNo);
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "正在进行写卡操作");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);

	if(cardMethod == "1"){
		ICReaderStatus = 3;
		log_message(INFO, "正在对ETC卡进行重取TAC码操作...");
	}else{
		ICReaderStatus = 4;
		log_message(INFO, "正在清ETC卡入口信息");
	}
}

void SpyMachine::handleRegResult015(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
	Poco::JSON::Object bodyObj;

	deviceId = object->get("deviceId").toString();

	bodyObj.set("cmdType", "015");
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "设置终端机编号成功");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);
}

void SpyMachine::handleRegResult016(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
	Poco::JSON::Object bodyObj;

	bodyObj.set("cmdType", "016");
	bodyObj.set("deviceId", deviceId);
	bodyObj.set("errorCode", "0000");
	bodyObj.set("errorMsg", "读取终端机编号成功");

	std::ostringstream body;
	bodyObj.stringify(body);
	handleRegResultSend(body.str(), response);
}

void SpyMachine::handleRegResult019(Poco::JSON::Object::Ptr object, HTTPServerResponse& response)
{
    Poco::JSON::Object bodyObj;

    bodyObj.set("cmdType", "019");
    bodyObj.set("deviceId", deviceId);
    bodyObj.set("errorCode", "0000");
    bodyObj.set("errorMsg", "检查卡托成功");
    bodyObj.set("specialEventNo", specialEventNo);
    if(UpICReader->ICReaderCheckCard()||DownICReader->ICReaderCheckCard())
    {
        bodyObj.set("hasCard", "1");
    }
    else
    {
        bodyObj.set("hasCard", "0");
    }


    std::ostringstream body;
    bodyObj.stringify(body);
    handleRegResultSend(body.str(), response);
}

