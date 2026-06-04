#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStringList>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QComboBox;
class QFileSystemModel;
class QAudioOutput;
class QLabel;
class QMediaDevices;
class QMediaPlayer;
class QPushButton;
class QSlider;
class QStackedWidget;
class QVideoWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void selectInputFolder();
    void selectOutputFolder();
    void showPreviousImage();
    void showNextImage();
    void copyCurrentImage();
    void loadImagesFromInput();
    void showCurrentImage();
    void updateButtonState();
    void toggleVideoPlayback();
    void setVideoPosition(int position);
    void setVideoVolume(int volume);
    void selectAudioDevice(int index);
    void refreshAudioDevices();
    void applyAudioOutputSettings();
    void updateVideoPosition(qint64 position);
    void updateVideoDuration(qint64 duration);
    void updateVideoControls();
    bool isVideoFile(const QString &filePath) const;
    QString formatDuration(qint64 milliseconds) const;
    QString uniqueOutputPath(const QString &fileName) const;

    Ui::MainWindow *ui;
    QFileSystemModel *inputModel;
    QFileSystemModel *outputModel;
    QMediaDevices *mediaDevices;
    QMediaPlayer *mediaPlayer;
    QAudioOutput *audioOutput;
    QStackedWidget *mediaStack;
    QVideoWidget *videoWidget;
    QPushButton *playPauseButton;
    QSlider *timelineSlider;
    QLabel *timeLabel;
    QLabel *volumeLabel;
    QSlider *volumeSlider;
    QComboBox *audioDeviceCombo;
    QString inputFolder;
    QString outputFolder;
    QStringList imageFiles;
    int currentImageIndex;
};
#endif // MAINWINDOW_H
