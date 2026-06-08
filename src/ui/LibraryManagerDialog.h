#pragma once

#include "models/PlaceModels.h"
#include "repositories/PlaceRepository.h"

#include <QDialog>
#include <QScopedPointer>

QT_BEGIN_NAMESPACE
namespace Ui {
class LibraryManagerDialog;
}
QT_END_NAMESPACE

namespace DivineMap {

class LibraryManagerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LibraryManagerDialog(PlaceRepository* repository, QWidget* parent = nullptr);
    ~LibraryManagerDialog() override;

private slots:
    void reload();
    void selectCurrent();
    void addLibrary();
    void saveLibrary();
    void deleteLibrary();

private:
    PlaceLibrary currentLibrary() const;

    QScopedPointer<Ui::LibraryManagerDialog> ui;
    PlaceRepository* m_repository = nullptr;
    QList<PlaceLibrary> m_libraries;
};

} // namespace DivineMap
