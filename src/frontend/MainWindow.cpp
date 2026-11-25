#include "MainWindow.h"

#include "BarcodeGenerator.h"
#include "BarcodeReader.h"
#include "CameraWidget.h"
#include "ImagePreview.h"
#include "OrderPage.h"
#include "ProductDescriptionDialog.h"
#include "ProductRepository.h"
#include "CategoryRepository.h"
#include "CategoryManager.h"
#include "InventoryManager.h"
#include "SeasonRepository.h"
#include "SeasonManager.h"
#include "BillRepository.h"
#include "BillDetailRepository.h"
#include "OrderRepository.h"
#include "OrderEditor.h"
#include "ReportRepository.h"
#include "ManagerDashboard.h"
#include "CashierDashboard.h"
#include "RoleSelectionDialog.h"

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

static QPushButton *makeSideNavButton(const QString &icon, const QString &label)
{
    auto *btn = new QPushButton(icon + "  " + label);
    btn->setObjectName("navButton");
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(46);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return btn;
}

static QWidget *makePreviewWithClose(ImagePreview *preview, QPushButton *&closeBtn)
{
    QWidget *container = new QWidget;
    container->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QVBoxLayout *lay = new QVBoxLayout(container);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(preview);

    closeBtn = new QPushButton(QString::fromUtf8("\u2715"), container);
    closeBtn->setObjectName("closePreviewBtn");
    closeBtn->setFixedSize(26, 26);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setVisible(false);
    closeBtn->raise();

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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_mode = ThemeManager::loadSavedMode();

    // ── Determine Data Directory ──────────────────────────────
    const QString devDataDir = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../data");
    if (QFileInfo::exists(devDataDir + "/Product.txt")) {
        m_dataDir = devDataDir;
    } else {
        m_dataDir = QCoreApplication::applicationDirPath() + "/data";
        QDir().mkpath(m_dataDir);
    }

    ensureInitialDataFiles();

    // ── Instantiate Repositories and Managers ────────────────
    m_catRepo = new CategoryRepository(m_dataDir + "/PCategory.txt");
    m_catRepo->load();
    m_catMgr = new CategoryManager(m_catRepo);

    m_productRepo = new ProductRepository(m_dataDir + "/Product.txt");
    m_productRepo->load();
    m_invMgr = new InventoryManager(m_productRepo);

    m_seasonRepo = new SeasonRepository(m_dataDir + "/Seasons.txt");
    m_seasonRepo->load();
    m_seasonMgr = new SeasonManager(m_seasonRepo, m_dataDir);

    m_billRepo = new BillRepository(m_dataDir + "/Bill.txt");
    m_billDetailRepo = new BillDetailRepository(m_dataDir + "/BillDetail.txt");

    m_orderRepo = new OrderRepository(m_dataDir + "/Order.txt", m_dataDir + "/OrderDetail.txt");
    m_orderEditor = new OrderEditor(m_orderRepo, m_productRepo, m_billRepo, m_billDetailRepo);

    m_reportRepo = new ReportRepository(m_orderRepo, m_billRepo, m_billDetailRepo, m_productRepo, m_catRepo);

    buildInterface();
    applyTheme();
    updateRoleUi();
}

MainWindow::~MainWindow()
{
    delete m_reportRepo;
    delete m_orderEditor;
    delete m_orderRepo;
    delete m_billDetailRepo;
    delete m_billRepo;
    delete m_seasonMgr;
    delete m_seasonRepo;
    delete m_invMgr;
    delete m_productRepo;
    delete m_catMgr;
    delete m_catRepo;
}

void MainWindow::ensureInitialDataFiles()
{
    QDir dir(m_dataDir);
    dir.mkpath(".");

    // PCategory.txt (Requirement 1)
    const QString pCatPath = m_dataDir + "/PCategory.txt";
    if (!QFileInfo::exists(pCatPath)) {
        QFile file(pCatPath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << "10 Grocery GROC #\n";
            out << "01 Electronics ELEC #\n";
            out << "02 Clothing CLOTH #\n";
            out << "03 Stationery STAT #\n";
        }
    }

    // Seasons.txt (Requirement 13)
    const QString seasonsPath = m_dataDir + "/Seasons.txt";
    if (!QFileInfo::exists(seasonsPath)) {
        QFile file(seasonsPath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << "2026-11-01 2026-11-30 10 true #\n";
            out << "2026-12-15 2026-12-31 15 false #\n";
        }
    }

    // BillDetail.txt (Requirement 9)
    const QString billDetailPath = m_dataDir + "/BillDetail.txt";
    if (!QFileInfo::exists(billDetailPath)) {
        QFile file(billDetailPath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            // empty initially
        }
    }

    // Other core files
    for (const QString &fname : {"Order.txt", "OrderDetail.txt", "Bill.txt"}) {
        const QString p = m_dataDir + "/" + fname;
        if (!QFileInfo::exists(p)) {
            QFile f(p);
            f.open(QIODevice::WriteOnly | QIODevice::Text);
        }
    }
}

void MainWindow::buildInterface()
{
    setWindowTitle("ShopScan");
    resize(1200, 840);
    setMinimumSize(980, 720);

    QWidget *central = new QWidget(this);
    QHBoxLayout *rootRow = new QHBoxLayout(central);
    rootRow->setContentsMargins(0, 0, 0, 0);
    rootRow->setSpacing(0);

    // ═══════════════════════════════════════════════════════
    //  LEFT SIDEBAR
    // ═══════════════════════════════════════════════════════
    QFrame *sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(230);

    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->setSpacing(0);

    // Logo / brand area
    QWidget *logoArea = new QWidget;
    logoArea->setObjectName("logoArea");
    QVBoxLayout *logoLayout = new QVBoxLayout(logoArea);
    logoLayout->setContentsMargins(20, 24, 20, 16);
    logoLayout->setSpacing(4);

    QLabel *brand = new QLabel("ShopScan");
    brand->setObjectName("brand");
    m_roleBadge = new QLabel("Role: CASHIER");
    m_roleBadge->setStyleSheet("color: #10b981; font-weight: bold; font-size: 11px; margin-top: 4px;");

    logoLayout->addWidget(brand);
    logoLayout->addWidget(m_roleBadge);
    sideLayout->addWidget(logoArea);

    QFrame *div1 = new QFrame;
    div1->setObjectName("divider");
    div1->setFixedHeight(1);
    sideLayout->addWidget(div1);

    // Generate Barcode & Read Barcode
    m_navGenerateBtn = makeSideNavButton(QString::fromUtf8("\u2588\u2588\u2588"), "Generate Barcode");
    m_navReadBtn     = makeSideNavButton(QString::fromUtf8("\u25CE"), "Read Barcode");
    sideLayout->addWidget(m_navGenerateBtn);
    sideLayout->addWidget(m_navReadBtn);

    // Straight horizontal line separator
    QFrame *div2 = new QFrame;
    div2->setObjectName("divider");
    div2->setFixedHeight(1);
    sideLayout->addWidget(div2);

    // Cashier feature & Manager feature
    m_navPosBtn     = makeSideNavButton(QString::fromUtf8("\u2302"), "Cashier POS Terminal");
    m_navManagerBtn = makeSideNavButton(QString::fromUtf8("\u2699"), "Manager Dashboard");
    sideLayout->addWidget(m_navPosBtn);
    sideLayout->addWidget(m_navManagerBtn);

    sideLayout->addStretch();

    // Bottom Switch Role and Theme Button
    QFrame *div3 = new QFrame;
    div3->setObjectName("divider");
    div3->setFixedHeight(1);
    sideLayout->addWidget(div3);

    m_navRoleBtn = new QPushButton("Switch User Role");
    m_navRoleBtn->setCursor(Qt::PointingHandCursor);
    m_navRoleBtn->setMinimumHeight(44);
    m_navRoleBtn->setStyleSheet("background-color: transparent; border: none; font-weight: 600; color: #38bdf8; text-align: left; padding-left: 20px;");
    connect(m_navRoleBtn, &QPushButton::clicked, this, &MainWindow::promptRoleSelection);
    sideLayout->addWidget(m_navRoleBtn);

    m_themeButton = new QPushButton;
    m_themeButton->setObjectName("themeToggle");
    m_themeButton->setCursor(Qt::PointingHandCursor);
    m_themeButton->setMinimumHeight(44);
    connect(m_themeButton, &QPushButton::clicked, this, &MainWindow::toggleTheme);
    sideLayout->addWidget(m_themeButton);

    rootRow->addWidget(sidebar);

    // ═══════════════════════════════════════════════════════
    //  RIGHT CONTENT AREA
    // ═══════════════════════════════════════════════════════
    QWidget *contentArea = new QWidget;
    contentArea->setObjectName("contentArea");
    QVBoxLayout *contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(24, 18, 24, 18);
    contentLayout->setSpacing(12);

    // Top status bar
    QHBoxLayout *topBar = new QHBoxLayout;
    m_statusLabel = new QLabel("Ready.");
    m_statusLabel->setObjectName("status");
    topBar->addStretch();
    topBar->addWidget(m_statusLabel);
    contentLayout->addLayout(topBar);

    m_pages = new QStackedWidget;
    contentLayout->addWidget(m_pages, 1);

    // ════════════════════════════════════════════════════════
    //  PAGE 0 : GENERATE BARCODE (Increment 1 & 2)
    // ════════════════════════════════════════════════════════
    QWidget *generatePage = new QWidget;
    QVBoxLayout *genLayout = new QVBoxLayout(generatePage);
    genLayout->setContentsMargins(0, 0, 0, 0);
    genLayout->setSpacing(16);

    QLabel *genTitle = new QLabel("Generate Barcode (Code 39)");
    genTitle->setObjectName("pageTitle");
    genLayout->addWidget(genTitle);

    QLabel *genSub = new QLabel("Enter a 6-digit number (CCPPPP) to generate a standard retail Code 39 barcode.");
    genSub->setObjectName("pageSubtitle");
    genLayout->addWidget(genSub);

    QHBoxLayout *inputRow = new QHBoxLayout;
    m_numberInput = new QLineEdit;
    m_numberInput->setPlaceholderText("6 digits, starting 1–9 (e.g. 100001)");
    m_numberInput->setMaxLength(6);
    m_numberInput->setObjectName("numberInput");
    m_numberInput->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,6}"), m_numberInput));

    QPushButton *generateButton = new QPushButton("Generate");
    generateButton->setObjectName("primaryButton");
    generateButton->setMinimumHeight(44);
    connect(generateButton, &QPushButton::clicked, this, &MainWindow::generateBarcode);

    inputRow->addWidget(m_numberInput, 1);
    inputRow->addWidget(generateButton);
    genLayout->addLayout(inputRow);

    m_barcodePreview = new ImagePreview("Your barcode will appear here");
    m_barcodePreview->setMinimumHeight(200);
    QWidget *genPreviewWrap = makePreviewWithClose(m_barcodePreview, m_clearGenBtn);
    connect(m_clearGenBtn, &QPushButton::clicked, this, &MainWindow::clearGeneratedBarcode);
    genLayout->addWidget(genPreviewWrap, 1);

    m_saveButton = new QPushButton("Save Barcode as PNG");
    m_saveButton->setObjectName("primaryButton");
    m_saveButton->setEnabled(false);
    m_saveButton->setMinimumHeight(44);
    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::saveBarcodeImage);
    genLayout->addWidget(m_saveButton);

    m_pages->addWidget(generatePage); // Index 0

    // ════════════════════════════════════════════════════════
    //  PAGE 1 : READ BARCODE (Increment 1 & 2)
    // ════════════════════════════════════════════════════════
    QWidget *readPage = new QWidget;
    QVBoxLayout *readLayout = new QVBoxLayout(readPage);
    readLayout->setContentsMargins(0, 0, 0, 0);
    readLayout->setSpacing(14);

    QLabel *readTitle = new QLabel("Read Barcode (Image & Live Camera)");
    readTitle->setObjectName("pageTitle");
    readLayout->addWidget(readTitle);

    m_bigNumberLabel = new QLabel("—");
    m_bigNumberLabel->setObjectName("bigNumber");
    m_bigNumberLabel->setAlignment(Qt::AlignCenter);
    m_bigNumberLabel->setMinimumHeight(60);
    readLayout->addWidget(m_bigNumberLabel);

    QHBoxLayout *uploadRow = new QHBoxLayout;
    QPushButton *uploadButton = new QPushButton("Upload Barcode Image");
    uploadButton->setObjectName("primaryButton");
    uploadButton->setMinimumHeight(40);
    connect(uploadButton, &QPushButton::clicked, this, &MainWindow::uploadBarcodeImage);
    uploadRow->addWidget(uploadButton, 1);
    readLayout->addLayout(uploadRow);

    QHBoxLayout *previewRow = new QHBoxLayout;
    m_uploadedPreview = new ImagePreview("Uploaded image will appear here");
    m_uploadedPreview->setMinimumHeight(240);
    QWidget *uploadWrap = makePreviewWithClose(m_uploadedPreview, m_clearUploadBtn);
    connect(m_clearUploadBtn, &QPushButton::clicked, this, &MainWindow::clearUploadedImage);
    previewRow->addWidget(uploadWrap, 1);

    m_cameraWidget = new CameraWidget(this);
    connect(m_cameraWidget, &CameraWidget::barcodeDetected, this, &MainWindow::showDecodedNumber);
    connect(m_cameraWidget, &CameraWidget::cameraError, this, [this](const QString &msg){ showStatus(msg, false); });
    previewRow->addWidget(m_cameraWidget, 1);
    readLayout->addLayout(previewRow, 1);

    m_pages->addWidget(readPage); // Index 1

    // ════════════════════════════════════════════════════════
    //  PAGE 2 : CASHIER DASHBOARD (Increment 3)
    // ════════════════════════════════════════════════════════
    m_orderPage = new OrderPage(m_productRepo, m_dataDir, m_seasonMgr, m_orderEditor, m_billDetailRepo, this);
    connect(m_orderPage, &OrderPage::statusMessage, this, [this](const QString &txt, bool ok){ showStatus(txt, ok); });

    m_cashierDashboard = new CashierDashboard(m_orderPage, m_orderRepo, m_billRepo, m_billDetailRepo,
                                              m_productRepo, m_orderEditor, this);
    connect(m_cashierDashboard, &CashierDashboard::editOrderRequested, this, &MainWindow::onEditOrderRequested);
    m_pages->addWidget(m_cashierDashboard); // Index 2

    // ════════════════════════════════════════════════════════
    //  PAGE 3 : MANAGER DASHBOARD (Increment 3)
    // ════════════════════════════════════════════════════════
    m_managerDashboard = new ManagerDashboard(m_catMgr, m_catRepo, m_invMgr, m_productRepo,
                                              m_seasonMgr, m_seasonRepo, m_reportRepo,
                                              m_orderRepo, m_billRepo, m_billDetailRepo,
                                              m_orderEditor, m_dataDir, this);
    connect(m_managerDashboard, &ManagerDashboard::editOrderRequested, this, &MainWindow::onEditOrderRequested);
    m_pages->addWidget(m_managerDashboard); // Index 3

    rootRow->addWidget(contentArea, 1);
    setCentralWidget(central);

    // Connect sidebar buttons
    connect(m_navGenerateBtn, &QPushButton::clicked, this, [this]{ switchPage(0); });
    connect(m_navReadBtn,     &QPushButton::clicked, this, [this]{ switchPage(1); });
    connect(m_navPosBtn,      &QPushButton::clicked, this, [this]{ switchPage(2); });
    connect(m_navManagerBtn,  &QPushButton::clicked, this, [this]{ switchPage(3); });

    switchPage(2); // Start on Cashier POS terminal
}

void MainWindow::switchPage(int index)
{
    // Centralized Role Protection (Requirement 12)
    if (index == 3 && !AuthManager::isManager()) {
        RoleSelectionDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            AuthManager::setRole(dlg.selectedRole());
            updateRoleUi();
            if (!AuthManager::isManager()) {
                showStatus("Access restricted to Managers.", false);
                return;
            }
        } else {
            return;
        }
    }

    m_currentPage = index;
    m_pages->setCurrentIndex(index);

    m_navGenerateBtn->setChecked(index == 0);
    m_navReadBtn->setChecked(index == 1);
    m_navPosBtn->setChecked(index == 2);
    m_navManagerBtn->setChecked(index == 3);

    if (index != 1 && m_cameraWidget)
        m_cameraWidget->stopCamera();
    if (index != 2 && m_orderPage)
        m_orderPage->stopCamera();

    if (index == 2 && m_orderPage)
        m_orderPage->setAppStyleSheet(ThemeManager::styleSheet(m_mode));

    if (index == 3 && m_managerDashboard)
        m_managerDashboard->refreshAll();

    switch (index) {
    case 0: showStatus("Enter a 6-digit number to generate a barcode.", true); break;
    case 1: showStatus("Scan a barcode with your camera or upload an image.", true); break;
    case 2: showStatus("Cashier POS terminal active. Enter a barcode or use product lookup and order search.", true); break;
    case 3: showStatus("Manager control center active.", true); break;
    }
}

void MainWindow::promptRoleSelection()
{
    RoleSelectionDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        AuthManager::setRole(dlg.selectedRole());
        updateRoleUi();

        if (AuthManager::isManager()) {
            switchPage(3);
        } else {
            switchPage(2);
        }
    }
}

void MainWindow::updateRoleUi()
{
    const bool isMgr = AuthManager::isManager();
    m_roleBadge->setText(isMgr ? "Role: MANAGER" : "Role: CASHIER");
    m_roleBadge->setStyleSheet(isMgr ? "color: #38bdf8; font-weight: bold; font-size: 11px; margin-top: 4px;"
                                     : "color: #10b981; font-weight: bold; font-size: 11px; margin-top: 4px;");

    m_navRoleBtn->setText(QString("Switch Role (%1)").arg(isMgr ? "Manager" : "Cashier"));
}

void MainWindow::onEditOrderRequested(const QString &orderId)
{
    switchPage(2);
    if (m_orderPage) {
        m_orderPage->loadOrderForEditing(orderId);
    }
}

void MainWindow::generateBarcode()
{
    const QString number = m_numberInput->text().trimmed();
    if (number.length() != 6) {
        showStatus("Enter exactly 6 digits. The first digit must be 1–9.", false);
        return;
    }
    if (number.startsWith('0')) {
        showStatus("A barcode cannot start with 0. Category IDs start from 10.", false);
        return;
    }

    m_generatedImage = BarcodeGenerator::generate(number);
    if (m_generatedImage.isNull()) {
        showStatus("Failed to generate barcode.", false);
        return;
    }

    m_generatedNumber = number;
    m_barcodePreview->setImage(m_generatedImage);
    m_saveButton->setEnabled(true);
    m_clearGenBtn->setVisible(true);
    showStatus("Barcode generated successfully.", true);
}

void MainWindow::saveBarcodeImage()
{
    if (m_generatedImage.isNull()) return;

    const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
                                + "/barcode_" + m_generatedNumber + ".png";
    QString path = QFileDialog::getSaveFileName(this, "Save Barcode Image", defaultPath,
                                                 "PNG Images (*.png)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".png", Qt::CaseInsensitive)) path += ".png";
    if (BarcodeGenerator::savePng(m_generatedImage, path)) {
        showStatus("Barcode saved to: " + path, true);
        QMessageBox::information(this, "Barcode Saved", "Barcode image saved successfully to:\n" + path);
    } else {
        showStatus("Failed to save barcode image.", false);
    }
}

void MainWindow::uploadBarcodeImage()
{
    const QString path = QFileDialog::getOpenFileName(this, "Select Barcode Image", "", "Images (*.png *.jpg *.jpeg *.bmp)");
    if (path.isEmpty()) return;

    QImage img(path);
    if (img.isNull()) {
        showStatus("Could not load image.", false);
        return;
    }

    m_uploadedPreview->setImage(img);
    m_clearUploadBtn->setVisible(true);

    const QString decoded = BarcodeReader::decodeImage(img);
    if (!decoded.isEmpty()) {
        showDecodedNumber(decoded);
    } else {
        m_bigNumberLabel->setText("No barcode detected");
        showStatus("Could not read any barcode from this picture.", false);
    }
}

void MainWindow::showDecodedNumber(const QString &number)
{
    m_bigNumberLabel->setText(number);
    showStatus("Barcode decoded successfully: " + number, true);
}

void MainWindow::clearGeneratedBarcode()
{
    m_generatedImage = QImage();
    m_generatedNumber.clear();
    m_barcodePreview->clearImage();
    m_saveButton->setEnabled(false);
    m_clearGenBtn->setVisible(false);
    m_numberInput->clear();
}

void MainWindow::clearUploadedImage()
{
    m_uploadedPreview->clearImage();
    m_clearUploadBtn->setVisible(false);
    m_bigNumberLabel->setText("—");
}

void MainWindow::showStatus(const QString &message, bool success)
{
    m_statusKind = success ? ThemeManager::StatusKind::Success : ThemeManager::StatusKind::Error;
    m_statusLabel->setText(message);
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));
}

void MainWindow::applyTheme()
{
    setStyleSheet(ThemeManager::styleSheet(m_mode));
    m_statusLabel->setStyleSheet(ThemeManager::statusStyle(m_mode, m_statusKind));

    m_themeButton->setText(m_mode == ThemeManager::Mode::Light
                               ? QString::fromUtf8("\u263E  Dark mode")
                               : QString::fromUtf8("\u2600  Light mode"));

    if (m_orderPage)
        m_orderPage->setAppStyleSheet(ThemeManager::styleSheet(m_mode));
}

void MainWindow::toggleTheme()
{
    m_mode = (m_mode == ThemeManager::Mode::Light) ? ThemeManager::Mode::Dark : ThemeManager::Mode::Light;
    ThemeManager::saveMode(m_mode);
    applyTheme();
}
