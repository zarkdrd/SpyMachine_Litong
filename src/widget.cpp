#include "widget.h"
#include "ui_widget.h"
#include <QKeyEvent>
#include <QPainter>
#include <QPalette>
#include <QFrame>
#include <QLabel>
#include <QPalette>
#include <QString>
#include <QFont>
#include <QTextCodec>
#include <QTabBar>
#include <QMovie>
#include <QVector>
#include <QApplication>
#include <QDesktopWidget>
#include <QPixmap>
#include <QTimer>
#include "SpyMachine.h"

QString GBK2UTF8(QByteArray &inStr)
{
    QTextCodec *gbk = QTextCodec::codecForName("GBK");
    QTextCodec *utf8 = QTextCodec::codecForName("UTF-8");

    char *p = inStr.data();
    QString str = gbk->toUnicode(p);

    QByteArray utf8_bytes=utf8->fromUnicode(str);
    p = utf8_bytes.data();
    str = p;

    return str;

}

QString UTF82GBK(QByteArray &inStr)
{
    QTextCodec *gbk = QTextCodec::codecForName("GBK");
    QTextCodec *utf8 = QTextCodec::codecForName("UTF-8");

    char *p = inStr.data();
    QString str = utf8->toUnicode(p);

    QByteArray utf8_bytes=gbk->fromUnicode(str);
    p = utf8_bytes.data();
    str = p;

    return str;
}

Widget::Widget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Widget)
{
    ui->setupUi(this);
    this->showFullScreen();
    ui->horizontalTabWidget_top->tabBar()->hide();

    myHttp = new class SpyMachine();
    myHttp->SetUI(this);
//    myHttp->initSpeaker();



    initAllMovie();
    QTimer::singleShot(1000, this, [&](){
        myHttp->SpyMachineInit();
    });

}

Widget::~Widget()
{
    delete ui;
}

void Widget::initAllMovie()
{

    m_pPayMovie=new QMovie(":image/Pay.gif");
    //ui->lbPayGif->setMovie(m_pPayMovie);
    m_pPayMovie->stop();

    m_pPushKeyMovie=new QMovie(":image/PushKey.gif");
    m_pPushKeyMovie->setSpeed(150);
    m_pPushKeyMovie->stop();

    m_pTakeCardMovie=new QMovie(":image/TakeCard.gif");
    m_pTakeCardMovie->setSpeed(200);
    m_pTakeCardMovie->stop();

    m_pHelpKeyMovie=new QMovie(":image/HelpKey.gif");
    m_pHelpKeyMovie->setSpeed(150);
    m_pHelpKeyMovie->stop();

    m_pTakeTicketMovie=new QMovie(":image/TakeTicket.gif");
    m_pTakeTicketMovie->setSpeed(150);
    m_pTakeTicketMovie->stop();

    m_pTakeEtcMovie=new QMovie(":image/TakeEtc.gif");
    m_pTakeEtcMovie->setSpeed(100);
    m_pTakeEtcMovie->stop();

    m_pInsertCardMovie=new QMovie(":image/InsertCard.gif");
    m_pInsertCardMovie->setSpeed(150);
    m_pInsertCardMovie->stop();

    //ui->lbInfoGif->setMovie(m_pTakeCardMovie);
}

void Widget::stopAllMovie()
{
    m_pPayMovie->stop();
    m_pPushKeyMovie->stop();
    m_pTakeCardMovie->stop();
    m_pHelpKeyMovie->stop();
    m_pTakeTicketMovie->stop();
    m_pTakeEtcMovie->stop();
    m_pInsertCardMovie->stop();
}

void Widget::keyPressEvent(QKeyEvent * event)
{

    if ((event->modifiers() & Qt::ControlModifier) && event->key() == Qt::Key_Q)
    {
        close();
    }
    else if(event->key() == Qt::Key_Q)
    {
        QStringList lsCarInfo;
        lsCarInfo.append(QString::fromLocal8Bit("车牌 : 京A12345"));
        lsCarInfo.append(QString::fromLocal8Bit("车型 : 客车一型车"));
        lsCarInfo.append(QString::fromLocal8Bit("入口 : 北京南口站"));
        lsCarInfo.append(QString::fromLocal8Bit("金额 : 28.00元"));

        SltShowPage3(QString::fromLocal8Bit("发卡成功"),lsCarInfo,QString::fromLocal8Bit("请取走您的通行卡"),GIF_TakeEtc);
    }
    else if(event->key() == Qt::Key_W)
    {
        QStringList lsCarInfo;
        lsCarInfo.append(QString::fromLocal8Bit("车牌 : 京A12345"));
        lsCarInfo.append(QString::fromLocal8Bit("车型 : 客车一型车"));
        lsCarInfo.append(QString::fromLocal8Bit("入口 : 北京南口站"));
        lsCarInfo.append(QString::fromLocal8Bit("金额 : 28.00元"));

        SltShowPage3(QString::fromLocal8Bit("发卡成功"),lsCarInfo,QString::fromLocal8Bit("请取走您的通行卡"),GIF_TakeCard);
    }
    else if(event->key() == Qt::Key_P)
    {
        SltShowPage2(QString::fromLocal8Bit("发卡成功"),QString::fromLocal8Bit("请取走您的通行卡"),GIF_InsertCard);
    }
    else if(event->key() == Qt::Key_O)
    {
        SltShowPage2(QString::fromLocal8Bit("发卡成功"),QString::fromLocal8Bit("请取走您的通行卡"),GIF_Pay);
    }
    else if(event->key() == Qt::Key_E)
    {
        SltShowPage4(QString::fromLocal8Bit("请取走您的通行卡"));
    }
    else
    {
        QWidget::keyPressEvent(event);
    }
}

void Widget::keyReleaseEvent(QKeyEvent * event)
{
    QWidget::keyReleaseEvent(event);
}


void Widget::resizeEvent(QResizeEvent *event)
{
    //logDebug(GBK("resizeEvent"));
    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    m_nScreenWidth = screenGeometry.width();
    m_nScreenHeight = screenGeometry.height();
    //logDebug(GBK("screenGeometry screenWidth:%1 , screenHeight:%2").arg(m_nScreenWidth).arg(m_nScreenHeight));
    ui->horizontalTabWidget_top->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->horizontalTabWidget_top->move(0, 0);

    ui->TabWidget_Page2->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_2->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_2->setContentsMargins(0,m_nScreenHeight*0.05,1,m_nScreenHeight*0.081);
    ui->HFrame_Top2->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Top2->setMaximumHeight(m_nScreenHeight*0.165);
    ui->HFrame_Top2->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.01,10,m_nScreenHeight*0.01);

    ui->HFrame_Mid2->setMaximumWidth(m_nScreenWidth*0.98);
    ui->HFrame_Mid2->setMaximumHeight(m_nScreenHeight*0.58);
    ui->HFrame_Mid2->setContentsMargins(m_nScreenWidth*0.335,0,m_nScreenWidth*0.30,0);
    ui->HFrame_Bottom2->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Bottom2->setMaximumHeight(m_nScreenHeight*0.15);
    ui->HFrame_Bottom2->setContentsMargins(m_nScreenWidth*0.05,m_nScreenHeight*0.01,m_nScreenWidth*0.008,m_nScreenHeight*0.01);

    ui->TabWidget_Page3->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_3->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame_3->setContentsMargins(0,m_nScreenHeight*0.05,1,m_nScreenHeight*0.081);
    ui->HFrame_Top3->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Top3->setMaximumHeight(m_nScreenHeight*0.165);
    ui->HFrame_Top3->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.01,10,m_nScreenHeight*0.01);

    ui->HFrame_Mid3->setMaximumWidth(m_nScreenWidth*0.98);
    ui->HFrame_Mid3->setMaximumHeight(m_nScreenHeight*0.58);
    ui->HFrame_Mid3->setContentsMargins(0,0,0,1);
    ui->VFrame_MLeft3->setMaximumWidth(m_nScreenWidth*0.64);
    ui->VFrame_MLeft3->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.05,10,m_nScreenHeight*0.05);
    ui->VFrame_MRight3->setMaximumWidth(m_nScreenWidth*0.34);

    ui->HFrame_Bottom3->setMaximumWidth(m_nScreenWidth*0.96);
    ui->HFrame_Bottom3->setMaximumHeight(m_nScreenHeight*0.15);
    ui->HFrame_Bottom3->setContentsMargins(m_nScreenWidth*0.15,m_nScreenHeight*0.01,10,m_nScreenHeight*0.01);



    ui->TabWidget_Page4->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight);
    ui->VFrame4->setGeometry(0,0,m_nScreenWidth,m_nScreenHeight*0.66);

    QWidget::resizeEvent(event);

}

void Widget::showInfo(QString sInfo)
{


}

char Widget::getBcc(QByteArray baData)
{
    int i;
    char bcc = 0;
    for ( i = 0; i < baData.length(); i++ )
    {
        bcc ^= baData[i];
    }

    return bcc;
}

void Widget::showGifInfo(int cCmd,QString sInfo)
{
    stopAllMovie();
}

void Widget::SltShowPage1()
{
    ui->horizontalTabWidget_top->setCurrentIndex(0);
}

void Widget::SltShowPage2(QString sTitile,QString sBottom,int nGifNo)
{
    stopAllMovie();
    ui->lb_showGif2->setPixmap(QPixmap(":image/BanTouMing.png"));
    ui->horizontalTabWidget_top->setCurrentIndex(1);
    ui->lb_title_2->setText(sTitile);
    ui->lb_bottom_2->setText(sBottom);

    if(nGifNo==GIF_NoShow)
    {
        ui->lb_showGif2->setVisible(false);
    }
    else if(nGifNo==GIF_HelpKey)
    {
        m_pHelpKeyMovie->start();
        ui->lb_showGif2->setMovie(m_pHelpKeyMovie);
    }
    else if(nGifNo==GIF_InsertCard)
    {
        m_pInsertCardMovie->start();
        ui->lb_showGif2->setMovie(m_pInsertCardMovie);
    }
    else if(nGifNo==GIF_Pay)
    {
        m_pPayMovie->start();
        ui->lb_showGif2->setMovie(m_pPayMovie);
    }
    else if(nGifNo==GIF_PushKey)
    {
        m_pPushKeyMovie->start();
        ui->lb_showGif2->setMovie(m_pPushKeyMovie);
    }
    else if(nGifNo==GIF_TakeCard)
    {
        m_pTakeCardMovie->start();
        ui->lb_showGif2->setMovie(m_pTakeCardMovie);
    }
    else if(nGifNo==GIF_TakeEtc)
    {
        m_pTakeEtcMovie->start();
        ui->lb_showGif2->setMovie(m_pTakeEtcMovie);
    }
    else if(nGifNo==GIF_TakeTicket)
    {
        m_pTakeTicketMovie->start();
        ui->lb_showGif2->setMovie(m_pTakeTicketMovie);
    }
}

void Widget::SltShowPage3(QString sTitile,QStringList lsCarInfo,QString sBottom,int nGifNo)
{
    stopAllMovie();
    ui->lb_showGif3->setPixmap(QPixmap(":image/BanTouMing.png"));
    ui->horizontalTabWidget_top->setCurrentIndex(2);
    ui->lb_title_3->setText(sTitile);
    ui->lb_bottom_3->setText(sBottom);

    QFont font; // 获取当前字体
    font.setPointSize(60);    // 设置字体大小
    font.setBold(true);
    QLayoutItem* item;
    while ((item = ui->VFrame_MLeft3->layout()->takeAt(0)))
    {
        delete item->widget();
        delete item;
    }

    for (const QString& text : lsCarInfo)
    {
        QLabel *label = new QLabel( this);
        label->setStyleSheet("color:#FFFFFF;");
        label->setFont(font);
        label->setAttribute(Qt::WA_TranslucentBackground);
        label->setText(text);
        label->adjustSize();
        ui->VFrame_MLeft3->layout()->addWidget(label);
    }

    if(nGifNo==GIF_NoShow)
    {
        ui->lb_showGif3->setVisible(false);
    }
    else if(nGifNo==GIF_HelpKey)
    {
        m_pHelpKeyMovie->start();
        ui->lb_showGif3->setMovie(m_pHelpKeyMovie);
    }
    else if(nGifNo==GIF_InsertCard)
    {
        m_pInsertCardMovie->start();
        ui->lb_showGif3->setMovie(m_pInsertCardMovie);
    }
    else if(nGifNo==GIF_Pay)
    {
        m_pPayMovie->start();
        ui->lb_showGif3->setMovie(m_pPayMovie);
    }
    else if(nGifNo==GIF_PushKey)
    {
        m_pPushKeyMovie->start();
        ui->lb_showGif3->setMovie(m_pPushKeyMovie);
    }
    else if(nGifNo==GIF_TakeCard)
    {
        m_pTakeCardMovie->start();
        ui->lb_showGif3->setMovie(m_pTakeCardMovie);
    }
    else if(nGifNo==GIF_TakeEtc)
    {
        m_pTakeEtcMovie->start();
        ui->lb_showGif3->setMovie(m_pTakeEtcMovie);
    }
    else if(nGifNo==GIF_TakeTicket)
    {
        m_pTakeTicketMovie->start();
        ui->lb_showGif3->setMovie(m_pTakeTicketMovie);
    }

}

void Widget::SltShowPage4(QString sTextInfo)
{
    QStringList lsTextInfo = sTextInfo.split('\n');
    ui->horizontalTabWidget_top->setCurrentIndex(3);
    QFont font; // 获取当前字体
    font.setPointSize(60);    // 设置字体大小
    font.setBold(true);
    QLayoutItem* item;
    while ((item = ui->VFrame4->layout()->takeAt(0)))
    {
        delete item->widget();
        delete item;
    }

    for (const QString& text : lsTextInfo)
    {
        QLabel *label = new QLabel( this);
        label->setStyleSheet("color:#FFFFFF;");
        label->setFont(font);
        label->setAttribute(Qt::WA_TranslucentBackground);
        label->setText(text);
        label->adjustSize();
        label->setAlignment(Qt::AlignCenter);
        ui->VFrame4->layout()->addWidget(label);
    }
}

QString Widget::getVehTypeName(int nVehType)
{
    static QMap<int,QString> qmVehTypeText = {
        {1 , QString::fromLocal8Bit("客车一型车")},
        {2 , QString::fromLocal8Bit("客车二型车")},
        {3 , QString::fromLocal8Bit("客车三型车")},
        {4 , QString::fromLocal8Bit("客车四型车")},
        {11 , QString::fromLocal8Bit("货车一型车")},
        {12 , QString::fromLocal8Bit("货车二型车")},
        {13 , QString::fromLocal8Bit("货车三型车")},
        {14 , QString::fromLocal8Bit("货车四型车")},
        {15 , QString::fromLocal8Bit("货车五型车")},
        {16 , QString::fromLocal8Bit("货车六型车")},
        {21 , QString::fromLocal8Bit("专项一型车")},
        {22 , QString::fromLocal8Bit("专项二型车")},
        {23 , QString::fromLocal8Bit("专项三型车")},
        {24 , QString::fromLocal8Bit("专项四型车")},
        {25 , QString::fromLocal8Bit("专项五型车")},
        {26 , QString::fromLocal8Bit("专项六型车")}};

    if(qmVehTypeText.contains(nVehType))
    {
        return qmVehTypeText[nVehType];
    }
    else
    {
        return QString::fromLocal8Bit("未知车型");
    }
}



