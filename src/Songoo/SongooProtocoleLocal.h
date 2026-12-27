#pragma once
#include "Songoo/SongooEtat.h"

namespace nkentseu { namespace jeux { namespace songoo {

// Message de coup : signature, version, numero, joueur, trou et etat initial.
constexpr int32 NK_SONGOO_MESSAGE_COUP_TAILLE = 39;

enum class NkSongooReception {
    Accepte, FormatInvalide, OrdreInvalide, MauvaisJoueur,
    EtatDifferent, CoupIllegal, NumeroEpuise
};

class NkSongooProtocoleLocal {
public:
    explicit NkSongooProtocoleLocal(NkSongooJoueur joueurLocal) noexcept;
    bool PreparerCoup(int32 trou, uint8 *message, int32 taille) const noexcept;
    NkSongooReception AppliquerCoup(const uint8 *message, int32 taille, bool coupLocal) noexcept;
    const NkSongooPartie &Partie() const noexcept { return mPartie; }
    uint32 Numero() const noexcept { return mNumero; }
private:
    NkSongooPartie mPartie;
    NkSongooJoueur mLocal;
    uint32 mNumero = 0;
};

}}}
