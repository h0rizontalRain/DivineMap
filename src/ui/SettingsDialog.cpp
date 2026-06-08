#include "ui/SettingsDialog.h"

#include "ui_SettingsDialog.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QPushButton>

namespace DivineMap {

SettingsDialog::SettingsDialog(Settings* settings, AmapServiceClient* amapClient, QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::SettingsDialog)
    , m_settings(settings)
    , m_amapClient(amapClient)
{
    ui->setupUi(this);
    loadSettings();
    connect(ui->browseDatabaseButton, &QPushButton::clicked, this, &SettingsDialog::browseDatabasePath);
    connect(ui->testWebServiceButton, &QPushButton::clicked, this, &SettingsDialog::testWebServiceKey);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::saveSettings);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
    if (m_amapClient) {
        connect(m_amapClient, &AmapServiceClient::keyTestFinished, this, [this](bool ok, const QString& message) {
            ui->testResultLabel->setText(ok ? QString::fromUtf8("通过：%1").arg(message) : QString::fromUtf8("失败：%1").arg(message));
            ui->testWebServiceButton->setEnabled(true);
        });
    }
}

SettingsDialog::~SettingsDialog() = default;

void SettingsDialog::browseDatabasePath()
{
    const QString path = QFileDialog::getSaveFileName(this, QString::fromUtf8("选择数据库文件"), ui->databasePathEdit->text(), QStringLiteral("SQLite (*.sqlite *.db);;All files (*.*)"));
    if (!path.isEmpty()) {
        ui->databasePathEdit->setText(path);
    }
}

void SettingsDialog::testWebServiceKey()
{
    if (!m_amapClient) {
        return;
    }
    ui->testResultLabel->setText(QString::fromUtf8("正在测试..."));
    ui->testWebServiceButton->setEnabled(false);
    m_amapClient->setWebServiceKey(ui->webServiceKeyEdit->text().trimmed());
    m_amapClient->testKey();
}

void SettingsDialog::saveSettings()
{
    if (!m_settings) {
        accept();
        return;
    }
    m_settings->setAmapJsApiKey(ui->jsKeyEdit->text());
    m_settings->setAmapJsSecurityCode(ui->jsSecurityEdit->text());
    m_settings->setAmapWebServiceKey(ui->webServiceKeyEdit->text());
    m_settings->setDefaultCity(ui->defaultCityEdit->text());
    m_settings->setDefaultZoom(ui->defaultZoomSpin->value());
    m_settings->setRestoreLastViewport(ui->restoreViewportCheck->isChecked());
    m_settings->setDatabasePath(ui->databasePathEdit->text().trimmed());
    accept();
}

void SettingsDialog::loadSettings()
{
    if (!m_settings) {
        return;
    }
    ui->jsKeyEdit->setText(m_settings->amapJsApiKey());
    ui->jsSecurityEdit->setText(m_settings->amapJsSecurityCode());
    ui->webServiceKeyEdit->setText(m_settings->amapWebServiceKey());
    ui->defaultCityEdit->setText(m_settings->defaultCity());
    ui->defaultZoomSpin->setValue(m_settings->defaultZoom());
    ui->restoreViewportCheck->setChecked(m_settings->restoreLastViewport());
    ui->databasePathEdit->setText(m_settings->databasePath());
    ui->settingsPathLabel->setText(m_settings->settingsPath());
}

} // namespace DivineMap
