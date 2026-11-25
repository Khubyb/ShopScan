#include "CategoryManagementPage.h"
#include "CategoryDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>

CategoryManagementPage::CategoryManagementPage(CategoryManager    *catMgr,
                                               CategoryRepository *catRepo,
                                               ProductRepository  *prodRepo,
                                               QWidget            *parent)
    : QWidget(parent)
    , m_catMgr(catMgr)
    , m_catRepo(catRepo)
    , m_prodRepo(prodRepo)
{
    buildUi();
}

void CategoryManagementPage::buildUi()
{
    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(14);
    mainLay->setContentsMargins(24, 24, 24, 24);

    // Header
    QHBoxLayout *headerLay = new QHBoxLayout;
    QLabel *title = new QLabel("Categories");
    title->setObjectName("pageTitle");
    headerLay->addWidget(title);
    headerLay->addStretch();

    QPushButton *addBtn = new QPushButton("+ Add New Category");
    addBtn->setObjectName("primaryButton");
    addBtn->setMinimumHeight(40);
    connect(addBtn, &QPushButton::clicked, this, &CategoryManagementPage::onAddCategory);
    headerLay->addWidget(addBtn);

    mainLay->addLayout(headerLay);

    // Search and Count Bar
    QHBoxLayout *searchLay = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Search category by ID, name, or acronym...");
    m_search->setMinimumHeight(38);
    connect(m_search, &QLineEdit::textChanged, this, &CategoryManagementPage::onSearchChanged);
    searchLay->addWidget(m_search, 1);

    m_countLbl = new QLabel("0 Categories");
    m_countLbl->setStyleSheet("font-weight: 600; color: #64748b;");
    searchLay->addWidget(m_countLbl);

    QPushButton *editBtn = new QPushButton("Edit Selected");
    editBtn->setMinimumHeight(38);
    editBtn->setCursor(Qt::PointingHandCursor);
    editBtn->setStyleSheet(
        "QPushButton { background-color: #f59e0b; color: #ffffff; font-weight: bold; font-size: 13px; "
        "border-radius: 6px; padding: 0 16px; border: 1px solid #fcd34d; } "
        "QPushButton:hover { background-color: #d97706; } QPushButton:pressed { background-color: #b45309; }");
    connect(editBtn, &QPushButton::clicked, this, &CategoryManagementPage::onEditCategory);
    searchLay->addWidget(editBtn);

    mainLay->addLayout(searchLay);

    // Categories Table
    m_table = new QTableWidget(0, 5, this);
    m_table->verticalHeader()->setVisible(false);
    m_table->setHorizontalHeaderLabels({"#", "Category ID", "Category Name", "Acronym", "Associated Products"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->setColumnWidth(0, 48);
    m_table->setColumnWidth(1, 120);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int){ onEditCategory(); });
    mainLay->addWidget(m_table, 1);

    refresh();
}

void CategoryManagementPage::refresh()
{
    m_table->setRowCount(0);
    if (!m_catRepo) return;

    m_catRepo->load();
    const QString q = m_search ? m_search->text().trimmed().toLower() : QString();

    int count = 0;
    for (const Category &c : m_catRepo->all()) {
        if (!q.isEmpty()) {
            bool matches = c.categoryId.contains(q) ||
                           c.name.toLower().contains(q) ||
                           c.acronym.toLower().contains(q);
            if (!matches) continue;
        }

        const int row = m_table->rowCount();
        m_table->insertRow(row);

        // Count products assigned to this category
        int prodCount = 0;
        if (m_prodRepo) {
            prodCount = m_prodRepo->findByCategory(c.categoryId).size();
        }

        QTableWidgetItem *itNum = new QTableWidgetItem(QString::number(row + 1));
        itNum->setTextAlignment(Qt::AlignCenter);
        itNum->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *it0 = new QTableWidgetItem(c.categoryId);
        it0->setTextAlignment(Qt::AlignCenter);
        it0->setFont(QFont("Segoe UI", 9, QFont::Bold));

        QTableWidgetItem *it1 = new QTableWidgetItem(c.name);
        QTableWidgetItem *it2 = new QTableWidgetItem(c.acronym);
        it2->setTextAlignment(Qt::AlignCenter);
        QTableWidgetItem *it3 = new QTableWidgetItem(QString("%1 products").arg(prodCount));
        it3->setTextAlignment(Qt::AlignCenter);

        m_table->setItem(row, 0, itNum);
        m_table->setItem(row, 1, it0);
        m_table->setItem(row, 2, it1);
        m_table->setItem(row, 3, it2);
        m_table->setItem(row, 4, it3);
        count++;
    }

    m_countLbl->setText(QString("%1 Categories").arg(count));
    if (m_table->rowCount() > 0)
        m_table->selectRow(0);
}

void CategoryManagementPage::onSearchChanged(const QString &)
{
    refresh();
}

void CategoryManagementPage::onAddCategory()
{
    CategoryDialog dlg(m_catMgr, nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        refresh();
        QMessageBox::information(this, "Category Saved", "New product category added successfully!");
    }
}

void CategoryManagementPage::onEditCategory()
{
    const int row = m_table->currentRow();
    if (row < 0 || !m_catRepo) {
        QMessageBox::warning(this, "Select Category", "Please select a category to edit.");
        return;
    }

    const QString catId = m_table->item(row, 1)->text();
    auto optCat = m_catRepo->findById(catId);
    if (!optCat.has_value()) return;

    Category cat = optCat.value();
    CategoryDialog dlg(m_catMgr, &cat, this);
    if (dlg.exec() == QDialog::Accepted) {
        refresh();
        QMessageBox::information(this, "Category Updated", "Category updated successfully!");
    }
}
