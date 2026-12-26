#pragma once
#include "Songoo/SongooRegles.h"

namespace nkentseu {
namespace jeux {
namespace songoo {

struct NkSongooAnalyseCoup {
    int32 trou = -1;
    uint64 visites = 0;
    float64 score = 0;
};

class NkSongooMonteCarlo {
public:
    static const int32 NK_MAX_NOEUDS = 4096;
    static const int32 NK_MAX_SIMULATION = 1000;
    void Initialiser(const NkSongooPartie &partie, uint32 graine) noexcept;
    bool Iteration() noexcept;
    int32 MeilleurCoup() const noexcept;
    NkSongooAnalyseCoup Analyse(int32 trou) const noexcept;
    uint64 Simulations() const noexcept;
    uint64 SimulationsTronquees() const noexcept;
private:
    struct Noeud {
        int32 enfants[7];
        uint64 visites;
        float64 score;
    };
    void InitialiserNoeud(int32 index) noexcept;
    uint32 Hasard() noexcept;
    NkSongooPartie mRacine;
    NkSongooJoueur mCamp = NkSongooJoueur::NK_J1;
    Noeud mNoeuds[NK_MAX_NOEUDS];
    int32 mNombre = 0;
    uint32 mGraine = 1;
    uint64 mTronquees = 0;
};

}
}
}
