#include "Songoo/SongooDecouverteLocale.h"
#include "NKNetwork/Transport/NkSocket.h"
#include <cstring>
namespace nkentseu { namespace jeux { namespace songoo {
namespace {
constexpr uint16 kPortDecouverte = 7778;
constexpr char kSignature[] = "Songoo-LAN-v1";
}
NkSongooDecouverteLocale::NkSongooDecouverteLocale() : mSocket(new net::NkSocket) {}
NkSongooDecouverteLocale::~NkSongooDecouverteLocale() { Arreter(); delete mSocket; }
bool NkSongooDecouverteLocale::DemarrerRecherche() {
    Arreter();
    if (net::NkSocket::PlatformInit() != net::NkNetResult::NK_NET_OK) return false;
    mPlateforme = true;
    if (mSocket->Create(net::NkAddress::Any(kPortDecouverte), net::NkSocket::Type::NK_UDP) != net::NkNetResult::NK_NET_OK
        || mSocket->SetNonBlocking(true) != net::NkNetResult::NK_NET_OK) { Arreter(); return false; }
    mRecherche = true; return true;
}
bool NkSongooDecouverteLocale::DemarrerAnnonce() {
    Arreter();
    if (net::NkSocket::PlatformInit() != net::NkNetResult::NK_NET_OK) return false;
    mPlateforme = true;
    if (mSocket->Create(net::NkAddress::Any(0), net::NkSocket::Type::NK_UDP) != net::NkNetResult::NK_NET_OK
        || mSocket->SetBroadcast(true) != net::NkNetResult::NK_NET_OK
        || mSocket->SetNonBlocking(true) != net::NkNetResult::NK_NET_OK) { Arreter(); return false; }
    mRecherche = false; return true;
}
bool NkSongooDecouverteLocale::Annoncer() {
    if (!mPlateforme || mRecherche) return false;
    return mSocket->SendTo(kSignature, sizeof(kSignature), net::NkAddress(255,255,255,255,kPortDecouverte)) == net::NkNetResult::NK_NET_OK;
}
int NkSongooDecouverteLocale::Recevoir(char *ipv4, uint32 capacite) {
    if (!mPlateforme || !mRecherche || !ipv4 || capacite < 16) return -1;
    uint8 buffer[128]; uint32 taille = 0; net::NkAddress provenance;
    if (mSocket->RecvFrom(buffer, sizeof buffer, taille, provenance) != net::NkNetResult::NK_NET_OK) return -1;
    if (!taille) return 0;
    if (taille != sizeof(kSignature) || std::memcmp(buffer, kSignature, sizeof(kSignature)) != 0) return 0;
    const NkString texte = provenance.ToString();
    const char *p = texte.CStr(); uint32 i = 0;
    while (p[i] && p[i] != ':' && i < 15) { ipv4[i] = p[i]; ++i; }
    if (!i || p[i] != ':') return 0;
    ipv4[i] = 0; return 1;
}
void NkSongooDecouverteLocale::Arreter() {
    mSocket->Close();
    if (mPlateforme) { net::NkSocket::PlatformShutdown(); mPlateforme = false; }
    mRecherche = false;
}
}}}
