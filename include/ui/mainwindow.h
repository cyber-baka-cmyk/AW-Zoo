#pragma once
#include "models/zone.h"
#include "models/user.h"
#include <QMainWindow>
#include <QTimer>
#include <memory>
#include <vector>

class QLabel;
class QProgressBar;
class QPushButton;
class QTableWidget;
class OperatorViewModel;
class ShiftJournalWindow;
class DbViewerWindow;
class CameraSource;
class ManualSource;
class IAlertSource;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const User& user, QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onSelectionChanged();
    void onAcknowledge();
    void onDismiss();
    void onEscalate();
    void onAckByBoss();
    void onDismissByBoss();
    void onCloseShift();
    void onLockZone();
    void onUnlockZone();
    void onOpenJournal();
    void onOpenSettings();
    void onExport();
    void onCancelExport();
    void refreshAlerts();
    void refreshDetails();
    void refreshStatus();
    void onOpenDbViewer();

private:
    bool confirmDangerousAction();
    Aviary* selectedAviary();
    Aviary* findAviary(int zoneId);

    OperatorViewModel* vm_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* details_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* ackButton_ = nullptr;
    QPushButton* dismissButton_ = nullptr;
    QPushButton* escalateButton_ = nullptr;
    QPushButton* ackByBossButton_ = nullptr;
    QPushButton* dismissByBossButton_ = nullptr;
    QPushButton* lockZoneButton_ = nullptr;
    QPushButton* unlockZoneButton_ = nullptr;
    QPushButton* closeShiftButton_ = nullptr;
    QPushButton* journalButton_ = nullptr;
    QPushButton* settingsButton_ = nullptr;
    QPushButton* exportButton_ = nullptr;
    QPushButton* cancelExportButton_ = nullptr;
    QProgressBar* progress_ = nullptr;
    ShiftJournalWindow* journalWindow_ = nullptr;

    User currentUser_;
    QPushButton* dbButton_ = nullptr;
    DbViewerWindow* dbViewerWindow_ = nullptr;
    CameraSource*              cameraSource_ = nullptr;
    ManualSource*              manualSource_ = nullptr;
    QTimer*                    pollTimer_    = nullptr;
    std::vector<IAlertSource*> sources_;
    std::vector<std::unique_ptr<Zone>> zones_;
};