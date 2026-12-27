#pragma once
#include "NKCore/NkTypes.h"
namespace nkentseu { namespace net { class NkSocket; } }
namespace nkentseu { namespace jeux { namespace songoo {
class NkSongooDecouverteLocale {
public:
    NkSongooDecouverteLocale();
    ~NkSongooDecouverteLocale();
    NkSongooDecouverteLocale(const NkSongooDecouverteLocale &) = delete;
    NkSongooDecouverteLocale &operator=(const NkSongooDecouverteLocale &) = delete;
    bool DemarrerRecherche();
    bool DemarrerAnnonce();
    bool Annoncer();
    int Recevoir(char *ipv4, uint32 capacite);
    void Arreter();
private:
    net::NkSocket *mSocket;
    bool mPlateforme = false, mRecherche = false;
};
}}}
