#pragma once

#include "models/PlaceModels.h"
#include "repositories/PlaceRepository.h"

#include <QDialog>
#include <QScopedPointer>

QT_BEGIN_NAMESPACE
namespace Ui {
class CategoryManagerDialog;
}
QT_END_NAMESPACE

namespace DivineMap {

class CategoryManagerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CategoryManagerDialog(PlaceRepository* repository, QWidget* parent = nullptr);
    ~CategoryManagerDialog() override;

private slots:
    void reload();
    void selectCurrent();
    void addCategory();
    void saveCategory();
    void deleteCategory();

private:
    Category currentCategory() const;

    QScopedPointer<Ui::CategoryManagerDialog> ui;
    PlaceRepository* m_repository = nullptr;
    QList<Category> m_categories;
};

} // namespace DivineMap
