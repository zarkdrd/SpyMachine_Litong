#include <QApplication>
#include <iostream>
#include <string>
#include <signal.h>
#include "widget.h"

#include "Log_Message.h"

void MyHandler(int sig);

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
	Widget w;

	Log_Init("logs", "SpyMachine");
	signal(SIGINT, MyHandler);
	signal(SIGSEGV, MyHandler);
    w.show();
    return a.exec();
}

void MyHandler(int sig){
	if(sig == 2){
		log_message(INFO, "应用程序接到 [SIGINT] 信号, 退出应用");
	}else if(sig == 11){
		log_message(ERROR, "应用程序接到 [SIGSEGV] 信号, 退出应用");
	}
	log_message(INFO, "==================================LOG EXIT====================================");
	sleep(2);
	exit(0);
}
