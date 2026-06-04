#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAudioDevice>
#include <QAudioOutput>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMediaDevices>
#include <QMediaPlayer>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QSlider>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTreeView>
#include <QUrl>
#include <QVideoWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , inputModel(new QFileSystemModel(this))
    , outputModel(new QFileSystemModel(this))
    , mediaDevices(new QMediaDevices(this))
    , mediaPlayer(new QMediaPlayer(this))
    , audioOutput(new QAudioOutput(this))
    , mediaStack(new QStackedWidget(this))
    , videoWidget(new QVideoWidget(this))
    , playPauseButton(new QPushButton("Play", this))
    , timelineSlider(new QSlider(Qt::Horizontal, this))
    , timeLabel(new QLabel("00:00 / 00:00", this))
    , volumeLabel(new QLabel("Volume", this))
    , volumeSlider(new QSlider(Qt::Horizontal, this))
    , audioDeviceCombo(new QComboBox(this))
    , currentImageIndex(-1)
{
    ui->setupUi(this);

    inputModel->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
    outputModel->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);

    ui->inputTreeView->setModel(inputModel);
    ui->outputTreeView->setModel(outputModel);

    for (int column = 1; column < inputModel->columnCount(); ++column) {
        ui->inputTreeView->hideColumn(column);
        ui->outputTreeView->hideColumn(column);
    }

    ui->imagePreviewLabel->setScaledContents(false);
    ui->imagePreviewLabel->setFocusPolicy(Qt::ClickFocus);
    ui->statusLabel->setText("Select input and output folders.");

    mediaPlayer->setAudioOutput(audioOutput);
    audioOutput->setMuted(false);
    audioOutput->setVolume(1.0);
    mediaPlayer->setVideoOutput(videoWidget);
    mediaStack->setObjectName("mediaPreviewStack");
    mediaStack->setMinimumSize(ui->imagePreviewLabel->minimumSize());
    mediaStack->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->imagePreviewLabel->setMinimumSize(0, 0);
    ui->imagePreviewLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    videoWidget->setMinimumSize(0, 0);
    videoWidget->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    videoWidget->setFocusPolicy(Qt::ClickFocus);

    QVBoxLayout *previewLayout = qobject_cast<QVBoxLayout *>(ui->previewPanel->layout());
    if (previewLayout) {
        const int previewIndex = previewLayout->indexOf(ui->imagePreviewLabel);
        previewLayout->removeWidget(ui->imagePreviewLabel);
        mediaStack->addWidget(ui->imagePreviewLabel);
        mediaStack->addWidget(videoWidget);
        previewLayout->insertWidget(previewIndex, mediaStack, 1);

        QHBoxLayout *videoControlsLayout = new QHBoxLayout();
        videoControlsLayout->setObjectName("videoControlsLayout");
        videoControlsLayout->addWidget(playPauseButton);
        videoControlsLayout->addWidget(timelineSlider);
        videoControlsLayout->addWidget(timeLabel);
        videoControlsLayout->addWidget(volumeLabel);
        videoControlsLayout->addWidget(volumeSlider);
        videoControlsLayout->addWidget(audioDeviceCombo);
        previewLayout->insertLayout(previewLayout->indexOf(ui->statusLabel),
                                    videoControlsLayout);
    }

    timelineSlider->setRange(0, 0);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(100);
    volumeSlider->setMaximumWidth(140);
    audioDeviceCombo->setMinimumWidth(160);
    refreshAudioDevices();
    playPauseButton->hide();
    timelineSlider->hide();
    timeLabel->hide();
    volumeLabel->hide();
    volumeSlider->hide();
    audioDeviceCombo->hide();

    installEventFilter(this);
    const QList<QWidget *> childWidgets = findChildren<QWidget *>();
    for (QWidget *widget : childWidgets) {
        widget->installEventFilter(this);
    }

    connect(ui->selectInputButton, &QPushButton::clicked,
            this, &MainWindow::selectInputFolder);
    connect(ui->selectOutputButton, &QPushButton::clicked,
            this, &MainWindow::selectOutputFolder);
    connect(ui->copyButton, &QPushButton::clicked,
            this, &MainWindow::copyCurrentImage);
    connect(ui->nextButton, &QPushButton::clicked,
            this, &MainWindow::showNextImage);
    connect(playPauseButton, &QPushButton::clicked,
            this, &MainWindow::toggleVideoPlayback);
    connect(timelineSlider, &QSlider::sliderMoved,
            this, &MainWindow::setVideoPosition);
    connect(volumeSlider, &QSlider::valueChanged,
            this, &MainWindow::setVideoVolume);
    connect(audioDeviceCombo, &QComboBox::currentIndexChanged,
            this, &MainWindow::selectAudioDevice);
    connect(mediaDevices, &QMediaDevices::audioOutputsChanged,
            this, &MainWindow::refreshAudioDevices);
    connect(mediaPlayer, &QMediaPlayer::positionChanged,
            this, &MainWindow::updateVideoPosition);
    connect(mediaPlayer, &QMediaPlayer::durationChanged,
            this, &MainWindow::updateVideoDuration);
    connect(mediaPlayer, &QMediaPlayer::playbackStateChanged,
            this, &MainWindow::updateVideoControls);
    connect(mediaPlayer, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error error, const QString &errorString) {
                if (error != QMediaPlayer::NoError) {
                    ui->statusLabel->setText(QString("Media error: %1").arg(errorString));
                }
            });

    updateButtonState();
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress && watched == ui->imagePreviewLabel) {
        ui->imagePreviewLabel->setFocus();
        return false;
    }

    if (event->type() != QEvent::KeyPress) {
        return QMainWindow::eventFilter(watched, event);
    }

    QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
    switch (keyEvent->key()) {
    case Qt::Key_Left:
        showPreviousImage();
        return true;
    case Qt::Key_Right:
        showNextImage();
        return true;
    case Qt::Key_Space:
        toggleVideoPlayback();
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        copyCurrentImage();
        return true;
    default:
        return QMainWindow::eventFilter(watched, event);
    }
}

void MainWindow::selectInputFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(
        this, "Select Input Folder", inputFolder);

    if (folder.isEmpty()) {
        return;
    }

    inputFolder = folder;
    const QModelIndex rootIndex = inputModel->setRootPath(inputFolder);
    ui->inputTreeView->setRootIndex(rootIndex);
    loadImagesFromInput();
    showCurrentImage();
}

void MainWindow::selectOutputFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(
        this, "Select Output Folder", outputFolder);

    if (folder.isEmpty()) {
        return;
    }

    outputFolder = folder;
    const QModelIndex rootIndex = outputModel->setRootPath(outputFolder);
    ui->outputTreeView->setRootIndex(rootIndex);
    updateButtonState();
}

void MainWindow::showPreviousImage()
{
    if (imageFiles.isEmpty()) {
        return;
    }

    mediaPlayer->stop();
    if (currentImageIndex < 0) {
        currentImageIndex = imageFiles.size() - 1;
    } else {
        --currentImageIndex;
        if (currentImageIndex < 0) {
            currentImageIndex = imageFiles.size() - 1;
        }
    }

    showCurrentImage();
}

void MainWindow::showNextImage()
{
    if (imageFiles.isEmpty()) {
        return;
    }

    mediaPlayer->stop();
    ++currentImageIndex;
    if (currentImageIndex >= imageFiles.size()) {
        currentImageIndex = -1;
    }

    showCurrentImage();
}

void MainWindow::copyCurrentImage()
{
    if (currentImageIndex < 0 || currentImageIndex >= imageFiles.size()) {
        return;
    }

    if (outputFolder.isEmpty()) {
        QMessageBox::warning(this, "Output Folder Required",
                             "Select an output folder before copying.");
        return;
    }

    const QString sourcePath = imageFiles.at(currentImageIndex);
    const QString targetPath = uniqueOutputPath(QFileInfo(sourcePath).fileName());

    if (!QFile::copy(sourcePath, targetPath)) {
        QMessageBox::critical(this, "Copy Failed",
                              "The selected image could not be copied.");
        return;
    }

    statusBar()->showMessage(QString("Copied to %1").arg(targetPath), 4000);
    showNextImage();
}

void MainWindow::loadImagesFromInput()
{
    imageFiles.clear();
    currentImageIndex = -1;

    if (inputFolder.isEmpty()) {
        updateButtonState();
        return;
    }

    const QStringList extensions = {
        "*.bmp", "*.gif", "*.jpeg", "*.jpg", "*.png", "*.webp",
        "*.avi", "*.m4v", "*.mkv", "*.mov", "*.mp4", "*.mpeg", "*.mpg", "*.webm", "*.wmv"
    };

    QDirIterator iterator(inputFolder, extensions, QDir::Files,
                          QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        imageFiles.append(iterator.next());
    }

    imageFiles.sort(Qt::CaseInsensitive);
    if (!imageFiles.isEmpty()) {
        currentImageIndex = 0;
    }

    updateButtonState();
}

void MainWindow::showCurrentImage()
{
    if (currentImageIndex < 0 || currentImageIndex >= imageFiles.size()) {
        mediaPlayer->stop();
        mediaStack->setCurrentWidget(ui->imagePreviewLabel);
        ui->imagePreviewLabel->clear();
        ui->imagePreviewLabel->setText(imageFiles.isEmpty()
                                           ? "No images found"
                                           : "Finished");
        updateVideoControls();
        updateButtonState();
        return;
    }

    const QString imagePath = imageFiles.at(currentImageIndex);
    if (isVideoFile(imagePath)) {
        mediaStack->setCurrentWidget(videoWidget);
        applyAudioOutputSettings();
        mediaPlayer->setSource(QUrl::fromLocalFile(imagePath));
        timelineSlider->setValue(0);
        updateVideoControls();
        updateButtonState();
        return;
    }

    mediaPlayer->stop();
    mediaStack->setCurrentWidget(ui->imagePreviewLabel);
    QPixmap pixmap(imagePath);

    if (pixmap.isNull()) {
        ui->imagePreviewLabel->clear();
        ui->imagePreviewLabel->setText("Unable to load image");
    } else {
        ui->imagePreviewLabel->setPixmap(
            pixmap.scaled(ui->imagePreviewLabel->size(),
                          Qt::KeepAspectRatio,
                          Qt::SmoothTransformation));
    }

    updateButtonState();
}

void MainWindow::updateButtonState()
{
    const bool hasCurrentImage =
        currentImageIndex >= 0 && currentImageIndex < imageFiles.size();

    ui->copyButton->setEnabled(hasCurrentImage && !outputFolder.isEmpty());
    ui->nextButton->setEnabled(hasCurrentImage);

    if (inputFolder.isEmpty()) {
        ui->statusLabel->setText("Select an input folder.");
    } else if (imageFiles.isEmpty()) {
        ui->statusLabel->setText("No photos or videos found in the input folder.");
    } else if (!hasCurrentImage) {
        ui->statusLabel->setText(QString("Finished %1 images.").arg(imageFiles.size()));
    } else {
        ui->statusLabel->setText(
            QString("%1 of %2: %3")
                .arg(currentImageIndex + 1)
                .arg(imageFiles.size())
                .arg(QFileInfo(imageFiles.at(currentImageIndex)).fileName()));
    }
}

void MainWindow::toggleVideoPlayback()
{
    if (currentImageIndex < 0 || currentImageIndex >= imageFiles.size()
        || !isVideoFile(imageFiles.at(currentImageIndex))) {
        return;
    }

    if (mediaPlayer->playbackState() == QMediaPlayer::PlayingState) {
        mediaPlayer->pause();
    } else {
        applyAudioOutputSettings();
        mediaPlayer->play();
    }
}

void MainWindow::setVideoPosition(int position)
{
    mediaPlayer->setPosition(position);
}

void MainWindow::setVideoVolume(int volume)
{
    Q_UNUSED(volume);
    applyAudioOutputSettings();
}

void MainWindow::selectAudioDevice(int index)
{
    if (index < 0) {
        return;
    }

    const QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
    if (index >= devices.size()) {
        return;
    }

    audioOutput->setDevice(devices.at(index));
    applyAudioOutputSettings();
    statusBar()->showMessage(QString("Audio output: %1").arg(devices.at(index).description()),
                             4000);
}

void MainWindow::refreshAudioDevices()
{
    const QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
    const QByteArray currentDeviceId = audioOutput->device().id();

    audioDeviceCombo->blockSignals(true);
    audioDeviceCombo->clear();

    int selectedIndex = -1;
    for (int index = 0; index < devices.size(); ++index) {
        const QAudioDevice &device = devices.at(index);
        audioDeviceCombo->addItem(device.description());
        if (device.id() == currentDeviceId) {
            selectedIndex = index;
        }
    }

    if (selectedIndex < 0 && !devices.isEmpty()) {
        const QAudioDevice defaultDevice = QMediaDevices::defaultAudioOutput();
        for (int index = 0; index < devices.size(); ++index) {
            if (devices.at(index).id() == defaultDevice.id()) {
                selectedIndex = index;
                break;
            }
        }
    }

    audioDeviceCombo->setEnabled(!devices.isEmpty());
    audioDeviceCombo->setCurrentIndex(selectedIndex);
    audioDeviceCombo->blockSignals(false);

    if (selectedIndex >= 0) {
        audioOutput->setDevice(devices.at(selectedIndex));
    } else {
        ui->statusLabel->setText("No audio output device found.");
    }
    applyAudioOutputSettings();
}

void MainWindow::applyAudioOutputSettings()
{
    audioOutput->setMuted(false);
    audioOutput->setVolume(volumeSlider->value() / 100.0);
    mediaPlayer->setAudioOutput(audioOutput);
}

void MainWindow::updateVideoPosition(qint64 position)
{
    if (!timelineSlider->isSliderDown()) {
        timelineSlider->setValue(static_cast<int>(position));
    }
    timeLabel->setText(QString("%1 / %2")
                           .arg(formatDuration(position),
                                formatDuration(mediaPlayer->duration())));
}

void MainWindow::updateVideoDuration(qint64 duration)
{
    timelineSlider->setRange(0, static_cast<int>(duration));
    timeLabel->setText(QString("%1 / %2")
                           .arg(formatDuration(mediaPlayer->position()),
                                formatDuration(duration)));
}

void MainWindow::updateVideoControls()
{
    const bool isVideo =
        currentImageIndex >= 0 && currentImageIndex < imageFiles.size()
        && isVideoFile(imageFiles.at(currentImageIndex));

    playPauseButton->setVisible(isVideo);
    timelineSlider->setVisible(isVideo);
    timeLabel->setVisible(isVideo);
    volumeLabel->setVisible(isVideo);
    volumeSlider->setVisible(isVideo);
    audioDeviceCombo->setVisible(isVideo);
    playPauseButton->setText(mediaPlayer->playbackState() == QMediaPlayer::PlayingState
                                 ? "Pause"
                                 : "Play");
}

bool MainWindow::isVideoFile(const QString &filePath) const
{
    const QString suffix = QFileInfo(filePath).suffix().toLower();
    static const QStringList videoExtensions = {
        "avi", "m4v", "mkv", "mov", "mp4", "mpeg", "mpg", "webm", "wmv"
    };
    return videoExtensions.contains(suffix);
}

QString MainWindow::formatDuration(qint64 milliseconds) const
{
    const qint64 totalSeconds = milliseconds / 1000;
    const qint64 seconds = totalSeconds % 60;
    const qint64 minutes = (totalSeconds / 60) % 60;
    const qint64 hours = totalSeconds / 3600;

    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }

    return QString("%1:%2")
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

QString MainWindow::uniqueOutputPath(const QString &fileName) const
{
    const QFileInfo fileInfo(fileName);
    const QString baseName = fileInfo.completeBaseName();
    const QString suffix = fileInfo.suffix();
    QDir outputDir(outputFolder);

    QString candidate = outputDir.filePath(fileName);
    int counter = 1;

    while (QFileInfo::exists(candidate)) {
        const QString numberedName = suffix.isEmpty()
            ? QString("%1_%2").arg(baseName).arg(counter)
            : QString("%1_%2.%3").arg(baseName).arg(counter).arg(suffix);
        candidate = outputDir.filePath(numberedName);
        ++counter;
    }

    return candidate;
}
