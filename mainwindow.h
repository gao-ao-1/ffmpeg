#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QAudioOutput>
#include <QAudioFormat>
#include <QAudioDeviceInfo>

extern "C"{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavutil/imgutils.h>
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:

    void openVideo();
    void playFrame();

private:

    bool initAudio();

    QLabel *label;
    QTimer *timer;

    AVFormatContext *fmtCtx;

    AVCodecContext *videoCtx;
    AVCodecContext *audioCtx;

    AVPacket *pkt;
    AVFrame *frame;

    int videoIndex;
    int audioIndex;

    SwsContext *swsCtx;
    SwrContext *swrCtx;

    QAudioOutput *audioOutput;
    QIODevice *audioDevice;

    QAudioFormat audioFormat;
};

#endif
