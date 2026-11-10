#include "MainWindow.h"

#include "BarcodeGenerator.h"
#include "BarcodeReader.h"
#include "CameraController.h"
#include "ImagePreview.h"

#include <QFileDialog>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSizePolicy>


// ─────────────────────────────────────────────────────────────
//  Helper: styled sidebar nav button
// ─────────────────────────────────────────────────────────────
static QPushButton *makeSideNavButton(const QString &icon, const QString &label)
{
    auto *btn = new QPushButton(icon + "  " + label);
    btn->setObjectName("navButton");
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(50);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return btn;
}

// ─────────────────────────────────────────────────────────────
//  Helper: wrap an ImagePreview inside a QWidget that has a
//  floating ✕ close button in its top-right corner.
//  Returns the outer container widget; *closeBtn is set to the
//  created button so callers can connect to its clicked() signal.
// ─────────────────────────────────────────────────────────────
static QWidget *makePreviewWithClose(ImagePreview *preview,
                                     QPushButton *&closeBtn)
{
    QWidget *container = new QWidget;
    container->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // The ImagePreview fills the whole container
    QVBoxLayout *lay = new QVBoxLayout(container);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(preview);

    // Floating ✕ button – parented to container so it floats on top
    closeBtn = new QPushButton(QString::fromUtf8("\u2715"), container);
    closeBtn->setObjectName("closePreviewBtn");
    closeBtn->setFixedSize(26, 26);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setVisible(false);   // shown only when there is content
    closeBtn->raise();

    // Position it in the top-right corner whenever the container is resized
    QObject::connect(container, &QWidget::destroyed, [](){});  // keep lambda active
    // We reposition in resizeEvent via an event filter approach:
    // For simplicity we position it after first show via a fixed offset.
    // The actual repositioning is done in MainWindow::resizeEvent / showEvent,
    // but for a clean solution we override via installEventFilter below.
    // ── Position the button ──────────────────────────────────
    // We use an event-filter object (a small lambda-based approach via
    // QObject subclass) to track resize events on the container.
    struct Positioner : public QObject {
        QPushButton *btn;
        Positioner(QWidget *watched, QPushButton *b) : QObject(watched), btn(b) {
            watched->installEventFilter(this);
        }
        bool eventFilter(QObject *obj, QEvent *ev) override {
            if (ev->type() == QEvent::Resize || ev->type() == QEvent::Show) {
                auto *w = static_cast<QWidget*>(obj);
                btn->move(w->width() - btn->width() - 6, 6);
            }
            return false;
        }
    };
    new Positioner(container, closeBtn);

    return container;
}

// ─────────────────────────────────────────────────────────────
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_mode = ThemeManager::loadSavedMode();

    buildInterface();
    applyTheme();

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

// ─────────────────────────────────────────────────────────────
//  Build the whole interface
// ─────────────────────────────────────────────────────────────
void MainWindow::buildInterface()
{
    setWindowTitle("ShopScan | Barcode Studio");
    resize(1140, 800);
    setMinimumSize(920, 680);

    // ── Root widget ──────────────────────────────────────────
    QWidget *central = new QWidget(this);
    QHBoxLayout *rootRow = new QHBoxLayout(central);
    rootRow->setContentsMargins(0, 0, 0, 0);
    rootRow->setSpacing(0);

    // ═══════════════════════════════════════════════════════
    //  LEFT SIDEBAR
    // ═══════════════════════════════════════════════════════
    QFrame *sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);

    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->setSpacing(0);

    // Logo / brand area
    QWidget *logoArea = new QWidget;
    logoArea->setObjectName("logoArea");
    QVBoxLayout *logoLayout = new QVBoxLayout(logoArea);
    logoLayout->setContentsMargins(20, 28, 20, 20);
    logoLayout->setSpacing(4);

    QLabel *brand = new QLabel("ShopScan");
    brand->setObjectName("brand");
    QLabel *tagline = new QLabel("Inventory & Barcode");
    tagline->setObjectName("tagline");

    logoLayout->addWidget(brand);
    logoLayout->addWidget(tagline);
    sideLayout->addWidget(logoArea);

    QFrame *div1 = new QFrame;
    div1->setObjectName("divider");
    div1->setFixedHeight(1);
    sideLayout->addWidget(div1);

    QLabel *sectionLbl = new QLabel("BARCODE");
    sectionLbl->setObjectName("sideSection");
    sectionLbl->setContentsMargins(20, 16, 20, 6);
    sideLayout->addWidget(sectionLbl);

    m_navGenerateBtn = makeSideNavButton(QString::fromUtf8("\u2588\u2588\u2588"), "Generate");
    m_navReadBtn     = makeSideNavButton(QString::fromUtf8("\u25CE"), "Read / Scan");

    sideLayout->addWidget(m_navGenerateBtn);
    sideLayout->addWidget(m_navReadBtn);
    sideLayout->addStretch();

    QFrame *div2 = new QFrame;
    div2->setObjectName("divider");
    div2->setFixedHeight(1);
    sideLayout->addWidget(div2);

    m_themeButton = new QPushButton;
    m_themeButton->setObjectName("themeToggle");
    m_themeButton->setCursor(Qt::PointingHandCursor);
    m_themeButton->setMinimumHeight(50);
    connect(m_themeButton, &QPushButton::clicked, this, &MainWindow::toggleTheme);
    sideLayout->addWidget(m_themeButton);

    rootRow->addWidget(sidebar);

    // ═══════════════════════════════════════════════════════
    //  RIGHT CONTENT AREA
    // ═══════════════════════════════════════════════════════
    QWidget *contentArea = new QWidget;
    contentArea->setObjectName("contentArea");
    QVBoxLayout *contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(32, 28, 32, 24);
    contentLayout->setSpacing(16);

    // Status bar (top-right)
    QHBoxLayout *topBar = new QHBoxLayout;
    m_statusLabel = new QLabel("Ready.");
    m_statusLabel->setObjectName("status");
    topBar->addStretch();
    topBar->addWidget(m_statusLabel);
    contentLayout->addLayout(topBar);

    // Stacked pages
    m_pages = new QStackedWidget;
    contentLayout->addWidget(m_pages, 1);

    // ════════════════════════════════════════════════════════
    //  PAGE 0 : GENERATE BARCODE
    // ════════════════════════════════════════════════════════
    QWidget *generatePage = new QWidget;
    QVBoxLayout *genLayout = new QVBoxLayout(generatePage);
    genLayout->setContentsMargins(0, 0, 0, 0);
    genLayout->setSpacing(18);

    QLabel *genTitle = new QLabel("Generate Barcode");
    genTitle->setObjectName("pageTitle");
    genLayout->addWidget(genTitle);

    QLabel *genSub = new QLabel(
        "Enter a 6-digit number to create a Code 39 barcode. The first digit must be 1–9.");
    genSub->setObjectName("pageSubtitle");
    genSub->setWordWrap(true);
    genLayout->addWidget(genSub);

    // Input row
    QHBoxLayout *inputRow = new QHBoxLayout;
    m_numberInput = new QLineEdit;
    m_numberInput->setPlaceholderText("e.g.  1 2 3 4 5 6");
    m_numberInput->setMaxLength(6);
    m_numberInput->setObjectName("numberInput");
    m_numberInput->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[0-9]{0,6}"),
                                        m_numberInput));

    QPushButton *generateButton = new QPushButton("Generate");
    generateButton->setObjectName("primaryButton");
    generateButton->setMinimumHeight(48);
    connect(generateButton, &QPushButton::clicked, this, &MainWindow::generateBarcode);

    inputRow->addWidget(m_numberInput, 1);
    inputRow->addWidget(generateButton);
    genLayout->addLayout(inputRow);

    // Barcode preview with floating ✕
    m_barcodePreview = new ImagePreview("Your barcode will appear here");
    m_barcodePreview->setMinimumHeight(200);
    QWidget *genPreviewWrap = makePreviewWithClose(m_barcodePreview, m_clearGenBtn);
    connect(m_clearGenBtn, &QPushButton::clicked, this, &MainWindow::clearGeneratedBarcode);
    genLayout->addWidget(genPreviewWrap, 1);

    // Result label
    m_generatedResult = new QLabel("Generated number: —");
    m_generatedResult->setObjectName("result");
    genLayout->addWidget(m_generatedResult);

    // Save button
    m_saveButton = new QPushButton("  Save Barcode as PNG");
    m_saveButton->setObjectName("secondaryButton");
    m_saveButton->setEnabled(false);
    m_saveButton->setMinimumHeight(44);
    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::saveBarcodeImage);
    genLayout->addWidget(m_saveButton);

    m_pages->addWidget(generatePage);   // index 0

    // ════════════════════════════════════════════════════════
    //  PAGE 1 : READ BARCODE
    // ════════════════════════════════════════════════════════
    QWidget *readPage = new QWidget;
    QVBoxLayout *readLayout = new QVBoxLayout(readPage);
    readLayout->setContentsMargins(0, 0, 0, 0);
    readLayout->setSpacing(14);

    QLabel *readTitle = new QLabel("Read / Scan Barcode");
    readTitle->setObjectName("pageTitle");
    readLayout->addWidget(readTitle);

    QLabel *readSub = new QLabel(
        "Upload a barcode image or scan one live with your laptop camera.");
    readSub->setObjectName("pageSubtitle");
    readSub->setWordWrap(true);
    readLayout->addWidget(readSub);

    // ── BIG detected-number display ──────────────────────────
    m_bigNumberLabel = new QLabel("—");
    m_bigNumberLabel->setObjectName("bigNumber");
    m_bigNumberLabel->setAlignment(Qt::AlignCenter);
    m_bigNumberLabel->setMinimumHeight(90);
    readLayout->addWidget(m_bigNumberLabel);

    // Small detected-number text label (secondary)
    m_readerResult = new QLabel("Detected number: —");
    m_readerResult->setObjectName("result");
    readLayout->addWidget(m_readerResult);

    // ── Upload section ───────────────────────────────────────
    QHBoxLayout *uploadRow = new QHBoxLayout;
    QPushButton *uploadButton = new QPushButton("  Upload Barcode Image");
    uploadButton->setObjectName("primaryButton");
    uploadButton->setMinimumHeight(44);
    connect(uploadButton, &QPushButton::clicked, this, &MainWindow::uploadBarcodeImage);
    uploadRow->addWidget(uploadButton, 1);
    readLayout->addLayout(uploadRow);

    // Uploaded-image preview with floating ✕
    m_uploadedPreview = new ImagePreview("Uploaded image will appear here");
    m_uploadedPreview->setMinimumHeight(110);
    QWidget *uploadWrap = makePreviewWithClose(m_uploadedPreview, m_clearUploadBtn);
    connect(m_clearUploadBtn, &QPushButton::clicked, this, &MainWindow::clearUploadedImage);
    readLayout->addWidget(uploadWrap, 1);

    // ── Camera section ───────────────────────────────────────
    QHBoxLayout *cameraRow = new QHBoxLayout;
    cameraRow->setSpacing(10);
    QPushButton *startCamBtn = new QPushButton("  Start Camera");
    startCamBtn->setObjectName("secondaryButton");
    startCamBtn->setMinimumHeight(44);
    m_stopCameraButton = new QPushButton("  Stop Camera");
    m_stopCameraButton->setObjectName("secondaryButton");
    m_stopCameraButton->setEnabled(false);
    m_stopCameraButton->setMinimumHeight(44);
    cameraRow->addWidget(startCamBtn, 1);
    cameraRow->addWidget(m_stopCameraButton, 1);
    readLayout->addLayout(cameraRow);

    connect(startCamBtn,       &QPushButton::clicked, this, &MainWindow::startCamera);
    connect(m_stopCameraButton,&QPushButton::clicked, this, &MainWindow::stopCamera);

    // Camera preview with floating ✕
    m_cameraPreview = new ImagePreview("Camera preview will appear here");
    m_cameraPreview->setMinimumHeight(110);
    QWidget *camWrap = makePreviewWithClose(m_cameraPreview, m_clearCamBtn);
    connect(m_clearCamBtn, &QPushButton::clicked, this, &MainWindow::clearCameraPreview);
    readLayout->addWidget(camWrap, 1);

    m_pages->addWidget(readPage);       // index 1

    rootRow->addWidget(contentArea, 1);
    setCentralWidget(central);

    // Wire sidebar navigation
    connect(m_navGenerateBtn, &QPushButton::clicked, this, [this]{ switchPage(0); });
    connect(m_navReadBtn,     &QPushButton::clicked, this, [this]{ switchPage(1); });

    switchPage(0);  // start on Generate page
}

// ─────────────────────────────────────────────────────────────
void MainWindow::switchPage(int index)
{
    m_currentPage = index;
    m_pages->setCurrentIndex(index);

    m_navGenerateBtn->setChecked(index == 0);
    m_navReadBtn->setChecked(index == 1);

    if (m_statusKind == ThemeManager::StatusKind::Info) {
        m_statusLabel->setText(index == 0
                               ? "Enter a 6-digit number and click Generate."
                               : "Upload an image or use your camera to read a barcode.");
    }
}

// ─────────────────────────────────────────────────────────────
void MainWindow::applyTheme()
{
    setStyleSheet(ThemeManager::styleSheet(m_mode));
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));

    m_themeButton->setText(m_mode == ThemeManager::Mode::Light
                               ? QString::fromUtf8("\u263E  Dark mode")
                               : QString::fromUtf8("\u2600  Light mode"));
    m_themeButton->setToolTip("Switch between light and dark appearance");
}

void MainWindow::toggleTheme()
{
    m_mode = ThemeManager::toggled(m_mode);
    ThemeManager::saveMode(m_mode);
    applyTheme();
}

// ─────────────────────────────────────────────────────────────
//  GENERATE PAGE ACTIONS
// ─────────────────────────────────────────────────────────────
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

    m_barcodePreview->setImage(m_generatedImage);
    m_clearGenBtn->setVisible(true);       // show ✕
    m_generatedResult->setText("Generated number: " + number);
    m_saveButton->setEnabled(true);
    showStatus("Barcode generated successfully.", true);
}

void MainWindow::clearGeneratedBarcode()
{
    m_generatedImage = QImage();
    m_barcodePreview->clearImage();
    m_clearGenBtn->setVisible(false);
    m_generatedResult->setText("Generated number: —");
    m_saveButton->setEnabled(false);
    m_numberInput->clear();
    m_statusKind = ThemeManager::StatusKind::Info;
    m_statusLabel->setText("Enter a 6-digit number and click Generate.");
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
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

// ─────────────────────────────────────────────────────────────
//  READ PAGE ACTIONS
// ─────────────────────────────────────────────────────────────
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

    m_uploadedPreview->setImage(image);
    m_clearUploadBtn->setVisible(true);    // show ✕

    const QString number = BarcodeReader::decodeImage(image);
    showDecodedNumber(number);
}

void MainWindow::clearUploadedImage()
{
    m_uploadedPreview->clearImage();
    m_clearUploadBtn->setVisible(false);
    m_bigNumberLabel->setText("—");
    m_readerResult->setText("Detected number: —");
    m_statusKind = ThemeManager::StatusKind::Info;
    m_statusLabel->setText("Upload an image or use your camera to read a barcode.");
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
}

void MainWindow::startCamera()
{
    if (!m_cameraController->hasCamera()) {
        showStatus("No camera is available on this device.", false);
        return;
    }

    m_cameraController->start();
    m_stopCameraButton->setEnabled(true);
    m_clearCamBtn->setVisible(true);       // show ✕
    showStatus("Camera started. Hold a barcode in front of the camera.", true);
}

void MainWindow::stopCamera()
{
    if (m_cameraController)
        m_cameraController->stop();

    if (m_stopCameraButton)
        m_stopCameraButton->setEnabled(false);
}

void MainWindow::clearCameraPreview()
{
    stopCamera();
    m_cameraPreview->clearImage();
    m_clearCamBtn->setVisible(false);
    m_bigNumberLabel->setText("—");
    m_readerResult->setText("Detected number: —");
    m_statusKind = ThemeManager::StatusKind::Info;
    m_statusLabel->setText("Upload an image or use your camera to read a barcode.");
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
}

void MainWindow::handleCameraFrame(const QImage &frame)
{
    m_cameraPreview->setImage(frame);

    const QString number = BarcodeReader::decodeImage(frame);
    if (!number.isEmpty())
        showDecodedNumber(number);
}

void MainWindow::showDecodedNumber(const QString &number)
{
    if (number.isEmpty()) {
        m_bigNumberLabel->setText("—");
        m_readerResult->setText("Detected number: Not found");
        showStatus("No valid six-digit Code 39 barcode detected.", false);
        return;
    }

    // Show number spaced out for maximum clarity
    QString spaced;
    for (int i = 0; i < number.size(); ++i) {
        if (i > 0) spaced += "  ";
        spaced += number[i];
    }

    m_bigNumberLabel->setText(spaced);
    m_readerResult->setText("Detected number: " + number);
    showStatus("Barcode read successfully.", true);
}

void MainWindow::showStatus(const QString &message, bool success)
{
    m_statusKind = success ? ThemeManager::StatusKind::Success
                           : ThemeManager::StatusKind::Error;
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
}
