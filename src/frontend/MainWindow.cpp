#include "MainWindow.h"

#include "BarcodeGenerator.h"
#include "BarcodeReader.h"
#include "CameraWidget.h"
#include "ImagePreview.h"
#include "OrderPage.h"
#include "ProductDescriptionDialog.h"
#include "ProductRepository.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>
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
//  Helper: returns "<dir>/<base>.png", or "<dir>/<base>_1.png",
//  "<dir>/<base>_2.png" ... so an older picture is never overwritten.
// ─────────────────────────────────────────────────────────────
static QString uniquePngPath(const QString &dir, const QString &base)
{
    const QDir d(dir);
    QString candidate = d.filePath(base + ".png");
    for (int n = 1; QFileInfo::exists(candidate); ++n)
        candidate = d.filePath(QString("%1_%2.png").arg(base).arg(n));
    return candidate;
}

// ─────────────────────────────────────────────────────────────
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_mode = ThemeManager::loadSavedMode();

    // ── Data directory ───────────────────────────────────────
    // Prefer the project's source data directory if it exists, so changes
    // are directly visible in the project repository that developers inspect.
    const QString devDataDir = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../data");
    if (QFileInfo::exists(devDataDir + "/Product.txt")) {
        m_dataDir = devDataDir;
    } else {
        m_dataDir = QCoreApplication::applicationDirPath() + "/data";
        QDir().mkpath(m_dataDir);
    }

    // ── Product repository ────────────────────────────────────
    QString productPath = m_dataDir + "/Product.txt";
    m_productRepo = new ProductRepository(productPath);
    m_productRepo->load();

    buildInterface();
    applyTheme();
}

MainWindow::~MainWindow()
{
    delete m_productRepo;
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
    m_navReadBtn     = makeSideNavButton(QString::fromUtf8("\u25CE"), "Read Barcode");
    m_navPosBtn      = makeSideNavButton(QString::fromUtf8("\u2302"), "POS / Order");

    sideLayout->addWidget(m_navGenerateBtn);
    sideLayout->addWidget(m_navReadBtn);

    // ── POS section ──────────────────────────────────────────
    QFrame *posDivider = new QFrame;
    posDivider->setObjectName("divider");
    posDivider->setFixedHeight(1);
    sideLayout->addWidget(posDivider);

    QLabel *posSectionLbl = new QLabel("POINT OF SALE");
    posSectionLbl->setObjectName("sideSection");
    posSectionLbl->setContentsMargins(20, 16, 20, 6);
    sideLayout->addWidget(posSectionLbl);

    sideLayout->addWidget(m_navPosBtn);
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

    // Save button
    m_saveButton = new QPushButton("  Save Barcode as PNG");
    m_saveButton->setObjectName("primaryButton");   // blue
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

    QLabel *readTitle = new QLabel("Read Barcode");
    readTitle->setObjectName("pageTitle");
    readLayout->addWidget(readTitle);

    QLabel *readSub = new QLabel(
        "Upload a barcode image, or press Start Camera and show the barcode to the camera. "
        "The number is read automatically.");
    readSub->setObjectName("pageSubtitle");
    readSub->setWordWrap(true);
    readLayout->addWidget(readSub);

    // ── BIG detected-number display ──────────────────────────
    m_bigNumberLabel = new QLabel("—");
    m_bigNumberLabel->setObjectName("bigNumber");
    m_bigNumberLabel->setAlignment(Qt::AlignCenter);
    m_bigNumberLabel->setMinimumHeight(70);
    readLayout->addWidget(m_bigNumberLabel);

    // ── Upload section ───────────────────────────────────────
    QHBoxLayout *uploadRow = new QHBoxLayout;
    QPushButton *uploadButton = new QPushButton("  Upload Barcode Image");
    uploadButton->setObjectName("primaryButton");
    uploadButton->setMinimumHeight(44);
    connect(uploadButton, &QPushButton::clicked, this, &MainWindow::uploadBarcodeImage);
    uploadRow->addWidget(uploadButton, 1);
    readLayout->addLayout(uploadRow);

    // Upload image and live camera previews side by side
    QWidget *uploadPanel = new QWidget;
    QVBoxLayout *uploadPanelLayout = new QVBoxLayout(uploadPanel);
    uploadPanelLayout->setContentsMargins(0, 0, 0, 0);
    uploadPanelLayout->setSpacing(8);

    QLabel *uploadTitle = new QLabel("Uploaded Image");
    uploadTitle->setObjectName("pageSubtitle");
    uploadPanelLayout->addWidget(uploadTitle);

    m_uploadedPreview = new ImagePreview("Uploaded image will appear here");
    m_uploadedPreview->setMinimumHeight(240);
    m_uploadedPreview->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QWidget *uploadWrap = makePreviewWithClose(m_uploadedPreview, m_clearUploadBtn);
    connect(m_clearUploadBtn, &QPushButton::clicked, this, &MainWindow::clearUploadedImage);
    uploadPanelLayout->addWidget(uploadWrap, 1);

    m_cameraWidget = new CameraWidget;
    connect(m_cameraWidget, &CameraWidget::scanningStarted, this, [this] {
        m_bigNumberLabel->setText("—");
        m_statusKind = ThemeManager::StatusKind::Info;
        m_statusLabel->setText("Camera starting. Hold the barcode steady in front of it.");
        m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
    });
    connect(m_cameraWidget, &CameraWidget::barcodeDetected,
            this, &MainWindow::showDecodedNumber);
    connect(m_cameraWidget, &CameraWidget::cameraError,
            this, [this](const QString &message) {
                showStatus(message, false);
            });

    QHBoxLayout *previewRow = new QHBoxLayout;
    previewRow->setSpacing(14);
    previewRow->addWidget(uploadPanel, 1);
    previewRow->addWidget(m_cameraWidget, 1);
    readLayout->addLayout(previewRow, 1);

    m_pages->addWidget(readPage);       // index 1

    // ════════════════════════════════════════════════════════
    //  PAGE 2 : POS / RECORD ORDER
    // ════════════════════════════════════════════════════════
    // Data directory resolving (mirrors constructor logic so it also works
    // when buildInterface() is called early in the ctor chain)
    QString dataDir = m_dataDir;
    if (dataDir.isEmpty())
        dataDir = QCoreApplication::applicationDirPath() + "/data";

    m_orderPage = new OrderPage(m_productRepo, dataDir);
    connect(m_orderPage, &OrderPage::statusMessage,
            this, [this](const QString &text, bool ok) {
                showStatus(text, ok);
            });
    m_pages->addWidget(m_orderPage);    // index 2

    rootRow->addWidget(contentArea, 1);
    setCentralWidget(central);

    // Wire sidebar navigation
    connect(m_navGenerateBtn, &QPushButton::clicked, this, [this]{ switchPage(0); });
    connect(m_navReadBtn,     &QPushButton::clicked, this, [this]{ switchPage(1); });
    connect(m_navPosBtn,      &QPushButton::clicked, this, [this]{ switchPage(2); });

    switchPage(0);  // start on Generate page
}

// ─────────────────────────────────────────────────────────────
void MainWindow::switchPage(int index)
{
    m_currentPage = index;
    m_pages->setCurrentIndex(index);

    m_navGenerateBtn->setChecked(index == 0);
    m_navReadBtn->setChecked(index == 1);
    m_navPosBtn->setChecked(index == 2);

    // Stop cameras when leaving their respective pages
    if (index != 1)
        m_cameraWidget->stopCamera();
    if (index != 2 && m_orderPage)
        m_orderPage->stopCamera();

    // Pass the current stylesheet to the POS page so dialogs it opens inherit it.
    if (m_orderPage)
        m_orderPage->setAppStyleSheet(ThemeManager::styleSheet(m_mode));

    if (m_statusKind == ThemeManager::StatusKind::Info) {
        QString msg;
        switch (index) {
        case 0: msg = "Enter a 6-digit number and click Generate."; break;
        case 1: msg = "Upload an image or scan a barcode using your camera."; break;
        case 2: msg = "Scan barcodes or enter them manually to build an order."; break;
        default: break;
        }
        m_statusLabel->setText(msg);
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

    // Keep the POS page dialogs in sync with the chosen theme
    if (m_orderPage)
        m_orderPage->setAppStyleSheet(ThemeManager::styleSheet(m_mode));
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
    m_generatedNumber = number;

    if (m_generatedImage.isNull()) {
        showStatus("Barcode generation failed.", false);
        return;
    }

    m_barcodePreview->setImage(m_generatedImage);
    m_clearGenBtn->setVisible(true);       // show ✕
    m_saveButton->setEnabled(true);
    showStatus("Barcode generated successfully.", true);
}

void MainWindow::clearGeneratedBarcode()
{
    m_generatedImage = QImage();
    m_generatedNumber.clear();
    m_barcodePreview->clearImage();
    m_clearGenBtn->setVisible(false);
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

    // Pictures go to one tidy folder (Pictures/ShopScan) instead of the project
    // folder. The last folder the user chose is remembered.
    QSettings settings;
    const QString defaultDir =
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/ShopScan";
    QString dir = settings.value("saveDir", defaultDir).toString();
    if (!QDir(dir).exists() && !QDir().mkpath(dir))
        dir = QDir::homePath();

    // Suggested name contains the number and is never an existing file,
    // so every new barcode is stored as its own picture:
    //   barcode_123456.png, barcode_123456_1.png, barcode_654321.png ...
    const QString suggested = uniquePngPath(dir, "barcode_" + m_generatedNumber);

    const QString filePath = QFileDialog::getSaveFileName(
        this, "Save Barcode", suggested, "PNG Image (*.png)");

    if (filePath.isEmpty())
        return;

    QString finalPath = filePath;
    if (!finalPath.endsWith(".png", Qt::CaseInsensitive))
        finalPath += ".png";

    if (BarcodeGenerator::savePng(m_generatedImage, finalPath)) {
        settings.setValue("saveDir", QFileInfo(finalPath).absolutePath());
        showStatus("Barcode saved: " + QDir::toNativeSeparators(finalPath), true);
    } else {
        showStatus("Could not save the barcode image.", false);
    }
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
    m_statusKind = ThemeManager::StatusKind::Info;
    m_statusLabel->setText("Upload an image to read a barcode.");
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
}

void MainWindow::showDecodedNumber(const QString &number)
{
    if (number.isEmpty()) {
        m_bigNumberLabel->setText("—");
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
    showStatus("Barcode read successfully: " + number, true);
}

void MainWindow::showStatus(const QString &message, bool success)
{
    m_statusKind = success ? ThemeManager::StatusKind::Success
                           : ThemeManager::StatusKind::Error;
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
}
