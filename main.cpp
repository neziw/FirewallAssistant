#include <QApplication>
#include <QMessageBox>
#include <QProcess>
#include <unistd.h>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("FirewallAssistant");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("ZiumOS (neziw)");

    if (geteuid() != 0) {
        QString selfPath = QCoreApplication::applicationFilePath();
        QStringList args;
        args << "env";
        QByteArray display = qgetenv("DISPLAY");
        if (!display.isEmpty()) args << ("DISPLAY=" + display);

        QByteArray xauth = qgetenv("XAUTHORITY");
        if (!xauth.isEmpty()) {
            args << ("XAUTHORITY=" + xauth);
        } else {
            QByteArray home = qgetenv("HOME");
            if (!home.isEmpty()) args << ("XAUTHORITY=" + home + "/.Xauthority");
        }

        QByteArray waylandDisplay = qgetenv("WAYLAND_DISPLAY");
        if (!waylandDisplay.isEmpty()) args << ("WAYLAND_DISPLAY=" + waylandDisplay);

        QByteArray xdgRuntime = qgetenv("XDG_RUNTIME_DIR");
        if (!xdgRuntime.isEmpty()) args << ("XDG_RUNTIME_DIR=" + xdgRuntime);

        QByteArray qtPlatform = qgetenv("QT_QPA_PLATFORM");
        if (!qtPlatform.isEmpty()) args << ("QT_QPA_PLATFORM=" + qtPlatform);

        args << selfPath;
        for (int i = 1; i < argc; ++i) {
            args << QString::fromUtf8(argv[i]);
        }

        QProcess proc;
        proc.setProgram("pkexec");
        proc.setArguments(args);
        proc.setProcessChannelMode(QProcess::ForwardedChannels);

        proc.start();
        proc.waitForFinished(-1);

        return proc.exitCode();
    }

    MainWindow window;
    window.show();

    return app.exec();
}