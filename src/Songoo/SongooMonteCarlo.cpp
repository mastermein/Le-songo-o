#include "Songoo/SongooMonteCarlo.h"
#include "NKMath/NkLibm.h"

namespace nkentseu {
namespace jeux {
namespace songoo {

void NkSongooMonteCarlo::InitialiserNoeud(int32 index) noexcept {
    for (int32 &enfant : mNoeuds[index].enfants) enfant = -1;
    mNoeuds[index].visites = 0;
    mNoeuds[index].score = 0;
}

void NkSongooMonteCarlo::Initialiser(const NkSongooPartie &partie, uint32 graine) noexcept {
    mRacine = partie;
    mCamp = partie.Trait();
    mGraine = graine ? graine : 1;
    mNombre = 1;
    mTronquees = 0;
    InitialiserNoeud(0);
}

uint32 NkSongooMonteCarlo::Hasard() noexcept {
    mGraine ^= mGraine << 13;
    mGraine ^= mGraine >> 17;
    mGraine ^= mGraine << 5;
    return mGraine;
}

bool NkSongooMonteCarlo::Iteration() noexcept {
    if (mNombre == 0 || mRacine.EstFinie()) return false;
    NkSongooPartie position = mRacine;
    int32 chemin[NK_MAX_NOEUDS];
    int32 profondeur = 1, courant = 0;
    chemin[0] = 0;
    bool coupPossible = false;
    while (!position.EstFinie()) {
        int32 libres[7], nombre = 0;
        const int32 debut = position.Trait() == NkSongooJoueur::NK_J1 ? 0 : 7;
        for (int32 i = 0; i < 7; ++i)
            if (position.CoupLegal(debut + i) && mNoeuds[courant].enfants[i] == -1)
                libres[nombre++] = i;
        if (nombre && mNombre < NK_MAX_NOEUDS) {
            int32 index = libres[Hasard() % static_cast<uint32>(nombre)];
            int32 enfant = mNombre++;
            InitialiserNoeud(enfant);
            mNoeuds[courant].enfants[index] = enfant;
            position.Jouer(debut + index);
            chemin[profondeur++] = enfant;
            coupPossible = true;
            break;
        }
        int32 meilleur = -1;
        float64 scoreMax = -1e100;
        const bool maximise = position.Trait() == mCamp;
        for (int32 i = 0; i < 7; ++i) {
            int32 e = mNoeuds[courant].enfants[i];
            if (e < 0 || !position.CoupLegal(debut + i)) continue;
            const Noeud &fils = mNoeuds[e];
            float64 moyenne = fils.score / static_cast<float64>(fils.visites);
            if (!maximise) moyenne = 1.0 - moyenne;
            float64 bonus = 1.4142135623730951 * math::libm::Sqrt(
                math::libm::Log(static_cast<float64>(mNoeuds[courant].visites)) /
                static_cast<float64>(fils.visites));
            if (moyenne + bonus > scoreMax) { scoreMax = moyenne + bonus; meilleur = i; }
        }
        if (meilleur < 0) break;
        position.Jouer(debut + meilleur);
        courant = mNoeuds[courant].enfants[meilleur];
        chemin[profondeur++] = courant;
        coupPossible = true;
    }
    if (!coupPossible) return false;
    int32 tours = 0;
    while (!position.EstFinie() && tours < NK_MAX_SIMULATION) {
        int32 coups[7], nombre = 0;
        const int32 debut = position.Trait() == NkSongooJoueur::NK_J1 ? 0 : 7;
        for (int32 i = 0; i < 7; ++i) if (position.CoupLegal(debut + i)) coups[nombre++] = debut + i;
        if (!nombre) break;
        position.Jouer(coups[Hasard() % static_cast<uint32>(nombre)]);
        ++tours;
    }
    float64 score = 0.5;
    if (position.EstFinie()) {
        NkSongooVerdict v = position.Verdict();
        if (v != NkSongooVerdict::NK_EGALITE) {
            bool gagne = (v == NkSongooVerdict::NK_VICTOIRE_J1) == (mCamp == NkSongooJoueur::NK_J1);
            score = gagne ? 1.0 : 0.0;
        }
    } else ++mTronquees;
    for (int32 i = 0; i < profondeur; ++i) {
        ++mNoeuds[chemin[i]].visites;
        mNoeuds[chemin[i]].score += score;
    }
    return true;
}

int32 NkSongooMonteCarlo::MeilleurCoup() const noexcept {
    if (mNombre == 0 || mRacine.EstFinie()) return -1;
    const int32 debut = mCamp == NkSongooJoueur::NK_J1 ? 0 : 7;
    int32 meilleur = -1;
    uint64 visites = 0;
    for (int32 i = 0; i < 7; ++i) {
        if (!mRacine.CoupLegal(debut + i)) continue;
        int32 e = mNoeuds[0].enfants[i];
        uint64 n = e < 0 ? 0 : mNoeuds[e].visites;
        if (meilleur < 0 || n > visites) { meilleur = debut + i; visites = n; }
    }
    return meilleur;
}

NkSongooAnalyseCoup NkSongooMonteCarlo::Analyse(int32 trou) const noexcept {
    NkSongooAnalyseCoup a;
    if (mNombre == 0 || !mRacine.CoupLegal(trou)) return a;
    a.trou = trou;
    int32 e = mNoeuds[0].enfants[trou % 7];
    if (e >= 0) { a.visites = mNoeuds[e].visites; a.score = mNoeuds[e].score / static_cast<float64>(a.visites); }
    return a;
}

uint64 NkSongooMonteCarlo::Simulations() const noexcept { return mNombre ? mNoeuds[0].visites : 0; }
uint64 NkSongooMonteCarlo::SimulationsTronquees() const noexcept { return mTronquees; }

}
}
}
