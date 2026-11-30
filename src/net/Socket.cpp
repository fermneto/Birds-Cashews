#include "net/Socket.h"
#include <vector>

#ifdef _WIN32
#include <iphlpapi.h>
#include <mstcpip.h>
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
#else
#include <cerrno>
#include <fcntl.h>
#include <ifaddrs.h>
#include <sys/uio.h>
#include <net/if.h>
#include <unistd.h>
#endif
#include <algorithm>

namespace net::sock {
namespace {
#ifdef _WIN32
// O Winsock precisa ser iniciado uma vez por processo antes do primeiro socket.
struct Winsock {
    Winsock() { ok = WSAStartup(MAKEWORD(2, 2), &data) == 0; }
    ~Winsock() { if (ok) WSACleanup(); }
    WSADATA data{};
    bool ok = false;
};

bool startNetwork() {
    static Winsock winsock;
    return winsock.ok;
}
#else
bool startNetwork() { return true; }
#endif
} // namespace

Handle openUdp(bool nonBlocking) {
    if (!startNetwork()) return kInvalid;
#ifdef _WIN32
    const Handle socket = WSASocketW(AF_INET, SOCK_DGRAM, IPPROTO_UDP, nullptr, 0, WSA_FLAG_NO_HANDLE_INHERIT);
    if (socket == kInvalid) return kInvalid;
    if (nonBlocking) {
        u_long enable = 1;
        ioctlsocket(socket, FIONBIO, &enable);
    }
    // Sem isto, um ICMP "porta inacessivel" de um par que fechou vira erro no proximo recvfrom
    // e interrompe a leitura da fila inteira.
    BOOL report = FALSE;
    DWORD returned = 0;
    WSAIoctl(socket, SIO_UDP_CONNRESET, &report, sizeof(report), nullptr, 0, &returned, nullptr, nullptr);
    return socket;
#elif defined(__linux__)
    return ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC | (nonBlocking ? SOCK_NONBLOCK : 0), 0);
#else
    // macOS e os BSDs nao aceitam SOCK_NONBLOCK/SOCK_CLOEXEC no tipo do socket.
    const Handle socket = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (socket < 0) return kInvalid;
    fcntl(socket, F_SETFD, FD_CLOEXEC);
    if (nonBlocking) fcntl(socket, F_SETFL, fcntl(socket, F_GETFL, 0) | O_NONBLOCK);
    return socket;
#endif
}

void close(Handle socket) {
    if (socket == kInvalid) return;
#ifdef _WIN32
    ::closesocket(socket);
#else
    ::close(socket);
#endif
}

bool bindTo(Handle socket, const sockaddr_in& address) {
    return ::bind(socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0;
}

bool enableBroadcast(Handle socket) {
    const int enable = 1;
    return setsockopt(socket, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&enable), sizeof(enable)) == 0;
}

uint16_t localPort(Handle socket) {
    sockaddr_in address{};
    socklen_t size = sizeof(address);
    if (getsockname(socket, reinterpret_cast<sockaddr*>(&address), &size) != 0) return 0;
    return ntohs(address.sin_port);
}

void sendTo(Handle socket, const void* bytes, size_t size, const sockaddr_in& to) {
#ifdef _WIN32
    ::sendto(socket, static_cast<const char*>(bytes), static_cast<int>(size), 0,
             reinterpret_cast<const sockaddr*>(&to), sizeof(to));
#else
    ::sendto(socket, bytes, size, 0, reinterpret_cast<const sockaddr*>(&to), sizeof(to));
#endif
}

long receiveFrom(Handle socket, void* bytes, size_t capacity, sockaddr_in& from) {
#ifdef _WIN32
    for (;;) {
        int size = sizeof(from);
        const int length = ::recvfrom(socket, static_cast<char*>(bytes), static_cast<int>(capacity), 0,
                                      reinterpret_cast<sockaddr*>(&from), &size);
        if (length >= 0) return length;
        const int error = WSAGetLastError();
        if (error == WSAEMSGSIZE) return static_cast<long>(capacity) + 1;   // Truncado: o chamador descarta.
        if (error == WSAECONNRESET) continue;                               // Aviso de um par que saiu.
        return -1;
    }
#else
    // recvmsg avisa truncamento por MSG_TRUNC em msg_flags tanto no Linux quanto no macOS.
    iovec buffer{bytes, capacity};
    msghdr header{};
    header.msg_name = &from;
    header.msg_namelen = sizeof(from);
    header.msg_iov = &buffer;
    header.msg_iovlen = 1;
    for (;;) {
        const ssize_t length = ::recvmsg(socket, &header, 0);
        if (length < 0 && errno == EINTR) continue;
        if (length < 0) return -1;
        if (header.msg_flags & MSG_TRUNC) return static_cast<long>(capacity) + 1;
        return static_cast<long>(length);
    }
#endif
}

bool isThisMachine(uint32_t networkOrderAddress) {
    if ((ntohl(networkOrderAddress) >> 24) == 127) return true;
#ifdef _WIN32
    ULONG size = 16 * 1024;
    std::vector<unsigned char> storage;
    const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG result = ERROR_BUFFER_OVERFLOW;
    for (int attempt = 0; attempt < 3 && result == ERROR_BUFFER_OVERFLOW; ++attempt) {
        storage.resize(size);
        result = GetAdaptersAddresses(AF_INET, flags, nullptr,
                                      reinterpret_cast<IP_ADAPTER_ADDRESSES*>(storage.data()), &size);
    }
    if (result != NO_ERROR) return false;
    for (auto* adapter = reinterpret_cast<const IP_ADAPTER_ADDRESSES*>(storage.data()); adapter; adapter = adapter->Next) {
        for (auto* unicast = adapter->FirstUnicastAddress; unicast; unicast = unicast->Next) {
            const sockaddr* address = unicast->Address.lpSockaddr;
            if (address && address->sa_family == AF_INET &&
                reinterpret_cast<const sockaddr_in*>(address)->sin_addr.s_addr == networkOrderAddress) return true;
        }
    }
    return false;
#else
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) != 0) return false;
    bool found = false;
    for (const ifaddrs* item = list; item && !found; item = item->ifa_next) {
        if (!item->ifa_addr || item->ifa_addr->sa_family != AF_INET) continue;
        found = reinterpret_cast<const sockaddr_in*>(item->ifa_addr)->sin_addr.s_addr == networkOrderAddress;
    }
    freeifaddrs(list);
    return found;
#endif
}

std::vector<uint32_t> broadcastAddresses() {
    std::vector<uint32_t> result;
    const auto add = [&](uint32_t networkOrder) {
        if (std::find(result.begin(), result.end(), networkOrder) == result.end()) result.push_back(networkOrder);
    };
#ifdef _WIN32
    ULONG size = 16 * 1024;
    std::vector<unsigned char> storage;
    const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG status = ERROR_BUFFER_OVERFLOW;
    for (int attempt = 0; attempt < 3 && status == ERROR_BUFFER_OVERFLOW; ++attempt) {
        storage.resize(size);
        status = GetAdaptersAddresses(AF_INET, flags, nullptr,
                                      reinterpret_cast<IP_ADAPTER_ADDRESSES*>(storage.data()), &size);
    }
    if (status != NO_ERROR) return result;
    for (auto* adapter = reinterpret_cast<const IP_ADAPTER_ADDRESSES*>(storage.data()); adapter; adapter = adapter->Next) {
        if (adapter->OperStatus != IfOperStatusUp || adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        for (auto* unicast = adapter->FirstUnicastAddress; unicast; unicast = unicast->Next) {
            const sockaddr* address = unicast->Address.lpSockaddr;
            const unsigned prefix = unicast->OnLinkPrefixLength;
            if (!address || address->sa_family != AF_INET || prefix == 0 || prefix >= 31) continue;
            const uint32_t host = ntohl(reinterpret_cast<const sockaddr_in*>(address)->sin_addr.s_addr);
            if ((host >> 24) == 127 || (host >> 16) == 0xA9FE) continue;   // Loopback e 169.254 (sem DHCP).
            add(htonl(host | (0xFFFFFFFFu >> prefix)));
        }
    }
#else
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) != 0) return result;
    for (const ifaddrs* item = list; item; item = item->ifa_next) {
        if (!item->ifa_addr || item->ifa_addr->sa_family != AF_INET || !item->ifa_netmask) continue;
        if (!(item->ifa_flags & IFF_UP) || !(item->ifa_flags & IFF_BROADCAST) || (item->ifa_flags & IFF_LOOPBACK)) continue;
        const uint32_t host = ntohl(reinterpret_cast<const sockaddr_in*>(item->ifa_addr)->sin_addr.s_addr);
        const uint32_t mask = ntohl(reinterpret_cast<const sockaddr_in*>(item->ifa_netmask)->sin_addr.s_addr);
        if (mask == 0 || (host >> 16) == 0xA9FE) continue;
        add(htonl(host | ~mask));
    }
    freeifaddrs(list);
#endif
    return result;
}

uint16_t freeLoopbackPort() {
    const Handle socket = openUdp(false);
    if (socket == kInvalid) return 0;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    const uint16_t port = bindTo(socket, address) ? localPort(socket) : 0;
    close(socket);
    return port;
}

} // namespace net::sock
