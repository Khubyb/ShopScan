#ifndef CATEGORYMANAGEMENTPAGE_H
#define CATEGORYMANAGEMENTPAGE_H

#include "CategoryManager.h"
#include "CategoryRepository.h"
#include "ProductRepository.h"

#include <QWidget>

class QTableWidget;
class QLineEdit;
class QLabel;

class CategoryManagementPage : public QWidget
{
    Q_OBJECT

public:
    explicit CategoryManagementPage(CategoryManager   *catMgr,
                                   CategoryRepository *catRepo,
                                   ProductRepository  *prodRepo,
                                   QWidget            *parent = nullptr);

    void refresh();

private slots:
    void onAddCategory();
    void onEditCategory();
    void onSearchChanged(const QString &text);

private:
    void buildUi();

    CategoryManager    *m_catMgr  = nullptr;
    CategoryRepository *m_catRepo = nullptr;
    ProductRepository  *m_prodRepo = nullptr;

    QTableWidget *m_table     = nullptr;
    QLineEdit    *m_search    = nullptr;
    QLabel       *m_countLbl  = nullptr;
};

#endif // CATEGORYMANAGEMENTPAGE_H
