#ifndef PRODUCTFORMDIALOG_H
#define PRODUCTFORMDIALOG_H

#include "Product.h"
#include "ProductRepository.h"
#include "CategoryRepository.h"

#include <QDialog>
#include <QImage>

class QLineEdit;
class QComboBox;
class QLabel;
class QPushButton;
class ImagePreview;

class ProductFormDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ProductFormDialog(ProductRepository  *prodRepo,
                               CategoryRepository *catRepo,
                               const QString      &dataDir,
                               const Product      *existing = nullptr,
                               QWidget            *parent   = nullptr);

    Product getProduct() const;

private slots:
    void onCategoryChanged();
    void onGenerateBarcode();
    void onSave();

private:
    void setupBarcodePrefix();

    ProductRepository  *m_prodRepo = nullptr;
    CategoryRepository *m_catRepo  = nullptr;
    QString             m_dataDir;
    bool                m_isEdit   = false;
    int                 m_originalProductId = 0;

    // Fields
    QLineEdit    *m_idEdit         = nullptr;
    QComboBox    *m_categoryCombo  = nullptr;
    QLineEdit    *m_productPartEdit= nullptr; // 4-digit product suffix
    QLineEdit    *m_barcodeDisplay = nullptr; // 6-digit combined CCPPPP
    QLineEdit    *m_nameEdit       = nullptr;
    QLineEdit    *m_acronymEdit    = nullptr;
    QComboBox    *m_unitCombo      = nullptr;
    QLineEdit    *m_priceEdit      = nullptr;
    QLineEdit    *m_taxEdit        = nullptr;
    QLineEdit    *m_discountEdit   = nullptr;
    QLineEdit    *m_qtyEdit        = nullptr;

    QLabel       *m_barcodePreview = nullptr;
    QLabel       *m_errorLabel     = nullptr;

    QImage        m_generatedBarcodeImg;
    QString       m_barcodeFilePath;
};

#endif // PRODUCTFORMDIALOG_H
