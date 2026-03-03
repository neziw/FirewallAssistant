#include "MainWindow.h"

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>
#include <QVBoxLayout>

// ─── MainWindow ─────────────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle(tr("Firewall Assistant"));
    resize(900, 600);
    setMinimumSize(700, 450);

    m_ufw = new UfwManager(this);

    m_stack = new QStackedWidget;

    m_disabledPage = buildDisabledPage();
    m_activePage = buildActivePage();

    m_stack->addWidget(m_disabledPage);
    m_stack->addWidget(m_activePage);

    setCentralWidget(m_stack);

    // Status bar
    m_statusLabel = new QLabel;
    statusBar()->addPermanentWidget(m_statusLabel);
    statusBar()->setStyleSheet("QStatusBar { border-top: 1px solid palette(mid); }");

    refreshState();
}

// ─── Disabled Page ──────────────────────────────────────────────────────────────

QWidget *MainWindow::buildDisabledPage() {
    auto *page = new QWidget;
    page->setStyleSheet("background-color: palette(base);");
    auto *layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(20);

    // Big shield icon
    auto *iconLabel = new QLabel;
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setText("🛡️");
    QFont iconFont = iconLabel->font();
    iconFont.setPointSize(72);
    iconLabel->setFont(iconFont);
    layout->addWidget(iconLabel);

    // Warning title
    auto *titleLabel = new QLabel(tr("Firewall is Disabled"));
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(28);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("color: #ef4444;");
    layout->addWidget(titleLabel);

    // Educational message
    auto *msgLabel = new QLabel(
        tr("Your system is currently unprotected. A firewall is your first line of defense\n"
           "against unauthorized access and malicious network traffic.\n\n"
           "Without a firewall, all network ports are exposed, making your system\n"
           "vulnerable to port scanning, brute-force attacks, and exploitation.\n\n"
           "It is strongly recommended to enable UFW to protect your system.")
    );
    msgLabel->setAlignment(Qt::AlignCenter);
    msgLabel->setStyleSheet("color: palette(text); font-size: 13px; line-height: 1.6;");
    msgLabel->setWordWrap(true);
    msgLabel->setMaximumWidth(550);
    layout->addWidget(msgLabel, 0, Qt::AlignCenter);

    // Enable button
    m_enableBtn = new QPushButton(tr("  Enable Firewall  "));
    m_enableBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #22c55e; color: white; border: none;"
        "  padding: 14px 40px; border-radius: 8px;"
        "  font-size: 16px; font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #16a34a; }"
    );
    m_enableBtn->setCursor(Qt::PointingHandCursor);
    connect(m_enableBtn, &QPushButton::clicked, this, &MainWindow::onToggleFirewall);
    layout->addWidget(m_enableBtn, 0, Qt::AlignCenter);

    layout->addSpacing(30);

    return page;
}

// ─── Active Page ────────────────────────────────────────────────────────────────

QWidget *MainWindow::buildActivePage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    // Header
    auto *headerLayout = new QHBoxLayout;

    auto *titleLabel = new QLabel(tr("Firewall Rules"));
    QFont tf = titleLabel->font();
    tf.setPointSize(18);
    tf.setBold(true);
    titleLabel->setFont(tf);
    headerLayout->addWidget(titleLabel);

    headerLayout->addStretch();

    m_policyLabel = new QLabel;
    m_policyLabel->setStyleSheet(
        "color: palette(text); background: palette(alternate-base);"
        "padding: 6px 12px; border-radius: 6px; font-size: 11px;"
    );
    headerLayout->addWidget(m_policyLabel);

    layout->addLayout(headerLayout);

    // Toolbar
    auto *toolbarLayout = new QHBoxLayout;
    toolbarLayout->setSpacing(8);

    m_addBtn = new QPushButton(tr("+ Add Rule"));
    m_addBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #22c55e; color: white; border: none;"
        "  padding: 8px 16px; border-radius: 6px; font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #16a34a; }"
    );
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::onAddRule);
    toolbarLayout->addWidget(m_addBtn);

    m_deleteBtn = new QPushButton(tr("Delete Selected"));
    m_deleteBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #ef4444; color: white; border: none;"
        "  padding: 8px 16px; border-radius: 6px; font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #dc2626; }"
        "QPushButton:disabled { background-color: #555; color: #999; }"
    );
    connect(m_deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteRule);
    toolbarLayout->addWidget(m_deleteBtn);

    auto *policyBtn = new QPushButton(tr("Default Policy"));
    policyBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: palette(button); padding: 8px 16px;"
        "  border-radius: 6px; border: 1px solid palette(mid);"
        "}"
        "QPushButton:hover { background-color: palette(light); }"
    );
    connect(policyBtn, &QPushButton::clicked, this, &MainWindow::onDefaultPolicy);
    toolbarLayout->addWidget(policyBtn);

    toolbarLayout->addStretch();

    m_refreshBtn = new QPushButton(tr("Refresh"));
    m_refreshBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: palette(button); padding: 8px 16px;"
        "  border-radius: 6px; border: 1px solid palette(mid);"
        "}"
        "QPushButton:hover { background-color: palette(light); }"
    );
    connect(m_refreshBtn, &QPushButton::clicked, this, &MainWindow::onRefresh);
    toolbarLayout->addWidget(m_refreshBtn);

    m_disableBtn = new QPushButton(tr("Disable Firewall"));
    m_disableBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #f97316; color: white; border: none;"
        "  padding: 8px 16px; border-radius: 6px; font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #ea580c; }"
    );
    connect(m_disableBtn, &QPushButton::clicked, this, &MainWindow::onToggleFirewall);
    toolbarLayout->addWidget(m_disableBtn);

    layout->addLayout(toolbarLayout);

    // Rule table
    m_ruleTable = new QTableWidget;
    m_ruleTable->setColumnCount(6);
    m_ruleTable->setHorizontalHeaderLabels({
        tr("#"), tr("Port"), tr("Protocol"), tr("Action"), tr("Direction"), tr("From")
    });
    m_ruleTable->horizontalHeader()->setStretchLastSection(true);
    m_ruleTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_ruleTable->verticalHeader()->setVisible(false);
    m_ruleTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_ruleTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_ruleTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_ruleTable->setAlternatingRowColors(true);
    m_ruleTable->setFrameShape(QFrame::NoFrame);
    m_ruleTable->setStyleSheet(
        "QTableWidget { background: palette(base); border-radius: 8px; }"
        "QTableWidget::item { padding: 6px; }"
        "QTableWidget::item:selected { background: palette(highlight); }"
        "QHeaderView::section {"
        "  background: palette(window); border: none;"
        "  border-bottom: 2px solid palette(mid);"
        "  padding: 8px; font-weight: bold;"
        "}"
    );
    layout->addWidget(m_ruleTable, 1);

    return page;
}

// ─── State Management ───────────────────────────────────────────────────────────

void MainWindow::refreshState() {
    bool active = m_ufw->isActive();

    if (active) {
        m_stack->setCurrentWidget(m_activePage);
        populateRules();
        m_policyLabel->setText(m_ufw->getDefaultPolicy());
        m_statusLabel->setText(tr("🟢 Firewall active"));
        m_statusLabel->setStyleSheet("color: #22c55e; font-weight: bold;");
    } else {
        m_stack->setCurrentWidget(m_disabledPage);
        m_statusLabel->setText(tr("🔴 Firewall inactive"));
        m_statusLabel->setStyleSheet("color: #ef4444; font-weight: bold;");
    }
}

void MainWindow::populateRules() {
    auto rules = m_ufw->getRules();
    m_ruleTable->setRowCount(rules.size());

    for (int i = 0; i < rules.size(); ++i) {
        const auto &r = rules[i];

        auto *numItem = new QTableWidgetItem(QString::number(r.number));
        numItem->setTextAlignment(Qt::AlignCenter);
        m_ruleTable->setItem(i, 0, numItem);

        auto *portItem = new QTableWidgetItem(r.port);
        portItem->setTextAlignment(Qt::AlignCenter);
        m_ruleTable->setItem(i, 1, portItem);

        auto *protoItem = new QTableWidgetItem(r.protocol.toUpper());
        protoItem->setTextAlignment(Qt::AlignCenter);
        m_ruleTable->setItem(i, 2, protoItem);

        auto *actionItem = new QTableWidgetItem(r.action);
        actionItem->setTextAlignment(Qt::AlignCenter);
        // Color-code actions
        if (r.action == "ALLOW") {
            actionItem->setForeground(QColor("#22c55e"));
        } else if (r.action == "DENY" || r.action == "REJECT") {
            actionItem->setForeground(QColor("#ef4444"));
        } else if (r.action == "LIMIT") {
            actionItem->setForeground(QColor("#f59e0b"));
        }
        QFont af = actionItem->font();
        af.setBold(true);
        actionItem->setFont(af);
        m_ruleTable->setItem(i, 3, actionItem);

        auto *dirItem = new QTableWidgetItem(r.direction);
        dirItem->setTextAlignment(Qt::AlignCenter);
        m_ruleTable->setItem(i, 4, dirItem);

        auto *fromItem = new QTableWidgetItem(r.from);
        m_ruleTable->setItem(i, 5, fromItem);

        // Store rule number for deletion
        numItem->setData(Qt::UserRole, r.number);
    }

    m_deleteBtn->setEnabled(!rules.isEmpty());
}

// ─── Actions ────────────────────────────────────────────────────────────────────

void MainWindow::onRefresh() {
    refreshState();
}

void MainWindow::onToggleFirewall() {
    bool active = m_ufw->isActive();

    if (active) {
        auto reply = QMessageBox::warning(this, tr("Disable Firewall"),
            tr("Are you sure you want to disable the firewall?\n"
               "This will leave your system unprotected."),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            m_ufw->disableFirewall();
        }
    } else {
        m_ufw->enableFirewall();
    }

    refreshState();
}

void MainWindow::onAddRule() {
    QDialog dlg(this);
    dlg.setWindowTitle(tr("Add Firewall Rule"));
    dlg.setMinimumWidth(400);

    auto *layout = new QFormLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(20, 20, 20, 20);

    auto *actionCombo = new QComboBox;
    actionCombo->addItems({"Allow", "Deny", "Reject", "Limit"});
    layout->addRow(tr("Action:"), actionCombo);

    auto *dirCombo = new QComboBox;
    dirCombo->addItems({"In", "Out"});
    layout->addRow(tr("Direction:"), dirCombo);

    auto *portEdit = new QLineEdit;
    portEdit->setPlaceholderText(tr("e.g. 22, 80, 8000:9000"));
    layout->addRow(tr("Port:"), portEdit);

    auto *protoCombo = new QComboBox;
    protoCombo->addItems({"Any", "TCP", "UDP"});
    layout->addRow(tr("Protocol:"), protoCombo);

    auto *fromEdit = new QLineEdit;
    fromEdit->setPlaceholderText(tr("Anywhere (or IP like 192.168.1.0/24)"));
    layout->addRow(tr("From:"), fromEdit);

    // Info label with common presets
    auto *presetsLabel = new QLabel(
        tr("<b>Common ports:</b> SSH=22, HTTP=80, HTTPS=443, MySQL=3306, PostgreSQL=5432")
    );
    presetsLabel->setStyleSheet("color: gray; font-size: 11px;");
    presetsLabel->setWordWrap(true);
    layout->addRow(presetsLabel);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        QString port = portEdit->text().trimmed();
        if (port.isEmpty()) {
            QMessageBox::warning(this, tr("Error"), tr("Please enter a port."));
            return;
        }

        QString from = fromEdit->text().trimmed();
        bool ok = m_ufw->addRule(
            actionCombo->currentText(),
            port,
            protoCombo->currentText(),
            from,
            dirCombo->currentText()
        );

        if (!ok) {
            QMessageBox::warning(this, tr("Error"), tr("Failed to add rule. Check your input."));
        }

        refreshState();
    }
}

void MainWindow::onDeleteRule() {
    int row = m_ruleTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, tr("Info"), tr("Select a rule to delete."));
        return;
    }

    auto *item = m_ruleTable->item(row, 0);
    int ruleNumber = item->data(Qt::UserRole).toInt();

    auto reply = QMessageBox::question(this, tr("Delete Rule"),
        tr("Delete rule #%1?").arg(ruleNumber),
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        m_ufw->deleteRule(ruleNumber);
        refreshState();
    }
}

void MainWindow::onDefaultPolicy() {
    QDialog dlg(this);
    dlg.setWindowTitle(tr("Default Policy"));
    dlg.setMinimumWidth(350);

    auto *layout = new QFormLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(20, 20, 20, 20);

    auto *inCombo = new QComboBox;
    inCombo->addItems({"Deny", "Allow", "Reject"});
    layout->addRow(tr("Incoming:"), inCombo);

    auto *outCombo = new QComboBox;
    outCombo->addItems({"Allow", "Deny", "Reject"});
    layout->addRow(tr("Outgoing:"), outCombo);

    auto *infoLabel = new QLabel(
        tr("The default policy applies to connections that don't match any rule.\n"
           "Recommended: Deny incoming, Allow outgoing.")
    );
    infoLabel->setStyleSheet("color: gray; font-size: 11px;");
    infoLabel->setWordWrap(true);
    layout->addRow(infoLabel);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addRow(btns);

    if (dlg.exec() == QDialog::Accepted) {
        m_ufw->setDefaultPolicy(inCombo->currentText(), "incoming");
        m_ufw->setDefaultPolicy(outCombo->currentText(), "outgoing");
        refreshState();
    }
}
