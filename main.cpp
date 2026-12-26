// Starts the program.
#include <stdio.h>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QStyleFactory>
#include "ui.h"

// ==================== main ====================

// The name of the SQL Server is kept in server.txt next to the program, so the
// program can move to another PC without being built again.
static QString settingsPath() {
    return QDir(QCoreApplication::applicationDirPath()).filePath("server.txt");
}

// The server name is kept in a small text file, using stdio.h.
static QString readServerName() {
    FILE* file = fopen(QFile::encodeName(settingsPath()).constData(), "r");
    if (file != NULL) {
        char line[200] = "";
        fgets(line, sizeof line, file);
        fclose(file);
        QString name = QString::fromUtf8(line).trimmed();
        if (!name.isEmpty()) return name;
    }
    return "localhost";
}

static void saveServerName(const QString& name) {
    FILE* file = fopen(QFile::encodeName(settingsPath()).constData(), "w");
    if (file != NULL) {
        fputs(name.toUtf8().constData(), file);
        fclose(file);
    }
}

// Connects and loads the data. If that fails, shows why and lets the user try
// another server name. Returns false if the user gives up.
static bool connectAndLoad(Database& db, CafeSystem& cafe) {
    QString server = readServerName();
    while (true) {
        try {
            QApplication::setOverrideCursor(Qt::WaitCursor);
            db.connectTo(server, "CAFENOVA");
            cafe.loadAll();
            QApplication::restoreOverrideCursor();
            saveServerName(server);
            return true;
        } catch (const DbError& error) {
            QApplication::restoreOverrideCursor();
            QString message = QString("%1\n\nCheck that SQL Server is running and that the CAFENOVA "
                                      "database was created.").arg(error.what());
            if (!askText(nullptr, "CAFENOVA cannot reach its database", message, "Server name",
                         "Try again", server))
                return false;
        }
    }
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("CAFENOVA");
    app.setWindowIcon(QIcon(picture("app", 64)));

    // Always use the light look, even when Windows is in dark mode.
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setPalette(appPalette());
    app.setStyleSheet(appStyle());

    Database db;
    CafeSystem cafe(db);
    if (!connectAndLoad(db, cafe)) return 1;

    MainWindow window(cafe, db);
    window.show();
    return app.exec();
}
