#ifndef UFWMANAGER_H
#define UFWMANAGER_H

#include <QObject>
#include <QString>
#include <QVector>

struct UfwRule {
    int number = 0;
    QString to;
    QString action;     // ALLOW, DENY, REJECT, LIMIT
    QString from;
    QString protocol;   // tcp, udp, any
    QString port;
    QString direction;  // IN, OUT
    QString raw;        // raw line from ufw status
};

class UfwManager : public QObject {
    Q_OBJECT

public:
    explicit UfwManager(QObject *parent = nullptr);

    bool isActive() const;
    QVector<UfwRule> getRules() const;

    bool enableFirewall();
    bool disableFirewall();

    bool addRule(const QString &action, const QString &port,
                 const QString &protocol, const QString &from,
                 const QString &direction);
    bool deleteRule(int ruleNumber);

    bool setDefaultPolicy(const QString &policy, const QString &direction);
    QString getDefaultPolicy() const;

private:
    QString runUfw(const QStringList &args) const;
    UfwRule parseLine(const QString &line, int number) const;
};

#endif // UFWMANAGER_H
