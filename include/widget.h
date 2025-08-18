#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>

enum{
    GIF_NoShow = 0,
    GIF_HelpKey = 1,
    GIF_InsertCard ,
    GIF_Pay,
    GIF_PushKey,
    GIF_TakeCard,
    GIF_TakeEtc,
    GIF_TakeTicket,

};
namespace Ui {
class Widget;
}

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = 0);
    ~Widget();



protected:
    virtual void keyReleaseEvent(QKeyEvent * event);
    virtual void keyPressEvent(QKeyEvent * event);
    virtual void resizeEvent(QResizeEvent *event);

private:
    void showInfo(QString sInfo);
    char getBcc(QByteArray baData);

    QString getVehTypeName(int nVehType);

    void initAllMovie();
    void stopAllMovie();

    void showGifInfo(int cCmd,QString sInfo);

    void createSpyMachine();

public slots:
    void SltShowPage1();
    void SltShowPage2(QString sTitile,QString sBottom,int nGifNo);
    void SltShowPage3(QString sTitile,QStringList lsCarInfo,QString sBottom,int nGifNo);
    void SltShowPage4(QString sTextInfo);


private:
    Ui::Widget *ui;

    int m_nLaneType;

    QMovie* m_pPayMovie;
    QMovie* m_pPushKeyMovie;
    QMovie* m_pTakeCardMovie;
    QMovie* m_pHelpKeyMovie;
    QMovie* m_pTakeTicketMovie;
    QMovie* m_pTakeEtcMovie;
    QMovie* m_pInsertCardMovie;

    int m_nScreenWidth;
    int m_nScreenHeight;

};

#endif // WIDGET_H
