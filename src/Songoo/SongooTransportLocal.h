#pragma once
#include "Songoo/SongooProtocoleLocal.h"
#include <atomic>
#include <deque>
#include <array>

namespace nkentseu { namespace net { class NkConnectionManager; } }
namespace nkentseu { namespace jeux { namespace songoo {

enum class NkEtatTransportLocal { Arrete, Attente, Connecte, Perdu, Erreur };

// Prototype de transport ; ne pas utiliser dans l'interface avant validation.
class NkSongooTransportLocal {
public:
    NkSongooTransportLocal();
    ~NkSongooTransportLocal();
    NkSongooTransportLocal(const NkSongooTransportLocal &) = delete;
    NkSongooTransportLocal &operator=(const NkSongooTransportLocal &) = delete;
    bool Heberger(uint16 port);
    bool Rejoindre(const char *ipv4, uint16 port);
    void Arreter();
    NkEtatTransportLocal Etat() const noexcept { return mEtat.load(); }
    bool Envoyer(const uint8 *message, uint32 taille);
    bool AdresseLocale(char *sortie, uint32 capacite) const noexcept;
    // Une seule reception par appel. -1 = erreur, 0 = rien, >0 = taille.
    int32 Recevoir(uint8 *sortie, uint32 capacite);
private:
    net::NkConnectionManager *mReseau;
    std::atomic<NkEtatTransportLocal> mEtat{NkEtatTransportLocal::Arrete};
    bool mInitialise = false;
    struct Message { std::array<uint8, NK_SONGOO_MESSAGE_COUP_TAILLE> donnees{}; uint32 taille = 0; };
    std::deque<Message> mMessages;
};
}}}
