#pragma once
#include <QString>
#include <QVector>

struct UsbDmxCandidate {
    QString instanceId;
    QString name;
    QString transport;
    QString suggestedProfile;
};
QVector<UsbDmxCandidate> findUsbDmxCandidates(bool includeUnknown = false);
