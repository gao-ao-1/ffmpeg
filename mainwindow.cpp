#include "mainwindow.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Qt FFmpeg Player");

    QWidget *w = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(w);

    QPushButton *btn = new QPushButton("打开视频");

    label = new QLabel();
    label->setFixedSize(800,600);
    label->setStyleSheet("background:black");

    layout->addWidget(btn);
    layout->addWidget(label);

    setCentralWidget(w);

    connect(btn,&QPushButton::clicked,this,&MainWindow::openVideo);

    pkt = av_packet_alloc();
    frame = av_frame_alloc();

    fmtCtx = nullptr;
    videoCtx = nullptr;
    audioCtx = nullptr;

    swsCtx = nullptr;
    swrCtx = nullptr;

    audioOutput = nullptr;
    audioDevice = nullptr;

    timer = new QTimer(this);

    connect(timer,&QTimer::timeout,this,&MainWindow::playFrame);

    avformat_network_init();
}

MainWindow::~MainWindow()
{
    timer->stop();

    if(audioOutput)
        audioOutput->stop();

    if(videoCtx)
        avcodec_free_context(&videoCtx);

    if(audioCtx)
        avcodec_free_context(&audioCtx);

    if(fmtCtx)
        avformat_close_input(&fmtCtx);

    if(swsCtx)
        sws_freeContext(swsCtx);

    if(swrCtx)
        swr_free(&swrCtx);

    av_packet_free(&pkt);
    av_frame_free(&frame);
}

bool MainWindow::initAudio()
{
    audioFormat.setSampleRate(44100);
    audioFormat.setChannelCount(2);
    audioFormat.setSampleSize(16);
    audioFormat.setCodec("audio/pcm");
    audioFormat.setByteOrder(QAudioFormat::LittleEndian);
    audioFormat.setSampleType(QAudioFormat::SignedInt);

    QAudioDeviceInfo info = QAudioDeviceInfo::defaultOutputDevice();

    if(!info.isFormatSupported(audioFormat))
        audioFormat = info.nearestFormat(audioFormat);

    audioOutput = new QAudioOutput(audioFormat,this);


    audioOutput->setBufferSize(1024*256);

    audioDevice = audioOutput->start();
    return true;
}

void MainWindow::openVideo()
{
    QString path = QFileDialog::getOpenFileName(this,"选择视频");

    if(path.isEmpty())
        return;

    if(avformat_open_input(&fmtCtx,path.toUtf8().data(),nullptr,nullptr)!=0)
    {
        qDebug()<<"open fail";
        return;
    }

    avformat_find_stream_info(fmtCtx,nullptr);

    videoIndex=-1;
    audioIndex=-1;

    for(int i=0;i<fmtCtx->nb_streams;i++)
    {
        if(fmtCtx->streams[i]->codecpar->codec_type==AVMEDIA_TYPE_VIDEO)
            videoIndex=i;

        if(fmtCtx->streams[i]->codecpar->codec_type==AVMEDIA_TYPE_AUDIO)
            audioIndex=i;
    }

    AVCodecParameters *videoPar = fmtCtx->streams[videoIndex]->codecpar;

    const AVCodec *vcodec = avcodec_find_decoder(videoPar->codec_id);

    videoCtx = avcodec_alloc_context3(vcodec);

    avcodec_parameters_to_context(videoCtx,videoPar);

    avcodec_open2(videoCtx,vcodec,nullptr);

    swsCtx = sws_getContext(
                videoCtx->width,
                videoCtx->height,
                videoCtx->pix_fmt,
                videoCtx->width,
                videoCtx->height,
                AV_PIX_FMT_RGB24,
                SWS_BILINEAR,
                nullptr,nullptr,nullptr);

    if(audioIndex!=-1)
    {
        AVCodecParameters *audioPar = fmtCtx->streams[audioIndex]->codecpar;

        const AVCodec *acodec = avcodec_find_decoder(audioPar->codec_id);

        audioCtx = avcodec_alloc_context3(acodec);

        avcodec_parameters_to_context(audioCtx,audioPar);

        avcodec_open2(audioCtx,acodec,nullptr);

        swrCtx = swr_alloc();

        AVChannelLayout outLayout;
        av_channel_layout_default(&outLayout,2);

        swr_alloc_set_opts2(
                    &swrCtx,
                    &outLayout,
                    AV_SAMPLE_FMT_S16,
                    44100,
                    &audioCtx->ch_layout,
                    audioCtx->sample_fmt,
                    audioCtx->sample_rate,
                    0,nullptr);

        swr_init(swrCtx);

        initAudio();
    }

    AVRational fr = fmtCtx->streams[videoIndex]->avg_frame_rate;

    double fps = av_q2d(fr);

    if(fps<1 || fps>120)
        fps=25;

    int interval = 1000/fps;

    timer->start(interval);
}

void MainWindow::playFrame()
{
    while(av_read_frame(fmtCtx,pkt) >= 0)
    {
        if(pkt->stream_index == videoIndex)
        {
            avcodec_send_packet(videoCtx,pkt);

            if(avcodec_receive_frame(videoCtx,frame) == 0)
            {
                uint8_t *rgb[4];
                int linesize[4];

                av_image_alloc(rgb,linesize,
                               frame->width,
                               frame->height,
                               AV_PIX_FMT_RGB24,1);

                sws_scale(
                        swsCtx,
                        frame->data,
                        frame->linesize,
                        0,
                        frame->height,
                        rgb,
                        linesize);

                QImage img(rgb[0],
                           frame->width,
                           frame->height,
                           linesize[0],
                           QImage::Format_RGB888);

                label->setPixmap(QPixmap::fromImage(img));

                av_freep(&rgb[0]);

                av_frame_unref(frame);
                av_packet_unref(pkt);

                break;   // 只显示一帧视频
            }
        }
        else if(pkt->stream_index == audioIndex)
        {
            avcodec_send_packet(audioCtx,pkt);

            while(avcodec_receive_frame(audioCtx,frame) == 0)
            {
                int outSamples = av_rescale_rnd(
                        swr_get_delay(swrCtx,audioCtx->sample_rate) + frame->nb_samples,
                        44100,
                        audioCtx->sample_rate,
                        AV_ROUND_UP);

                uint8_t *buffer;
                int linesize;

                av_samples_alloc(&buffer,&linesize,2,outSamples,AV_SAMPLE_FMT_S16,0);

                int samples = swr_convert(
                        swrCtx,
                        &buffer,
                        outSamples,
                        (const uint8_t**)frame->data,
                        frame->nb_samples);

                int size = samples * 2 * 2;

                if(audioDevice)
                    audioDevice->write((char*)buffer,size);

                av_freep(&buffer);

                av_frame_unref(frame);
            }
        }

        av_packet_unref(pkt);
    }
}
