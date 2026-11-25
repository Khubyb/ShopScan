#ifndef PRODUCTLOOKUPDIALOG_H
#define PRODUCTLOOKUPDIALOG_H

#include "Product.h"
#include "ProductRepository.h"

#include <QDialog>
#include <QList>
#include <optional>

class QLineEdit;
class QTableWidget;

class ProductLookupDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ProductLookupDialog(ProductRepository *repo, QWidget *parent = nullptr);

    std::optional<Product> getSelectedProduct() const;
    int getSelectedQuantity() const;

private slots:
    void onSearchChanged(const QString &text);
    void onProductSelected();

private:
    void populateTable(const QString &filter = QString());

    ProductRepository *m_repo = nullptr;
    QLineEdit         *m_searchEdit = nullptr;
    QLineEdit         *m_qtyEdit    = nullptr;
    QTableWidget      *m_table      = nullptr;
    QList<Product>     m_filteredProducts;
    std::optional<Product> m_selectedProduct;
};

#endif // PRODUCTLOOKUPDIALOG_H
