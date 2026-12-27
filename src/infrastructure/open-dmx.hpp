#pragma once
#include "sole/artnet.hpp"
#include <string>
#include <vector>
#include <memory>

struct FtdiDevice { std::string serial, description; };
class OpenDmx {
public:
    OpenDmx();
    ~OpenDmx();
    std::vector<FtdiDevice> devices();
    bool open(const std::string& serial);
    void frame(const sole::DmxFrame& frame);
    void close();
    std::string error() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
