#include "ui/LibraryManagerDialog.h"

#include "ui_LibraryManagerDialog.h"

#include <QDialogButtonBox>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>

namespace DivineMap {

LibraryManagerDialog::LibraryManagerDialog(PlaceRepository* repository, QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::LibraryManagerDialog)
    , m_repository(repository)
{
    ui->setupUi(this);
    connect(ui->libraryList, &QListWidget::currentRowChanged, this, &LibraryManagerDialog::selectCurrent);
    connect(ui->addButton, &QPushButton::clicked, this, &LibraryManagerDialog::addLibrary);
    connect(ui->saveButton, &QPushButton::clicked, this, &LibraryManagerDialog::saveLibrary);
    connect(ui->deleteButton, &QPushButton::clicked, this, &LibraryManagerDialog::deleteLibrary);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &LibraryManagerDialog::accept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &LibraryManagerDialog::reject);
    reload();
}

LibraryManagerDialog::~LibraryManagerDialog() = default;

void LibraryManagerDialog::reload()
{
    m_libraries = m_repository ? m_repository->activeLibraries() : QList<PlaceLibrary>();
    ui->libraryList->clear();
    for (const PlaceLibrary& library : m_libraries) {
        QListWidgetItem* item = new QListWidgetItem(library.name, ui->libraryList);
        item->setData(Qt::UserRole, library.id);
    }
    if (!m_libraries.isEmpty()) {
        ui->libraryList->setCurrentRow(0);
    }
}

void LibraryManagerDialog::selectCurrent()
{
    const PlaceLibrary library = currentLibrary();
    ui->nameEdit->setText(library.name);
    ui->colorEdit->setText(library.color.isEmpty() ? QStringLiteral("#1f77b4") : library.color);
    ui->visibleCheck->setChecked(library.visible);
}

void LibraryManagerDialog::addLibrary()
{
    if (!m_repository) {
        return;
    }
    PlaceLibrary library;
    library.name = ui->nameEdit->text().trimmed().isEmpty() ? QString::fromUtf8("新地点库") : ui->nameEdit->text().trimmed();
    library.color = ui->colorEdit->text().trimmed().isEmpty() ? QStringLiteral("#1f77b4") : ui->colorEdit->text().trimmed();
    library.visible = ui->visibleCheck->isChecked();
    library.sortOrder = m_libraries.size();
    if (!m_repository->createLibrary(&library)) {
        QMessageBox::warning(this, QString::fromUtf8("创建失败"), m_repository->lastError());
        return;
    }
    reload();
}

void LibraryManagerDialog::saveLibrary()
{
    if (!m_repository) {
        return;
    }
    PlaceLibrary library = currentLibrary();
    if (library.id == 0) {
        return;
    }
    library.name = ui->nameEdit->text();
    library.color = ui->colorEdit->text();
    library.visible = ui->visibleCheck->isChecked();
    if (!m_repository->updateLibrary(library)) {
        QMessageBox::warning(this, QString::fromUtf8("保存失败"), m_repository->lastError());
        return;
    }
    reload();
}

void LibraryManagerDialog::deleteLibrary()
{
    if (!m_repository) {
        return;
    }
    const PlaceLibrary library = currentLibrary();
    if (library.id == 0) {
        return;
    }
    if (QMessageBox::question(this, QString::fromUtf8("删除地点库"), QString::fromUtf8("确定删除“%1”？").arg(library.name)) != QMessageBox::Yes) {
        return;
    }
    if (!m_repository->deleteLibrary(library.id)) {
        QMessageBox::warning(this, QString::fromUtf8("删除失败"), m_repository->lastError());
        return;
    }
    reload();
}

PlaceLibrary LibraryManagerDialog::currentLibrary() const
{
    const int row = ui->libraryList->currentRow();
    if (row < 0 || row >= m_libraries.size()) {
        return PlaceLibrary();
    }
    return m_libraries.at(row);
}

} // namespace DivineMap
