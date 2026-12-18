#include <iostream>
#include <string>
#include <iomanip>
#include <exception>

using namespace std;

class BeamQuenchException : public exception {
private:
    string faultAlert;

public:
    BeamQuenchException(string alert) : faultAlert(alert) {}

    const char* what() const noexcept override {
        return faultAlert.c_str();
    }
};

template <typename T>
class BeamLuminosityLog {
private:
    T collisions[3];
    int count;

public:
    BeamLuminosityLog() : count(0) {}

    void logSample(T val) {
        if (count < 3) {
            collisions[count++] = val;
        }
    }

    T getPeakValue() const {
        if (count == 0) {
            return 0;
        }
        T peak = collisions[0];
        for (int i = 1; i < count; i++) {
            if (collisions[i] > peak) {
                peak = collisions[i];
            }
        }
        return peak;
    }
};

class BeamDumpVault {
private:
    string vaultCode;
    double graphiteCoreTempC;

public:
    BeamDumpVault(string code, double temp) : vaultCode(code), graphiteCoreTempC(temp) {}

    void reportDumpReadiness() const {
        cout << "Protected by Graphite Beam Dump [" << vaultCode << "] (Core Temp: "
             << fixed << setprecision(1) << graphiteCoreTempC << " C)." << endl;
    }
};

class RadioFrequencyCavity {
private:
    double acceleratingGradientMV;

public:
    RadioFrequencyCavity(double gradient) : acceleratingGradientMV(gradient) {}

    void verifyCavityField() const {
        if (acceleratingGradientMV < 5.0) {
            throw BeamQuenchException("ACCELERATION LOSS: RF cavity gradient fell below 5.0 MV/m threshold.");
        }
        cout << "Superconducting RF cavity locked at " << fixed << setprecision(2)
             << acceleratingGradientMV << " MV/m gradient." << endl;
    }
};

class AcceleratorSectorNode {
protected:
    string sectorID;
    bool beamActive;

public:
    static int activeSectors;

    AcceleratorSectorNode(string id) : sectorID(id), beamActive(true) {
        activeSectors++;
    }

    virtual ~AcceleratorSectorNode() {
        activeSectors--;
    }

    virtual void runBeamlineDiagnostics() = 0;

    friend class ColliderSafetySupervisor;

    friend ostream& operator<<(ostream& out, const AcceleratorSectorNode& node) {
        out << "[Collider Sector: " << node.sectorID << " | Beam: " << (node.beamActive ? "CIRCULATING" : "DUMPED") << "]";
        return out;
    }
};

int AcceleratorSectorNode::activeSectors = 0;

class DipoleMagnetModule : virtual public AcceleratorSectorNode {
protected:
    double bendingFieldTesla;

public:
    DipoleMagnetModule(string id, double field)
        : AcceleratorSectorNode(id), bendingFieldTesla(field) {}

    void verifyBendingMagnets() {
        if (bendingFieldTesla > 9.0) {
            throw BeamQuenchException("MAGNET QUENCH ALERT: NbTi dipole field exceeded 9.0 Tesla stability limit.");
        }
        cout << "Cryo-dipole bending magnets [" << sectorID << "] holding " << bendingFieldTesla << " Tesla." << endl;
    }
};

class UltraHighVacuumModule : virtual public AcceleratorSectorNode {
protected:
    double beamPipePressurePa;

public:
    UltraHighVacuumModule(string id, double pressure)
        : AcceleratorSectorNode(id), beamPipePressurePa(pressure) {}

    void checkPipeVacuum() {
        cout << "Beam pipe vacuum [" << sectorID << "] nominal at " << beamPipePressurePa << " nPa." << endl;
    }
};

class HadronColliderRing : public DipoleMagnetModule, public UltraHighVacuumModule {
private:
    RadioFrequencyCavity rfCavity;
    BeamDumpVault* dumpVault;
    BeamLuminosityLog<double> luminosityLog;
    double collisionEnergyTeV;

public:
    HadronColliderRing(string id, double tesla, double vacuumNPa, double rfMV, BeamDumpVault* dump, double energyTeV)
        : AcceleratorSectorNode(id),
          DipoleMagnetModule(id, tesla),
          UltraHighVacuumModule(id, vacuumNPa),
          rfCavity(rfMV),
          dumpVault(dump),
          collisionEnergyTeV(energyTeV) {
        luminosityLog.logSample(1.85);
        luminosityLog.logSample(2.10);
        luminosityLog.logSample(1.98);
    }

    ~HadronColliderRing() {
        cout << "Sector " << sectorID << " kicker magnets fired and beamline safely de-energized." << endl;
    }

    bool operator>(const HadronColliderRing& other) const {
        return this->collisionEnergyTeV > other.collisionEnergyTeV;
    }

    void runBeamlineDiagnostics() override {
        cout << "\n--- Hadron Collider Sector Telemetry: " << *this << " ---" << endl;
        if (dumpVault != nullptr) {
            dumpVault->reportDumpReadiness();
        }
        rfCavity.verifyCavityField();
        verifyBendingMagnets();
        checkPipeVacuum();
        cout << "Peak Beam Luminosity: " << fixed << setprecision(2) << luminosityLog.getPeakValue() << " x10^34 cm-2s-1" << endl;
        cout << "Center-of-Mass Energy: " << setprecision(1) << collisionEnergyTeV << " TeV" << endl;
    }
};

class ColliderSafetySupervisor {
public:
    void triggerBeamDump(AcceleratorSectorNode& node) {
        node.beamActive = false;
        cout << "Safety Supervisor Override -> Kicker magnets routed beam to dump on " << node.sectorID << endl;
    }
};

int main() {
    BeamDumpVault primaryDump("DUMP-UD62-A", 42.5);

    HadronColliderRing* sectorAlpha = new HadronColliderRing("LHC-ARC-12", 8.33, 1.4, 5.50, &primaryDump, 13.6);
    HadronColliderRing* sectorBeta = new HadronColliderRing("LHC-ARC-45", 9.65, 1.9, 5.20, &primaryDump, 14.2);

    AcceleratorSectorNode* ringNetwork[2] = { sectorAlpha, sectorBeta };

    for (int i = 0; i < 2; i++) {
        try {
            ringNetwork[i]->runBeamlineDiagnostics();
        } catch (const BeamQuenchException& e) {
            cout << "EXCEPTION CAUGHT -> " << e.what() << endl;
        }
    }

    if (*sectorBeta > *sectorAlpha) {
        cout << "\nEnergy Benchmark: LHC-ARC-45 targets higher center-of-mass collision energy." << endl;
    }

    ColliderSafetySupervisor supervisor;
    supervisor.triggerBeamDump(*sectorAlpha);

    cout << "\nActive Collider Sectors: " << AcceleratorSectorNode::activeSectors << endl;

    for (int i = 0; i < 2; i++) {
        delete ringNetwork[i];
    }

    cout << "Active Sectors After Dump: " << AcceleratorSectorNode::activeSectors << endl;

    return 0;
}
