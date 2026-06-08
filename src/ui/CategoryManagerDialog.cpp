#include "ui/CategoryManagerDialog.h"

#include "ui_CategoryManagerDialog.h"

#include <QDialogButtonBox>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>

namespace DivineMap {

CategoryManagerDialog::CategoryManagerDialog(PlaceRepository* repository, QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::CategoryManagerDialog)
    , m_repository(repository)
{
    ui->setupUi(this);
    connect(ui->categoryList, &QListWidget::currentRowChanged, this, &CategoryManagerDialog::selectCurrent);
    connect(ui->addButton, &QPushButton::clicked, this, &CategoryManagerDialog::addCategory);
    connect(ui->saveButton, &QPushButton::clicked, this, &CategoryManagerDialog::saveCategory);
    connect(ui->deleteButton, &QPushButton::clicked, this, &CategoryManagerDialog::deleteCategory);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &CategoryManagerDialog::accept);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &CategoryManagerDialog::reject);
    reload();
}

CategoryManagerDialog::~CategoryManagerDialog() = default;

void CategoryManagerDialog::reload()
{
    m_categories = m_repository ? m_repository->activeCategories() : QList<Category>();
    ui->categoryList->clear();
    for (const Category& category : m_categories) {
        QListWidgetItem* item = new QListWidgetItem(category.name, ui->categoryList);
        item->setData(Qt::UserRole, category.id);
    }
    if (!m_categories.isEmpty()) {
        ui->categoryList->setCurrentRow(0);
    }
}

void CategoryManagerDialog::selectCurrent()
{
    const Category category = currentCategory();
    ui->nameEdit->setText(category.name);
    ui->colorEdit->setText(category.color);
    ui->builtinLabel->setText(category.isBuiltin ? QString::fromUtf8("内置分类") : QString::fromUtf8("自定义分类"));
}

void CategoryManagerDialog::addCategory()
{
    if (!m_repository) {
        return;
    }
    Category category;
    category.name = ui->nameEdit->text().trimmed().isEmpty() ? QString::fromUtf8("新分类") : ui->nameEdit->text().trimmed();
    category.color = ui->colorEdit->text().trimmed().isEmpty() ? QStringLiteral("#4c9f70") : ui->colorEdit->text().trimmed();
    category.sortOrder = m_categories.size();
    if (!m_repository->createCategory(&category)) {
        QMessageBox::warning(this, QString::fromUtf8("创建失败"), m_repository->lastError());
        return;
    }
    reload();
}

void CategoryManagerDialog::saveCategory()
{
    if (!m_repository) {
        return;
    }
    Category category = currentCategory();
    if (category.id == 0) {
        return;
    }
    category.name = ui->nameEdit->text();
    category.color = ui->colorEdit->text();
    if (!m_repository->updateCategory(category)) {
        QMessageBox::warning(this, QString::fromUtf8("保存失败"), m_repository->lastError());
        return;
    }
    reload();
}

void CategoryManagerDialog::deleteCategory()
{
    if (!m_repository) {
        return;
    }
    const Category category = currentCategory();
    if (category.id == 0) {
        return;
    }
    if (QMessageBox::question(this, QString::fromUtf8("删除分类"), QString::fromUtf8("确定删除“%1”？已使用的地点会转为未分类。").arg(category.name)) != QMessageBox::Yes) {
        return;
    }
    if (!m_repository->deleteCategory(category.id)) {
        QMessageBox::warning(this, QString::fromUtf8("删除失败"), m_repository->lastError());
        return;
    }
    reload();
}

Category CategoryManagerDialog::currentCategory() const
{
    const int row = ui->categoryList->currentRow();
    if (row < 0 || row >= m_categories.size()) {
        return Category();
    }
    return m_categories.at(row);
}

} // namespace DivineMap
