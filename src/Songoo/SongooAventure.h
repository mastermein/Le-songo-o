#pragma once
#include "NKCore/NkTypes.h"

namespace nkentseu { namespace jeux { namespace songoo {

// Progression sans dependance graphique ou fichier : testable hors moteur.
class NkSongooAventure {
public:
    static const int32 NB_NIVEAUX = 100;
    static const int32 TAILLE_SAUVE = 121; // 4 + 8 + 100 + 8 + NUL
    NkSongooAventure() noexcept { Effacer(); }
    void Effacer() noexcept;
    int32 Etoiles(int32 niveau) const noexcept;
    int32 DernierDebloque() const noexcept;
    int32 TotalEtoiles() const noexcept;
    static int32 NiveauIA(int32 niveau) noexcept;
    static int32 Note(float32 secondes, bool victoire) noexcept;
    bool EnregistrerVictoire(int32 niveau, float32 secondes) noexcept;
    // Deux emplacements sur disque portent chacun une generation et un checksum.
    void Encoder(char *out, uint32 generation) const noexcept;
    bool Decoder(const char *texte, uint32 &generation) noexcept;
private:
    uint8 mNotes[NB_NIVEAUX];
};

}}}
