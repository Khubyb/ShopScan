#include "MainWindow.h"

#include "BarcodeGenerator.h"
#include "BarcodeReader.h"
#include "CameraController.h"

#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>
#include <QPixmap>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSizePolicy>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildInterface();
    applyStyle();

    m_cameraController = new CameraController(this);

    connect(m_cameraController, &CameraController::frameReady,
            this, &MainWindow::handleCameraFrame);
    connect(m_cameraController, &CameraController::cameraError,
            this, [this](const QString &message) {
        showStatus(message, false);
    });

    if (!m_cameraController->hasCamera())
        showStatus("No camera detected. You can still use image upload.", false);
}

MainWindow::~MainWindow()
{
    stopCamera();
    
}

void MainWindow::buildInterface()
{
    setWindowTitle("ScanShop | Barcode Studio");
    resize(1120, 780);
    setMinimumSize(900, 650);

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);
    root->setContentsMargins(28, 22, 28, 22);
    root->setSpacing(16);

    QLabel *brand = new QLabel("SCANSHOP");
    brand->setObjectName("brand");
    QLabel *subtitle = new QLabel("BARCODE GENERATOR  •  BARCODE READER");
    subtitle->setObjectName("subtitle");

    root->addWidget(brand);
    root->addWidget(subtitle);

    m_statusLabel = new QLabel("Ready. Generate or scan a six-digit barcode.");
    m_statusLabel->setObjectName("status");
    root->addWidget(m_statusLabel);

    QHBoxLayout *sections = new QHBoxLayout;
    sections->setSpacing(16);

    // LEFT PANEL: BARCODE GENERATOR
    QFrame *generatorPanel = new QFrame;
    generatorPanel->setObjectName("panel");
    QVBoxLayout *generatorLayout = new QVBoxLayout(generatorPanel);
    generatorLayout->setContentsMargins(20, 20, 20, 20);
    generatorLayout->setSpacing(12);

    QLabel *generatorTitle = new QLabel("01  Generate Barcode");
    generatorTitle->setObjectName("sectionTitle");
    generatorLayout->addWidget(generatorTitle);

    QLabel *generatorHint = new QLabel(
        "Enter a six-digit number. The first digit must be 1–9.");
    generatorHint->setObjectName("hint");
    generatorHint->setWordWrap(true);
    generatorLayout->addWidget(generatorHint);

    m_numberInput = new QLineEdit;
    m_numberInput->setPlaceholderText("e.g. 123456");
    m_numberInput->setMaxLength(6);
    m_numberInput->setObjectName("numberInput");
    m_numberInput->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[0-9]{0,6}"),
                                        m_numberInput));
    generatorLayout->addWidget(m_numberInput);

    QPushButton *generateButton = new QPushButton("Generate Barcode");
    generateButton->setObjectName("primaryButton");
    generatorLayout->addWidget(generateButton);
    connect(generateButton, &QPushButton::clicked,
            this, &MainWindow::generateBarcode);

    m_barcodePreview = new QLabel("Your barcode will appear here");
    m_barcodePreview->setObjectName("preview");
    m_barcodePreview->setAlignment(Qt::AlignCenter);
    m_barcodePreview->setMinimumHeight(210);
    m_barcodePreview->setWordWrap(true);
    generatorLayout->addWidget(m_barcodePreview, 1);

    m_generatedResult = new QLabel("Generated number: —");
    m_generatedResult->setObjectName("result");
    generatorLayout->addWidget(m_generatedResult);

    m_saveButton = new QPushButton("Save Barcode as PNG");
    m_saveButton->setObjectName("secondaryButton");
    m_saveButton->setEnabled(false);
    generatorLayout->addWidget(m_saveButton);
    connect(m_saveButton, &QPushButton::clicked,
            this, &MainWindow::saveBarcodeImage);

    // RIGHT PANEL: BARCODE READER
    QFrame *readerPanel = new QFrame;
    readerPanel->setObjectName("panel");
    QVBoxLayout *readerLayout = new QVBoxLayout(readerPanel);
    readerLayout->setContentsMargins(20, 20, 20, 20);
    readerLayout->setSpacing(12);

    QLabel *readerTitle = new QLabel("02  Read Barcode");
    readerTitle->setObjectName("sectionTitle");
    readerLayout->addWidget(readerTitle);

    QLabel *readerHint = new QLabel(
        "Upload a barcode image or use your laptop camera.");
    readerHint->setObjectName("hint");
    readerHint->setWordWrap(true);
    readerLayout->addWidget(readerHint);

    QPushButton *uploadButton = new QPushButton("Upload Barcode Image");
    uploadButton->setObjectName("primaryButton");
    readerLayout->addWidget(uploadButton);
    connect(uploadButton, &QPushButton::clicked,
            this, &MainWindow::uploadBarcodeImage);

    m_uploadedPreview = new QLabel("Uploaded image preview");
    m_uploadedPreview->setObjectName("preview");
    m_uploadedPreview->setAlignment(Qt::AlignCenter);
    m_uploadedPreview->setMinimumHeight(125);
    readerLayout->addWidget(m_uploadedPreview);

    QHBoxLayout *cameraButtons = new QHBoxLayout;
    QPushButton *startCameraButton = new QPushButton("Start Camera");
    startCameraButton->setObjectName("secondaryButton");
    m_stopCameraButton = new QPushButton("Stop Camera");
    m_stopCameraButton->setObjectName("secondaryButton");
    m_stopCameraButton->setEnabled(false);
    cameraButtons->addWidget(startCameraButton);
    cameraButtons->addWidget(m_stopCameraButton);
    readerLayout->addLayout(cameraButtons);

    connect(startCameraButton, &QPushButton::clicked,
            this, &MainWindow::startCamera);
    connect(m_stopCameraButton, &QPushButton::clicked,
            this, &MainWindow::stopCamera);

    m_cameraPreview = new QLabel("Camera preview");
    m_cameraPreview->setObjectName("preview");
    m_cameraPreview->setAlignment(Qt::AlignCenter);
    m_cameraPreview->setMinimumHeight(145);
    readerLayout->addWidget(m_cameraPreview, 1);

    m_readerResult = new QLabel("Detected number: —");
    m_readerResult->setObjectName("result");
    readerLayout->addWidget(m_readerResult);

    sections->addWidget(generatorPanel, 1);
    sections->addWidget(readerPanel, 1);
    root->addLayout(sections, 1);

    QLabel *footer = new QLabel(
        "SCanshop  •  Increment 1  •  Code 39 barcode implementation using Qt and C++");
    footer->setObjectName("footer");
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);

    setCentralWidget(central);
}

void MainWindow::applyStyle()
{
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background: #f3f6fb;
            color: #172033;
            font-family: "Segoe UI";
        }
        QLabel#brand {
            color: #173b72;
            font-size: 28px;
            font-weight: 800;
            letter-spacing: 3px;
        }
        QLabel#subtitle {
            color: #71809a;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 2px;
        }
        QLabel#status {
            background: #e7effb;
            color: #244d83;
            border: 1px solid #d5e2f5;
            border-radius: 8px;
            padding: 10px;
        }
        QFrame#panel {
            background: white;
            border: 1px solid #e2e8f0;
            border-radius: 14px;
        }
        QLabel#sectionTitle {
            color: #173b72;
            font-size: 17px;
            font-weight: 700;
        }
        QLabel#hint, QLabel#footer {
            color: #758198;
            font-size: 11px;
        }
        QLineEdit#numberInput {
            background: #f8faff;
            border: 1px solid #cbd7e8;
            border-radius: 8px;
            padding: 12px;
            font-size: 18px;
            letter-spacing: 3px;
        }
        QLineEdit#numberInput:focus {
            border: 2px solid #3478d4;
        }
        QLabel#preview {
            background: #f8faff;
            border: 1px dashed #cbd7e8;
            border-radius: 9px;
            color: #8491a6;
            padding: 8px;
        }
        QLabel#result {
            color: #173b72;
            background: #edf4ff;
            border-radius: 7px;
            padding: 10px;
            font-weight: 700;
        }
        QPushButton {
            border: 0;
            border-radius: 8px;
            padding: 11px;
            font-weight: 700;
        }
        QPushButton#primaryButton {
            background: #2463b5;
            color: white;
        }
        QPushButton#primaryButton:hover {
            background: #194f96;
        }
        QPushButton#secondaryButton {
            background: #e9f0fa;
            color: #244d83;
        }
        QPushButton#secondaryButton:hover {
            background: #dce8f8;
        }
        QPushButton:disabled {
            background: #e5e7eb;
            color: #9ca3af;
        }
    )");
}

void MainWindow::generateBarcode()
{
    const QString number = m_numberInput->text();

    if (!BarcodeGenerator::isValidNumber(number)) {
        QMessageBox::warning(this, "Invalid Number",
                             "Enter exactly six digits. The first digit cannot be zero.");
        return;
    }

    m_generatedImage = BarcodeGenerator::generate(number);

    if (m_generatedImage.isNull()) {
        showStatus("Barcode generation failed.", false);
        return;
    }

    m_barcodePreview->setPixmap(
        QPixmap::fromImage(m_generatedImage).scaled(
            m_barcodePreview->size(), Qt::KeepAspectRatio,
            Qt::SmoothTransformation));

    m_generatedResult->setText("Generated number: " + number);
    m_saveButton->setEnabled(true);
    showStatus("Barcode generated successfully.", true);
}

void MainWindow::uploadBarcodeImage()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this, "Select Barcode Image", QString(),
        "Images (*.png *.jpg *.jpeg *.bmp)");

    if (filePath.isEmpty())
        return;

    QImage image(filePath);
    if (image.isNull()) {
        QMessageBox::warning(this, "Image Error",
                             "The selected image could not be opened.");
        return;
    }

    m_uploadedPreview->setPixmap(
        QPixmap::fromImage(image).scaled(
            m_uploadedPreview->size(), Qt::KeepAspectRatio,
            Qt::SmoothTransformation));

    const QString number = BarcodeReader::decodeImage(image);
    showDecodedNumber(number);
}

void MainWindow::saveBarcodeImage()
{
    if (m_generatedImage.isNull())
        return;

    const QString filePath = QFileDialog::getSaveFileName(
        this, "Save Barcode", "barcode.png", "PNG Image (*.png)");

    if (filePath.isEmpty())
        return;

    QString finalPath = filePath;
    if (!finalPath.endsWith(".png", Qt::CaseInsensitive))
        finalPath += ".png";

    if (BarcodeGenerator::savePng(m_generatedImage, finalPath))
        showStatus("Barcode saved: " + finalPath, true);
    else
        showStatus("Could not save the barcode image.", false);
}

void MainWindow::startCamera()
{
    if (!m_cameraController->hasCamera()) {
        showStatus("No camera is available on this device.", false);
        return;
    }

    m_cameraController->start();
    m_stopCameraButton->setEnabled(true);
    showStatus("Camera started. Hold a barcode in front of the camera.", true);
}

void MainWindow::stopCamera()
{
    if (m_cameraController)
        m_cameraController->stop();

    if (m_stopCameraButton)
        m_stopCameraButton->setEnabled(false);
}

void MainWindow::handleCameraFrame(const QImage &frame)
{
    m_cameraPreview->setPixmap(
        QPixmap::fromImage(frame).scaled(
            m_cameraPreview->size(), Qt::KeepAspectRatio,
            Qt::SmoothTransformation));

    const QString number = BarcodeReader::decodeImage(frame);
    if (!number.isEmpty())
        showDecodedNumber(number);
}

void MainWindow::showDecodedNumber(const QString &number)
{
    if (number.isEmpty()) {
        m_readerResult->setText("Detected number: Not found");
        showStatus("No valid six-digit Code 39 barcode detected.", false);
        return;
    }

    m_readerResult->setText("Detected number: " + number);
    showStatus("Barcode read successfully.", true);
}

void MainWindow::showStatus(const QString &message, bool success)
{
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(
        success
            ? "background:#e7f6ed;color:#17653a;border:1px solid #c9ead5;"
              "border-radius:8px;padding:10px;"
            : "background:#fff1f0;color:#a3322b;border:1px solid #f3d0cd;"
              "border-radius:8px;padding:10px;");
}
