#ifndef CATEGORYDIALOG_H
#define CATEGORYDIALOG_H

#include "Category.h"
#include "CategoryManager.h"

#include <QDialog>

class QLineEdit;
class QLabel;

class CategoryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CategoryDialog(CategoryManager *mgr,
                            const Category  *existing = nullptr,
                            QWidget         *parent   = nullptr);

    Category getCategory() const;

private slots:
    void onSave();

private:
    CategoryManager *m_mgr = nullptr;
    bool             m_isEdit = false;
    QString          m_originalId;

    QLineEdit *m_idEdit      = nullptr;
    QLineEdit *m_nameEdit    = nullptr;
    QLineEdit *m_acronymEdit = nullptr;
    QLabel    *m_errorLabel  = nullptr;
};

#endif // CATEGORYDIALOG_H
