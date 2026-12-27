#pragma once
#include "Songoo/SongooProtocoleLocal.h"

namespace nkentseu { namespace jeux { namespace songoo {
constexpr int32 NK_SONGOO_CONFIRMATION_TAILLE = 9;
class NkSongooSessionLocal {
public:
    explicit NkSongooSessionLocal(NkSongooJoueur local) noexcept : mProtocole(local) {}
    bool Preparer(int32 trou, uint8 *message, int32 taille) noexcept;
    bool Recevoir(const uint8 *message, int32 taille, uint8 *confirmation, int32 tailleConfirmation) noexcept;
    bool Confirmer(const uint8 *confirmation, int32 taille) noexcept;
    bool EnAttente() const noexcept { return mEnAttente; }
    const NkSongooPartie &Partie() const noexcept { return mProtocole.Partie(); }
    uint32 Numero() const noexcept { return mProtocole.Numero(); }
private:
    NkSongooProtocoleLocal mProtocole;
    uint8 mCoup[NK_SONGOO_MESSAGE_COUP_TAILLE] = {};
    bool mEnAttente = false;
};
}}}
