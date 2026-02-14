#include <QApplication>
#include <iostream>
#include <exception>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#endif

#include "ui/mainwindow.h"

static void logToFile(const char* msg) {
    std::ofstream f("C:\\Users\\max\\GPU Ops Monitor\\v2\\v2cpp\\build\\debug.log", std::ios::app);
    f << msg << std::endl;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Disable crash dialog
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#endif

    logToFile("=== APP START ===");

    try {
        logToFile("Creating QApplication...");
        QApplication app(argc, argv);
        app.setApplicationName("GPU Ops Monitor");
        app.setApplicationVersion("2.0.0");
        app.setOrganizationName("GPUOps");

        logToFile("Creating MainWindow...");
        gpuops::MainWindow window;

        logToFile("Showing window...");
        window.show();

        logToFile("Entering event loop...");
        return app.exec();
    } catch (const std::exception& e) {
        logToFile(e.what());
        return 1;
    } catch (...) {
        logToFile("Unknown exception");
        return 1;
    }
}
