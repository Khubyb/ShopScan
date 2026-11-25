#include "CategoryDialog.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpressionValidator>

CategoryDialog::CategoryDialog(CategoryManager *mgr,
                               const Category  *existing,
                               QWidget         *parent)
    : QDialog(parent)
    , m_mgr(mgr)
    , m_isEdit(existing != nullptr)
{
    setWindowTitle(m_isEdit ? "Edit Product Category" : "Add Product Category");
    setFixedWidth(380);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->setSpacing(16);
    mainLay->setContentsMargins(20, 20, 20, 20);

    QLabel *hdr = new QLabel(m_isEdit ? "Update Category Details" : "Create New Product Category");
    hdr->setStyleSheet("font-size: 16px; font-weight: bold; color: #0284c7;");
    mainLay->addWidget(hdr);

    QFormLayout *form = new QFormLayout;
    form->setSpacing(12);

    m_idEdit = new QLineEdit;
    m_idEdit->setPlaceholderText("2 digits (10-99)");
    m_idEdit->setMaxLength(2);
    // Only allow first digit 1-9, second digit 0-9 (range 10-99)
    m_idEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[1-9][0-9]"), m_idEdit));

    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText("e.g. Electronics, Grocery");

    m_acronymEdit = new QLineEdit;
    m_acronymEdit->setPlaceholderText("e.g. ELEC, GROC");
    m_acronymEdit->setMaxLength(8);

    form->addRow("Category ID (10-99):", m_idEdit);
    form->addRow("Category Name:", m_nameEdit);
    form->addRow("Category Acronym:", m_acronymEdit);
    mainLay->addLayout(form);

    m_errorLabel = new QLabel;
    m_errorLabel->setStyleSheet("color: #ef4444; font-size: 12px; font-weight: 500;");
    m_errorLabel->setVisible(false);
    mainLay->addWidget(m_errorLabel);

    if (existing) {
        m_originalId = existing->categoryId;
        m_idEdit->setText(existing->categoryId);
        m_nameEdit->setText(existing->name);
        m_acronymEdit->setText(existing->acronym);
    }

    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *cancelBtn = new QPushButton("Cancel");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    QPushButton *saveBtn = new QPushButton(m_isEdit ? "Update Category" : "Save Category");
    saveBtn->setObjectName("primaryButton");
    connect(saveBtn, &QPushButton::clicked, this, &CategoryDialog::onSave);

    btnLay->addWidget(cancelBtn);
    btnLay->addWidget(saveBtn);
    mainLay->addLayout(btnLay);
}

void CategoryDialog::onSave()
{
    QString err;
    const QString id      = m_idEdit->text().trimmed();
    const QString name    = m_nameEdit->text().trimmed();
    const QString acronym = m_acronymEdit->text().trimmed().toUpper();

    if (!m_mgr->validateCategory(id, name, acronym, err)) {
        m_errorLabel->setText(err);
        m_errorLabel->setVisible(true);
        return;
    }

    if (m_isEdit) {
        if (!m_mgr->updateCategory(m_originalId, id, name, acronym, err)) {
            m_errorLabel->setText(err);
            m_errorLabel->setVisible(true);
            return;
        }
    } else {
        if (!m_mgr->createCategory(id, name, acronym, err)) {
            m_errorLabel->setText(err);
            m_errorLabel->setVisible(true);
            return;
        }
    }

    accept();
}

Category CategoryDialog::getCategory() const
{
    Category c;
    c.categoryId = m_idEdit->text().trimmed();
    c.name       = m_nameEdit->text().trimmed();
    c.acronym    = m_acronymEdit->text().trimmed().toUpper();
    return c;
}
