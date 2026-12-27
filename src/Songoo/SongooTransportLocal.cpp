#include "Songoo/SongooTransportLocal.h"
#include "Songoo/SongooSessionLocal.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKNetwork/Protocol/NkConnection.h"
#include <cstring>
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <iphlpapi.h>
#elif defined(NKENTSEU_PLATFORM_POSIX)
#include <ifaddrs.h>
#include <net/if.h>
#endif
namespace nkentseu { namespace jeux { namespace songoo {
NkSongooTransportLocal::NkSongooTransportLocal() : mReseau(new net::NkConnectionManager) {}
NkSongooTransportLocal::~NkSongooTransportLocal() { Arreter(); delete mReseau; }
bool NkSongooTransportLocal::Heberger(uint16 port) {
    Arreter();
    if (!port) { mEtat = NkEtatTransportLocal::Erreur; return false; }
    mInitialise = true;
    mReseau->onPeerConnected = [this](net::NkPeerId) {
        auto attendu = NkEtatTransportLocal::Attente;
        mEtat.compare_exchange_strong(attendu, NkEtatTransportLocal::Connecte);
    };
    mReseau->onPeerDisconnected = [this](net::NkPeerId, const char *) {
        auto attendu = NkEtatTransportLocal::Connecte;
        mEtat.compare_exchange_strong(attendu, NkEtatTransportLocal::Perdu);
    };
    mEtat = NkEtatTransportLocal::Attente;
    if (mReseau->StartServer(port, 1) != net::NkNetResult::NK_NET_OK) { Arreter(); mEtat = NkEtatTransportLocal::Erreur; return false; }
    return true;
}
bool NkSongooTransportLocal::Rejoindre(const char *ipv4, uint16 port) {
    Arreter();
    if (!ipv4 || !*ipv4 || !port) { mEtat = NkEtatTransportLocal::Erreur; return false; }
    const net::NkAddress adresse(ipv4, port);
    if (!adresse.IsValid()) { mEtat = NkEtatTransportLocal::Erreur; return false; }
    mInitialise = true;
    mReseau->onPeerConnected = [this](net::NkPeerId) {
        auto attendu = NkEtatTransportLocal::Attente;
        mEtat.compare_exchange_strong(attendu, NkEtatTransportLocal::Connecte);
    };
    mReseau->onPeerDisconnected = [this](net::NkPeerId, const char *) {
        const auto etat = mEtat.load();
        if (etat != NkEtatTransportLocal::Arrete) mEtat = NkEtatTransportLocal::Perdu;
    };
    mEtat = NkEtatTransportLocal::Attente;
    if (mReseau->Connect(adresse) != net::NkNetResult::NK_NET_OK) { Arreter(); mEtat = NkEtatTransportLocal::Erreur; return false; }
    return true;
}
void NkSongooTransportLocal::Arreter() {
    if (mInitialise) { mReseau->Shutdown(); mInitialise = false; }
    mMessages.clear();
    mEtat = NkEtatTransportLocal::Arrete;
}
bool NkSongooTransportLocal::AdresseLocale(char *sortie, uint32 capacite) const noexcept {
    if (!sortie || capacite < 16 || mEtat == NkEtatTransportLocal::Arrete) return false;
    sortie[0] = 0;
#if defined(NKENTSEU_PLATFORM_WINDOWS) || defined(NKENTSEU_PLATFORM_POSIX)
    char choix[16] = {}; int meilleur = -1;
    auto examiner = [&](const sockaddr_in *adresse, bool filaireOuWifi) {
        if (!adresse) return;
        const auto *octet = reinterpret_cast<const unsigned char *>(&adresse->sin_addr);
        if (octet[0] == 0 || octet[0] == 127 || (octet[0] == 169 && octet[1] == 254)) return;
        const bool privee = octet[0] == 10 || (octet[0] == 192 && octet[1] == 168)
            || (octet[0] == 172 && octet[1] >= 16 && octet[1] <= 31);
        const int priorite = (privee ? 2 : 0) + (filaireOuWifi ? 1 : 0);
        if (priorite <= meilleur) return;
        char candidat[16] = {};
        if (!::inet_ntop(AF_INET, &adresse->sin_addr, candidat, sizeof candidat)) return;
        std::memcpy(choix, candidat, sizeof choix); meilleur = priorite;
    };
#if defined(NKENTSEU_PLATFORM_WINDOWS)
    alignas(IP_ADAPTER_ADDRESSES) unsigned char tampon[65536] = {};
    ULONG taille = sizeof tampon;
    auto *liste = reinterpret_cast<IP_ADAPTER_ADDRESSES *>(tampon);
    const ULONG resultat = ::GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr, liste, &taille);
    if (resultat != NO_ERROR) return false;
    for (auto *a = liste; a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == 24) continue;
        for (auto *ip = a->FirstUnicastAddress; ip; ip = ip->Next)
            if (ip->Address.lpSockaddr && ip->Address.lpSockaddr->sa_family == AF_INET)
                examiner(reinterpret_cast<const sockaddr_in *>(ip->Address.lpSockaddr), a->IfType == 6 || a->IfType == 71);
    }
#else
    ifaddrs *liste = nullptr;
    if (::getifaddrs(&liste) != 0) return false;
    for (auto *a = liste; a; a = a->ifa_next) {
        if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || !(a->ifa_flags & IFF_UP) || (a->ifa_flags & IFF_LOOPBACK)) continue;
        examiner(reinterpret_cast<const sockaddr_in *>(a->ifa_addr), true);
    }
    ::freeifaddrs(liste);
#endif
    if (!choix[0]) return false;
    std::memcpy(sortie, choix, sizeof choix); return true;
#else
    return false;
#endif
}
bool NkSongooTransportLocal::Envoyer(const uint8 *message, uint32 taille) {
    if (mEtat != NkEtatTransportLocal::Connecte || mReseau->ConnectedPeerCount() != 1 || !message || (taille != NK_SONGOO_MESSAGE_COUP_TAILLE && taille != NK_SONGOO_CONFIRMATION_TAILLE)) return false;
    return mReseau->Broadcast(message, taille, net::NkNetChannel::NK_NET_CHANNEL_RELIABLE_ORDERED) == net::NkNetResult::NK_NET_OK;
}
int32 NkSongooTransportLocal::Recevoir(uint8 *sortie, uint32 capacite) {
    if (!sortie || capacite < NK_SONGOO_MESSAGE_COUP_TAILLE || mEtat != NkEtatTransportLocal::Connecte) return -1;
    NkVector<net::NkReceiveMsg> recus;
    mReseau->DrainAll(recus);
    for (const auto &message : recus) {
        if (mMessages.size() >= 64 || (message.size != NK_SONGOO_MESSAGE_COUP_TAILLE && message.size != NK_SONGOO_CONFIRMATION_TAILLE)
            || message.channel != net::NkNetChannel::NK_NET_CHANNEL_RELIABLE_ORDERED) {
            mEtat = NkEtatTransportLocal::Erreur; return -1;
        }
        Message element; element.taille = message.size;
        std::memcpy(element.donnees.data(), message.data, message.size);
        mMessages.push_back(element);
    }
    if (mMessages.empty()) return 0;
    const Message &element = mMessages.front();
    std::memcpy(sortie, element.donnees.data(), element.taille);
    const int32 taille = static_cast<int32>(element.taille);
    mMessages.pop_front();
    return taille;
}
}}}
