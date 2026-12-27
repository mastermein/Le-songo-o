#include "Songoo/SongooSessionLocal.h"
#include <cstring>
namespace nkentseu { namespace jeux { namespace songoo {
bool NkSongooSessionLocal::Preparer(int32 trou, uint8 *message, int32 taille) noexcept {
    if (mEnAttente || !message || taille != NK_SONGOO_MESSAGE_COUP_TAILLE) return false;
    uint8 candidat[NK_SONGOO_MESSAGE_COUP_TAILLE];
    if (!mProtocole.PreparerCoup(trou, candidat, sizeof candidat)) return false;
    std::memcpy(mCoup, candidat, sizeof mCoup);
    std::memcpy(message, candidat, sizeof candidat);
    mEnAttente = true;
    return true;
}
bool NkSongooSessionLocal::Recevoir(const uint8 *message, int32 taille, uint8 *confirmation, int32 tailleConfirmation) noexcept {
    if (mEnAttente || !message || taille != NK_SONGOO_MESSAGE_COUP_TAILLE || !confirmation
        || tailleConfirmation != NK_SONGOO_CONFIRMATION_TAILLE) return false;
    uint8 ack[NK_SONGOO_CONFIRMATION_TAILLE] = {'S','A','C','K',1};
    std::memcpy(ack + 5, message + 5, 4);
    if (mProtocole.AppliquerCoup(message, taille, false) != NkSongooReception::Accepte) return false;
    std::memcpy(confirmation, ack, sizeof ack);
    return true;
}
bool NkSongooSessionLocal::Confirmer(const uint8 *confirmation, int32 taille) noexcept {
    if (!mEnAttente || !confirmation || taille != NK_SONGOO_CONFIRMATION_TAILLE
        || std::memcmp(confirmation, "SACK", 4) != 0 || confirmation[4] != 1
        || std::memcmp(confirmation + 5, mCoup + 5, 4) != 0) return false;
    if (mProtocole.AppliquerCoup(mCoup, sizeof mCoup, true) != NkSongooReception::Accepte) return false;
    mEnAttente = false;
    return true;
}
}}}
