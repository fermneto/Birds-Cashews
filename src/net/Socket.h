#pragma once
// Camada fina sobre os sockets do sistema. No Linux e no macOS sao os sockets POSIX; no Windows, o Winsock.
// So o necessario para UDP IPv4: o resto do codigo de rede nao precisa saber em que sistema esta.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
// O windows.h define near e far como macros vazias (heranca do Windows 16 bits), o que quebra
// variaveis com esses nomes em qualquer arquivo que o inclua depois.
#undef near
#undef far
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif
#include <cstddef>
#include <cstdint>
#include <vector>

namespace net::sock {

#ifdef _WIN32
using Handle = SOCKET;
inline const Handle kInvalid = INVALID_SOCKET;
#else
using Handle = int;
inline constexpr Handle kInvalid = -1;
#endif

// Abre um socket UDP. Nao bloqueante por padrao: receive retorna -1 quando nao ha nada para ler.
Handle openUdp(bool nonBlocking = true);
void close(Handle socket);
bool bindTo(Handle socket, const sockaddr_in& address);
bool enableBroadcast(Handle socket);
// Porta local escolhida pelo sistema depois de um bind na porta 0; 0 se falhar.
uint16_t localPort(Handle socket);

void sendTo(Handle socket, const void* bytes, size_t size, const sockaddr_in& to);
// Tamanho do datagrama lido, ou -1 quando a fila esvaziou. Um datagrama maior que capacity retorna
// um valor maior que capacity (o conteudo vem truncado), para quem chama poder descarta-lo.
long receiveFrom(Handle socket, void* bytes, size_t capacity, sockaddr_in& from);

// Verdadeiro para 127.x e para qualquer IPv4 das interfaces deste computador.
bool isThisMachine(uint32_t networkOrderAddress);

// Endereco de broadcast de cada rede local ativa (ex.: 192.168.0.255), em ordem de rede.
// O 255.255.255.255 sai so pela interface preferida do sistema; no Windows ela costuma ser
// um adaptador virtual (WSL, Hyper-V, VirtualBox, VPN) e a procura nunca chega no Wi-Fi.
std::vector<uint32_t> broadcastAddresses();

// Porta UDP livre em 127.0.0.1, para os testes subirem salas sem colidir.
uint16_t freeLoopbackPort();

} // namespace net::sock
