#include "Songoo/SongooProtocoleLocal.h"
#include <cstring>
#include <limits>

namespace nkentseu { namespace jeux { namespace songoo {
namespace {
uint32 LireNumero(const uint8 *p) noexcept {
    return (uint32(p[0]) << 24) | (uint32(p[1]) << 16) | (uint32(p[2]) << 8) | uint32(p[3]);
}
void EcrireNumero(uint8 *p, uint32 n) noexcept {
    p[0] = uint8(n >> 24); p[1] = uint8(n >> 16); p[2] = uint8(n >> 8); p[3] = uint8(n);
}
}
NkSongooProtocoleLocal::NkSongooProtocoleLocal(NkSongooJoueur joueurLocal) noexcept : mLocal(joueurLocal) {}
bool NkSongooProtocoleLocal::PreparerCoup(int32 trou, uint8 *message, int32 taille) const noexcept {
    if (!message || taille != NK_SONGOO_MESSAGE_COUP_TAILLE || mNumero == std::numeric_limits<uint32>::max()
        || mPartie.Trait() != mLocal || !mPartie.CoupLegal(trou)) return false;
    uint8 buffer[NK_SONGOO_MESSAGE_COUP_TAILLE] = {'S','L','A','N',1};
    EcrireNumero(buffer + 5, mNumero);
    buffer[9] = uint8(mLocal); buffer[10] = uint8(trou); buffer[11] = 0;
    if (!NkSongooEncoderEtat(mPartie, buffer + 12, NK_SONGOO_ETAT_TAILLE)) return false;
    std::memcpy(message, buffer, sizeof buffer);
    return true;
}
NkSongooReception NkSongooProtocoleLocal::AppliquerCoup(const uint8 *message, int32 taille, bool coupLocal) noexcept {
    if (!message || taille != NK_SONGOO_MESSAGE_COUP_TAILLE || std::memcmp(message, "SLAN", 4) != 0
        || message[4] != 1 || message[9] > 1 || message[10] >= NK_SONGOO_TROUS || message[11] != 0)
        return NkSongooReception::FormatInvalide;
    if (mNumero == std::numeric_limits<uint32>::max()) return NkSongooReception::NumeroEpuise;
    if (LireNumero(message + 5) != mNumero) return NkSongooReception::OrdreInvalide;
    const auto joueur = static_cast<NkSongooJoueur>(message[9]);
    if ((joueur == mLocal) != coupLocal || joueur != mPartie.Trait()) return NkSongooReception::MauvaisJoueur;
    uint8 etat[NK_SONGOO_ETAT_TAILLE];
    if (!NkSongooEncoderEtat(mPartie, etat, sizeof etat) || std::memcmp(etat, message + 12, sizeof etat) != 0)
        return NkSongooReception::EtatDifferent;
    if (!mPartie.CoupLegal(message[10])) return NkSongooReception::CoupIllegal;
    if (!mPartie.Jouer(message[10])) return NkSongooReception::CoupIllegal;
    ++mNumero;
    return NkSongooReception::Accepte;
}
}}}
