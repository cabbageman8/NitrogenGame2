#include "network_layer/network_layer.hpp"
#include "logger/logger.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>

namespace nitrogen::networking {

NetworkLayer::NetworkLayer() = default;

NetworkLayer::~NetworkLayer() { disconnect(); }

bool NetworkLayer::connect(const std::string& host, uint16_t port) {
    host_ = host;
    port_ = port;

    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        LOG_ERROR("NetworkLayer: socket() failed");
        return false;
    }

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    ::inet_pton(AF_INET, host.c_str(), &addr.sin_addr);

    if (::connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(fd);
        LOG_ERROR("NetworkLayer: connect(" + host + ":" + std::to_string(port) + ") failed");
        return false;
    }

    connected_ = true;
    LOG_INFO("NetworkLayer connected to " + host + ":" + std::to_string(port));
    return true;
}

void NetworkLayer::disconnect() {
    if (connected_) {
        LOG_INFO("NetworkLayer disconnected");
        connected_ = false;
    }
}

bool NetworkLayer::send(NetMessage, const std::string& payload) {
    if (!connected_) return false;
    LOG_INFO("NetworkLayer::send (" + std::to_string(payload.size()) + " bytes)");
    return true;
}

bool NetworkLayer::poll(NetPacket& out) {
    out = NetPacket{};
    return false;
}

} // namespace nitrogen::networking
