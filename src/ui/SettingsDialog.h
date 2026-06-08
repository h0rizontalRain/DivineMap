#pragma once

#include "core/Settings.h"
#include "services/AmapServiceClient.h"

#include <QDialog>
#include <QScopedPointer>

QT_BEGIN_NAMESPACE
namespace Ui {
class SettingsDialog;
}
QT_END_NAMESPACE

namespace DivineMap {

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    SettingsDialog(Settings* settings, AmapServiceClient* amapClient, QWidget* parent = nullptr);
    ~SettingsDialog() override;

private slots:
    void browseDatabasePath();
    void testWebServiceKey();
    void saveSettings();

private:
    void loadSettings();

    QScopedPointer<Ui::SettingsDialog> ui;
    Settings* m_settings = nullptr;
    AmapServiceClient* m_amapClient = nullptr;
};

} // namespace DivineMap
