#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>

class QLabel;
class QLineEdit;
class QPushButton;
class CameraController;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void buildInterface();
    void applyStyle();
    void generateBarcode();
    void uploadBarcodeImage();
    void saveBarcodeImage();
    void startCamera();
    void stopCamera();
    void handleCameraFrame(const QImage &frame);
    void showDecodedNumber(const QString &number);
    void showStatus(const QString &message, bool success);

    QLineEdit *m_numberInput = nullptr;
    QLabel *m_barcodePreview = nullptr;
    QLabel *m_uploadedPreview = nullptr;
    QLabel *m_cameraPreview = nullptr;
    QLabel *m_generatedResult = nullptr;
    QLabel *m_readerResult = nullptr;
    QLabel *m_statusLabel = nullptr;

    QPushButton *m_saveButton = nullptr;
    QPushButton *m_stopCameraButton = nullptr;

    QImage m_generatedImage;
    CameraController *m_cameraController = nullptr;
};

#endif // MAINWINDOW_H
