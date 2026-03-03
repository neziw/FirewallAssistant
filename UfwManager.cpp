#include "UfwManager.h"
#include <QProcess>
#include <QRegularExpression>

UfwManager::UfwManager(QObject *parent) : QObject(parent) {
}

QString UfwManager::runUfw(const QStringList &args) const {
    QProcess proc;
    proc.setProgram("ufw");
    proc.setArguments(args);
    proc.start();
    proc.waitForFinished(10000);
    return QString::fromUtf8(proc.readAllStandardOutput() + proc.readAllStandardError());
}

bool UfwManager::isActive() const {
    QString output = runUfw({"status"});
    return output.contains("Status: active");
}

QVector<UfwRule> UfwManager::getRules() const {
    QString output = runUfw({"status", "numbered"});

    QVector<UfwRule> rules;
    QStringList lines = output.split('\n');

    // ufw status numbered output looks like:
    // [ 1] 22/tcp                     ALLOW IN    Anywhere
    // [ 2] 80/tcp                     ALLOW IN    192.168.1.0/24
    static QRegularExpression rx(R"(\[\s*(\d+)\]\s+(.+?)\s+(ALLOW|DENY|REJECT|LIMIT)\s+(IN|OUT|FWD)?\s*(.*))");

    for (const auto &line : lines) {
        auto match = rx.match(line);
        if (match.hasMatch()) {
            UfwRule rule;
            rule.number = match.captured(1).toInt();
            rule.raw = line.trimmed();

            QString toField = match.captured(2).trimmed();
            rule.action = match.captured(3).trimmed();
            rule.direction = match.captured(4).trimmed();
            rule.from = match.captured(5).trimmed();

            // Parse port/protocol from toField (e.g., "22/tcp", "80,443/tcp", "Anywhere")
            if (toField.contains('/')) {
                QStringList parts = toField.split('/');
                rule.port = parts[0];
                rule.protocol = parts[1];
            } else {
                rule.to = toField;
                rule.port = toField;
                rule.protocol = "any";
            }

            if (rule.from.isEmpty() || rule.from == "Anywhere") {
                rule.from = "Anywhere";
            }

            rules.append(rule);
        }
    }

    return rules;
}

UfwRule UfwManager::parseLine(const QString &line, int number) const {
    UfwRule rule;
    rule.number = number;
    rule.raw = line;
    return rule;
}

bool UfwManager::enableFirewall() {
    QString output = runUfw({"--force", "enable"});
    return output.contains("active") || output.contains("enabled");
}

bool UfwManager::disableFirewall() {
    QString output = runUfw({"disable"});
    return output.contains("disabled") || output.contains("stopped");
}

bool UfwManager::addRule(const QString &action, const QString &port,
                          const QString &protocol, const QString &from,
                          const QString &direction) {
    QStringList args;

    // Build: ufw [allow/deny/reject/limit] [in/out] [from <addr>] [to any port <port>] [proto <proto>]
    args << action.toLower();

    if (!direction.isEmpty() && direction.toLower() != "in") {
        args << direction.toLower();
    }

    if (!from.isEmpty() && from.toLower() != "anywhere") {
        args << "from" << from;
    }

    if (!port.isEmpty()) {
        args << "to" << "any" << "port" << port;
    }

    if (!protocol.isEmpty() && protocol.toLower() != "any" && protocol.toLower() != "both") {
        args << "proto" << protocol.toLower();
    }

    QString output = runUfw(args);
    return output.contains("Rule added") || output.contains("Rules updated");
}

bool UfwManager::deleteRule(int ruleNumber) {
    QString output = runUfw({"--force", "delete", QString::number(ruleNumber)});
    return output.contains("deleted") || output.contains("Rule deleted");
}

bool UfwManager::setDefaultPolicy(const QString &policy, const QString &direction) {
    QString output = runUfw({"default", policy.toLower(), direction.toLower()});
    return output.contains("changed") || output.contains("Default");
}

QString UfwManager::getDefaultPolicy() const {
    QString output = runUfw({"status", "verbose"});

    // Extract "Default: deny (incoming), allow (outgoing), ..."
    for (const auto &line : output.split('\n')) {
        if (line.trimmed().startsWith("Default:")) {
            return line.trimmed();
        }
    }
    return "Default: unknown";
}
