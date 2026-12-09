#pragma once
#include <string>
#include <cstdint>
#include <functional>

namespace nitrogen::networking {

enum class NetMessage : uint8_t {
    Hello, Position, TileUpdate, ClimateUpdate, Chat, Disconnect
};

struct NetPacket {
    NetMessage type;
    uint32_t senderId;
    std::string payload;
};

class NetworkLayer {
public:
    NetworkLayer();
    ~NetworkLayer();

    bool connect(const std::string& host, uint16_t port);
    void disconnect();

    bool send(NetMessage type, const std::string& payload = "");
    bool poll(NetPacket& out);

    bool connected() const { return connected_; }
    std::string host() const { return host_; }
    uint16_t port() const { return port_; }

private:
    std::string host_;
    uint16_t port_ = 27448;
    bool connected_ = false;
};

} // namespace nitrogen::networking
