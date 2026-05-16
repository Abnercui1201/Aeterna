#include <QCoreApplication>
#include <QDebug>
#include <QThread>
#include <QDir>
#include "PluginManager.h"
#include "ServiceBus.h"
#include "OscilloscopeManager.h"

#include <iostream>

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);
    QCoreApplication::addLibraryPath(a.applicationDirPath() + "/plugins");

    std::cout << "====================================================" << std::endl;
    std::cout << "  Aeterna - High-Frequency DAQ Verification Test" << std::endl;
    std::cout << "====================================================" << std::endl;

    QString pluginPath = QDir(a.applicationDirPath()).absoluteFilePath("plugins/SimulationEngine.dll");
    std::cout << "[1/5] Loading Simulation Plugin from: " << pluginPath.toStdString() << std::endl;
    
    IMotionEngine* engine = PluginManager::instance().loadEngine(pluginPath);
    if (!engine) {
        std::cerr << "[ERR] Could not load SimulationEngine.dll. Ensure it is built." << std::endl;
        return -1;
    }
    
    engine->initialize(QVariantMap());
    engine->setServo(0, true);
    
    std::cout << "[2/5] Initializing OscilloscopeManager (1ms polling interval)..." << std::endl;
    OscilloscopeManager scope;
    scope.startCollection(0, 1); 

    std::cout << "[3/5] Commanding simulated Axis 0 move (Target: 5000, Vel: 1000)..." << std::endl;
    engine->moveAbs(0, 5000, 1000);

    std::cout << "[4/5] Recording data for 2.0 seconds..." << std::endl;
    QThread::sleep(2);

    std::cout << "[5/5] Consuming data batch (Drain-on-Dequeue)..." << std::endl;
    QList<AxisState> samples = scope.drainSamples();
    
    std::cout << "----------------------------------------------------" << std::endl;
    std::cout << "TEST METRICS:" << std::endl;
    std::cout << " - Expected Samples: ~2000 (2.0s @ 1kHz)" << std::endl;
    std::cout << " - Actual Samples:   " << samples.size() << std::endl;
    
    bool throughputOk = (samples.size() >= 1900); 
    std::cout << " - Throughput Grade: " << (throughputOk ? "PASS (High Performance)" : "FAIL (Data Loss)") << std::endl;

    if (!samples.isEmpty()) {
        std::cout << " - Start Pos:       " << samples.first().position << std::endl;
        std::cout << " - End Pos:         " << samples.last().position << std::endl;
        bool motionOk = (samples.last().position > 1500);
        std::cout << " - Motion Integrity: " << (motionOk ? "PASS" : "FAIL") << std::endl;
    }
    std::cout << "----------------------------------------------------" << std::endl;

    scope.stopCollection();
    engine->release();
    std::cout << "Verification Session Complete." << std::endl;
    return 0; 
}
