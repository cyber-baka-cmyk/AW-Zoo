#include "ui/mainwindow.h"
#include "sources/camerasource.h"
#include "ui/journal_window.h"
#include "sources/manualsource.h"
#include "models/operator_view_model.h"
#include "ui/settingsdialog.h"
#include "database/dbmanager.h"
#include "ui/dbviewerwindow.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {
QString riskToString(Risk r) {
    switch (r) {
    case Risk::Low:    return QStringLiteral("низкий");
    case Risk::Medium: return QStringLiteral("средний");
    case Risk::High:   return QStringLiteral("ВЫСОКИЙ");
    }
    return QStringLiteral("—");
}
}

MainWindow::MainWindow(const User& user, QWidget* parent) : QMainWindow(parent), currentUser_(user) {
    setWindowTitle("Периметр — " + user.username + " (" + roleToString(user.role) + ")");
    resize(1000, 600);

    // Демо-зоны (с Animal внутри Aviary)
    {
        zones_.push_back(std::make_unique<Aviary>(1, "Вольер 1 — слоны",
                                                  Barrier{BarrierState::Closed}));
        auto a3 = std::make_unique<Aviary>(3, "Вольер 3 — приматы",
                                           Barrier{BarrierState::Closed});
        a3->addAnimal(Animal{1, "шимпанзе", "Кеша"});
        a3->addAnimal(Animal{2, "шимпанзе", "Люся"});
        zones_.push_back(std::move(a3));
        auto a5 = std::make_unique<Aviary>(5, "Вольер 5 — тигры",
                                           Barrier{BarrierState::Closed});
        a5->addAnimal(Animal{3, "тигр", "Амур"});
        zones_.push_back(std::move(a5));
    }

    vm_ = new OperatorViewModel(this);
    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);

    table_ = new QTableWidget(central);
    table_->setColumnCount(5);
    table_->setHorizontalHeaderLabels({"#", "Время", "Тип", "Зона", "Статус"});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->setVisible(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* rightPanel = new QWidget(central);
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    details_ = new QLabel(QStringLiteral("Выберите тревогу"), rightPanel);
    details_->setWordWrap(true);
    details_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    details_->setMinimumWidth(300);

    ackButton_         = new QPushButton(QStringLiteral("Подтвердить"), rightPanel);
    dismissButton_     = new QPushButton(QStringLiteral("Отклонить"), rightPanel);
    escalateButton_    = new QPushButton(QStringLiteral("Эскалировать"), rightPanel);
    ackByBossButton_   = new QPushButton(QStringLiteral("Подтвердить (старший)"), rightPanel);
    dismissByBossButton_= new QPushButton(QStringLiteral("Отклонить (старший)"), rightPanel);
    lockZoneButton_    = new QPushButton(QStringLiteral("Закрыть ограждение"), rightPanel);
    unlockZoneButton_  = new QPushButton(QStringLiteral("Открыть ограждение"), rightPanel);
    closeShiftButton_  = new QPushButton(QStringLiteral("Закрыть смену"), rightPanel);
    journalButton_     = new QPushButton(QStringLiteral("Журнал смены…"), rightPanel);
    settingsButton_    = new QPushButton(QStringLiteral("Настройки…"), rightPanel);
    exportButton_      = new QPushButton(QStringLiteral("Экспорт журнала"), rightPanel);
    cancelExportButton_= new QPushButton(QStringLiteral("Отмена"), rightPanel);
    cancelExportButton_->setVisible(false);
    progress_ = new QProgressBar(rightPanel);
    progress_->setRange(0, 100);
    progress_->setVisible(false);
    dbButton_ = new QPushButton(QStringLiteral("База данных…"), rightPanel);

    rightLayout->addWidget(details_);
    rightLayout->addStretch();
    rightLayout->addWidget(ackButton_);
    rightLayout->addWidget(dismissButton_);
    rightLayout->addWidget(escalateButton_);
    rightLayout->addWidget(ackByBossButton_);
    rightLayout->addWidget(dismissByBossButton_);
    rightLayout->addSpacing(8);
    rightLayout->addWidget(lockZoneButton_);
    rightLayout->addWidget(unlockZoneButton_);
    rightLayout->addSpacing(12);
    rightLayout->addWidget(journalButton_);
    rightLayout->addWidget(settingsButton_);
    rightLayout->addWidget(closeShiftButton_);
    rightLayout->addSpacing(12);
    rightLayout->addWidget(exportButton_);
    rightLayout->addWidget(cancelExportButton_);
    rightLayout->addWidget(progress_);
    rightLayout->addWidget(dbButton_);

    mainLayout->addWidget(table_, 2);
    mainLayout->addWidget(rightPanel, 1);
    setCentralWidget(central);

    statusLabel_ = new QLabel(this);
    statusBar()->addWidget(statusLabel_);

    connect(table_, &QTableWidget::itemSelectionChanged, this, &MainWindow::onSelectionChanged);
    connect(ackButton_, &QPushButton::clicked, this, &MainWindow::onAcknowledge);
    connect(dismissButton_, &QPushButton::clicked, this, &MainWindow::onDismiss);
    connect(escalateButton_, &QPushButton::clicked, this, &MainWindow::onEscalate);
    connect(ackByBossButton_, &QPushButton::clicked, this, &MainWindow::onAckByBoss);
    connect(dismissByBossButton_, &QPushButton::clicked, this, &MainWindow::onDismissByBoss);
    connect(lockZoneButton_, &QPushButton::clicked, this, &MainWindow::onLockZone);
    connect(unlockZoneButton_, &QPushButton::clicked, this, &MainWindow::onUnlockZone);
    connect(closeShiftButton_, &QPushButton::clicked, this, &MainWindow::onCloseShift);
    connect(journalButton_, &QPushButton::clicked, this, &MainWindow::onOpenJournal);
    connect(settingsButton_, &QPushButton::clicked, this, &MainWindow::onOpenSettings);
    connect(exportButton_, &QPushButton::clicked, this, &MainWindow::onExport);
    connect(cancelExportButton_, &QPushButton::clicked, this, &MainWindow::onCancelExport);
    connect(dbButton_, &QPushButton::clicked, this, &MainWindow::onOpenDbViewer);
    
    connect(vm_, &OperatorViewModel::logChanged,       this, &MainWindow::refreshAlerts);
    connect(vm_, &OperatorViewModel::selectionChanged, this, &MainWindow::refreshDetails);
    connect(vm_, &OperatorViewModel::statusChanged,    this, &MainWindow::refreshStatus);
    connect(vm_, &OperatorViewModel::exportProgress,   progress_, &QProgressBar::setValue);
    connect(vm_, &OperatorViewModel::exportFinished,   this, [this](bool cancelled) {
        progress_->setVisible(false);
        cancelExportButton_->setVisible(false);
        statusBar()->showMessage(cancelled ? QStringLiteral("Экспорт отменён")
                                           : QStringLiteral("Экспорт завершён"), 4000);
    });
    connect(vm_, &OperatorViewModel::shiftCloseFinished, this, [this](bool ok) {
        QMessageBox::information(this, QStringLiteral("Смена"),
            ok ? QStringLiteral("Смена закрыта, журнал записан в shift_journal.json")
               : QStringLiteral("Не удалось закрыть смену (уже закрыта или ошибка записи)"));
    });

    refreshAlerts();
    refreshDetails();
    refreshStatus();

    cameraSource_ = new CameraSource(5);
    manualSource_ = new ManualSource();
    sources_.push_back(cameraSource_);
    sources_.push_back(manualSource_);

    pollTimer_ = new QTimer(this);
    connect(pollTimer_, &QTimer::timeout, this, [this] {
        for (auto* src : sources_)
            for (const auto& na : src->poll())
                vm_->raiseAlert(na.kind, na.zoneId);
    });
    pollTimer_->start(1000);
}

MainWindow::~MainWindow() {
    delete cameraSource_;
    delete manualSource_;
}

// ===== helpers =====
Aviary* MainWindow::findAviary(int zoneId) {
    for (auto& z : zones_)
        if (z->id() == zoneId)
            if (auto* a = dynamic_cast<Aviary*>(z.get()))
                return a;
    return nullptr;
}
Aviary* MainWindow::selectedAviary() {
    const Alert* a = vm_->selected();
    return a ? findAviary(a->zoneId()) : nullptr;
}

// ===== refresh =====
void MainWindow::refreshAlerts() {
    QSignalBlocker blocker(table_);
    table_->setRowCount(0);
    const auto& alerts = vm_->log().alerts();
    table_->setRowCount(static_cast<int>(alerts.size()));
    for (int i = 0; i < static_cast<int>(alerts.size()); ++i) {
        const Alert& a = *alerts[i];
        table_->setItem(i, 0, new QTableWidgetItem(QString::number(a.id())));
        table_->setItem(i, 1, new QTableWidgetItem(
            a.raisedAt().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))));
        table_->setItem(i, 2, new QTableWidgetItem(kindToString(a.kind())));
        table_->setItem(i, 3, new QTableWidgetItem(QStringLiteral("Зона #%1").arg(a.zoneId())));
        table_->setItem(i, 4, new QTableWidgetItem(statusToString(a.status())));
    }
    const int id = vm_->selectedId();
    if (id >= 0) {
        for (int i = 0; i < table_->rowCount(); ++i)
            if (table_->item(i, 0)->text().toInt() == id) { table_->selectRow(i); break; }
    }
}

void MainWindow::onSelectionChanged() {
    const int row = table_->currentRow();
    vm_->selectAlert(row < 0 ? -1 : table_->item(row, 0)->text().toInt());
}

void MainWindow::refreshDetails() {
    const Alert* a = vm_->selected();
    if (!a) {
        details_->setText(QStringLiteral("Выберите тревогу"));
    } else {
        QString zoneName = QStringLiteral("Зона #%1").arg(a->zoneId());
        QString riskInfo;
        QString animalsInfo;
        if (auto* av = findAviary(a->zoneId())) {
            zoneName = av->name();
            riskInfo = QStringLiteral("\nРиск зоны: %1").arg(riskToString(av->riskLevel()));
            if (!av->animals().empty()) {
                animalsInfo = QStringLiteral("\nЖивотные: ");
                for (const auto& an : av->animals())
                    animalsInfo += QStringLiteral("%1 %2; ").arg(an.species(), an.name());
            }
        }
        details_->setText(QStringLiteral(
            "Тревога #%1\n\nВремя:  %2\nТип:    %3\nЗона:   %4\nСтатус: %5%6%7")
            .arg(a->id())
            .arg(a->raisedAt().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss")))
            .arg(kindToString(a->kind()))
            .arg(zoneName)
            .arg(statusToString(a->status()))
            .arg(riskInfo)
            .arg(animalsInfo));
    }

    const bool closed = vm_->isShiftClosed();
    ackButton_->setEnabled(vm_->canAcknowledge() && !closed);
    dismissButton_->setEnabled(vm_->canDismiss() && !closed);
    escalateButton_->setEnabled(vm_->canEscalate() && !closed);
    ackByBossButton_->setEnabled(vm_->canAckByBoss() && !closed);
    dismissByBossButton_->setEnabled(vm_->canDismissByBoss() && !closed);

    Aviary* av = selectedAviary();
    lockZoneButton_->setEnabled(av && !av->barrier().isSecure());
    unlockZoneButton_->setEnabled(av && av->barrier().isSecure());
}

void MainWindow::refreshStatus() {
    const bool exporting = vm_->isExporting();
    exportButton_->setEnabled(!exporting);
    cancelExportButton_->setVisible(exporting);
    progress_->setVisible(exporting);
    if (exporting) progress_->setValue(0);

    closeShiftButton_->setEnabled(!vm_->isShiftClosed());

    statusLabel_->setText(QStringLiteral(
        "Оператор: %1 | Активных: %2 | Критических зон: %3 | Смена: %4")
        .arg(vm_->operatorName())
        .arg(vm_->log().activeCount())
        .arg(vm_->criticalZonesCount())
        .arg(vm_->isShiftClosed() ? QStringLiteral("закрыта") : QStringLiteral("открыта")));
}

// ===== actions =====
void MainWindow::onAcknowledge() { vm_->acknowledge(); }
void MainWindow::onEscalate()    { vm_->escalate(); }
void MainWindow::onAckByBoss()   { vm_->acknowledgeByBoss(); }
void MainWindow::onDismissByBoss(){ vm_->dismissByBoss(); }

void MainWindow::onDismiss() {
    if (!vm_->canDismiss()) return;
    if (!confirmDangerousAction()) return;
    vm_->dismiss();
}

void MainWindow::onLockZone() {
    if (auto* av = selectedAviary()) { av->lock(); refreshDetails(); }
}
void MainWindow::onUnlockZone() {
    if (auto* av = selectedAviary()) { av->unlock(); refreshDetails(); }
}

void MainWindow::onCloseShift() {
    if (vm_->isShiftClosed()) return;
    if (QMessageBox::question(this, "Закрыть смену?",
            "Журнал будет записан в файл и в БД, новые записи запрещены.")
        != QMessageBox::Yes) return;

    vm_->closeShift(QStringLiteral("shift_journal.json"));
    if (!vm_->isShiftClosed()) return;

    QString err;
    if (!DbManager::instance().insertEntries(vm_->journal(), &err)) {
        QMessageBox::warning(this, "БД",
            "Не удалось записать журнал в БД: " + err);
    }
    refreshDetails();
    refreshStatus();
}

bool MainWindow::confirmDangerousAction() {
    bool ok = false;
    const QString text = QInputDialog::getText(this,
        QStringLiteral("Опасное действие"),
        QStringLiteral("Отклонение тревоги необратимо.\nВведите слово ОТКЛОНИТЬ:"),
        QLineEdit::Normal, QString(), &ok);
    if (!ok) return false;
    if (text.trimmed().compare(QStringLiteral("ОТКЛОНИТЬ"), Qt::CaseInsensitive) != 0) {
        QMessageBox::warning(this, QStringLiteral("Отменено"),
            QStringLiteral("Слово не совпало."));
        return false;
    }
    return true;
}

void MainWindow::onOpenJournal() {
    if (!journalWindow_) journalWindow_ = new ShiftJournalWindow(vm_, this);
    journalWindow_->show(); journalWindow_->raise(); journalWindow_->activateWindow();
}

void MainWindow::onOpenDbViewer() {
    if (!dbViewerWindow_) dbViewerWindow_ = new DbViewerWindow(currentUser_, this);
    dbViewerWindow_->show();
    dbViewerWindow_->raise();
    dbViewerWindow_->activateWindow();
}

void MainWindow::onOpenSettings() {
    SettingsDialog dlg(vm_->operatorName(), vm_->criticalThreshold(), this);
    if (dlg.exec() == QDialog::Accepted)
        vm_->applySettings(dlg.operatorName(), dlg.criticalThreshold());
}
void MainWindow::onExport()       { vm_->startExport(); }
void MainWindow::onCancelExport() { vm_->cancelExport(); }