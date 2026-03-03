#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>

#include "UfwManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onRefresh();
    void onToggleFirewall();
    void onAddRule();
    void onDeleteRule();
    void onDefaultPolicy();

private:
    UfwManager *m_ufw;

    // Stacked views
    QStackedWidget *m_stack;

    // Disabled page
    QWidget *m_disabledPage;
    QPushButton *m_enableBtn;

    // Active page
    QWidget *m_activePage;
    QTableWidget *m_ruleTable;
    QPushButton *m_addBtn;
    QPushButton *m_deleteBtn;
    QPushButton *m_disableBtn;
    QPushButton *m_refreshBtn;
    QLabel *m_policyLabel;
    QLabel *m_statusLabel;

    void refreshState();
    void populateRules();
    QWidget *buildDisabledPage();
    QWidget *buildActivePage();
};

#endif // MAINWINDOW_H
