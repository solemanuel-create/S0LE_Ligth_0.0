#include "usb-devices.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <initguid.h>
#include <devguid.h>
#include <QSet>
#include <array>

static QString suggestProfile(const QString& name) {
    if (name.contains("SL3000", Qt::CaseInsensitive)) return "SL3000";
    if (name.contains("ENTTEC", Qt::CaseInsensitive) && name.contains("Open", Qt::CaseInsensitive))
        return "ENTTEC Open DMX";
    if (name.contains("ENTTEC", Qt::CaseInsensitive) && name.contains("Pro", Qt::CaseInsensitive))
        return "ENTTEC DMX USB Pro";
    if (name.contains("DMXKing", Qt::CaseInsensitive)) return "DMXKing";
    if (name.contains("DMX", Qt::CaseInsensitive)) return "DMX informado pelo driver";
    if (name.contains("Lumikit", Qt::CaseInsensitive)) return "Lumikit informado pelo driver";
    return {};
}

QVector<UsbDmxCandidate> findUsbDmxCandidates(bool includeUnknown) {
    QVector<UsbDmxCandidate> result;
    QSet<QString> seen;
    struct DeviceClass { const GUID* guid; const char* transport; bool serial; };
    const DeviceClass classes[] = {
        {&GUID_DEVCLASS_PORTS, "Serial", true},
        {&GUID_DEVCLASS_USB, "USB", false},
        {&GUID_DEVCLASS_USBDEVICE, "USB", false},
        {&GUID_DEVCLASS_HIDCLASS, "HID", false}
    };
    for (const auto& cls : classes) {
        HDEVINFO devices = SetupDiGetClassDevsW(cls.guid, nullptr, nullptr, DIGCF_PRESENT);
        if (devices == INVALID_HANDLE_VALUE) continue;
        SP_DEVINFO_DATA data{};
        data.cbSize = sizeof(data);
        for (DWORD index = 0; SetupDiEnumDeviceInfo(devices, index, &data); ++index) {
            std::array<wchar_t, 2048> id{}, name{};
            if (!SetupDiGetDeviceInstanceIdW(devices, &data, id.data(), DWORD(id.size()), nullptr)) continue;
            auto readName = [&](DWORD property) {
                name.fill(0);
                return SetupDiGetDeviceRegistryPropertyW(devices, &data, property, nullptr,
                    reinterpret_cast<PBYTE>(name.data()), DWORD(name.size() * sizeof(wchar_t)), nullptr);
            };
            if (!readName(SPDRP_FRIENDLYNAME) && !readName(SPDRP_DEVICEDESC)) continue;
            QString instance = QString::fromWCharArray(id.data());
            QString friendly = QString::fromWCharArray(name.data());
            QString profile = suggestProfile(friendly);
            bool serialPort = cls.serial && (friendly.contains("(COM", Qt::CaseInsensitive)
                || instance.startsWith("FTDIBUS", Qt::CaseInsensitive));
            bool usbUnknown = includeUnknown && instance.startsWith("USB\\VID_", Qt::CaseInsensitive);
            if (!serialPort && profile.isEmpty() && !usbUnknown) continue;
            if (seen.contains(instance.toUpper())) continue;
            seen.insert(instance.toUpper());
            result.push_back({instance, friendly, cls.transport, profile});
        }
        SetupDiDestroyDeviceInfoList(devices);
    }
    return result;
}
