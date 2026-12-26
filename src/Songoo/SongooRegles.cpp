#include "Songoo/SongooRegles.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            namespace {
                // Parcours horaire : 0..6 sur la rangee du haut, puis 13..7 sur celle du bas.
                // Ordre fixe : il decide de tout le semis, donc il ne change jamais.
                const int32 kSuivant[NK_SONGOO_TROUS] = {1, 2, 3, 4, 5, 6, 13, 0, 7, 8, 9, 10, 11, 12};

                const int32 kInfiniIA = 1000000;

                int32 EvaluerIA(const NkSongooPartie &p, NkSongooJoueur camp) noexcept {
                    const NkSongooJoueur autre = camp == NkSongooJoueur::NK_J1
                        ? NkSongooJoueur::NK_J2 : NkSongooJoueur::NK_J1;
                    const int32 ecart = p.Gain(camp) - p.Gain(autre);
                    if (p.EstFinie()) {
                        return ecart > 0 ? 10000 + ecart : (ecart < 0 ? -10000 + ecart : 0);
                    }
                    int32 miens = 0, siens = 0;
                    for (int32 i = 0; i < 7; ++i) {
                        miens += p.Graines(camp == NkSongooJoueur::NK_J1 ? i : i + 7);
                        siens += p.Graines(camp == NkSongooJoueur::NK_J1 ? i + 7 : i);
                    }
                    return ecart * 10 + miens - siens;
                }

                int32 ChercherIA(const NkSongooPartie &p, int32 profondeur, int32 alpha,
                                  int32 beta, NkSongooJoueur camp) noexcept {
                    if (p.EstFinie() || profondeur <= 0) { return EvaluerIA(p, camp); }
                    const bool maximise = p.Trait() == camp;
                    const int32 debut = p.Trait() == NkSongooJoueur::NK_J1 ? 0 : 7;
                    int32 meilleur = maximise ? -kInfiniIA : kInfiniIA;
                    bool trouve = false;
                    for (int32 i = debut; i < debut + 7; ++i) {
                        if (!p.CoupLegal(i)) { continue; }
                        trouve = true;
                        NkSongooPartie copie = p;
                        copie.Jouer(i);
                        const int32 v = ChercherIA(copie, profondeur - 1, alpha, beta, camp);
                        if (maximise) {
                            if (v > meilleur) { meilleur = v; }
                            if (meilleur > alpha) { alpha = meilleur; }
                        } else {
                            if (v < meilleur) { meilleur = v; }
                            if (meilleur < beta) { beta = meilleur; }
                        }
                        if (alpha >= beta) { break; }
                    }
                    // Position artificielle sans coup : ne pas renvoyer une valeur infinie.
                    return trouve ? meilleur : EvaluerIA(p, camp);
                }

            }

            void NkSongooPartie::Initialiser() noexcept {
                for (int32 i = 0; i < NK_SONGOO_TROUS; ++i) { mTrous[i] = NK_SONGOO_GRAINES_DEPART; }
                mGain[0] = 0;
                mGain[1] = 0;
                mTrait   = NkSongooJoueur::NK_J1;
                mFinie   = false;
            }

            bool NkSongooPartie::Restaurer(const int32 trous[14], const int32 gains[2],
                                            NkSongooJoueur trait, bool finie) noexcept {
                if (!trous || !gains || (trait != NkSongooJoueur::NK_J1 && trait != NkSongooJoueur::NK_J2)) return false;
                if (gains[0] < 0 || gains[1] < 0 || gains[0] > 70 || gains[1] > 70) return false;
                int32 somme = gains[0] + gains[1], camps[2] = {0, 0};
                for (int32 i = 0; i < 14; ++i) {
                    if (trous[i] < 0 || trous[i] > 70) return false;
                    somme += trous[i];
                    camps[i / 7] += trous[i];
                }
                if (somme != 70) return false;
                if (finie && (camps[0] != 0 || camps[1] != 0)) return false;
                if (!finie && (camps[0] == 0 || camps[1] == 0 || gains[0] >= 37 || gains[1] >= 37)) return false;
                for (int32 i = 0; i < 14; ++i) mTrous[i] = trous[i];
                mGain[0] = gains[0]; mGain[1] = gains[1];
                mTrait = trait; mFinie = finie;
                return true;
            }

            int32 NkSongooPartie::Suivant(int32 idx) noexcept {
                return (idx >= 0 && idx < NK_SONGOO_TROUS) ? kSuivant[idx] : 0;
            }

            int32 NkSongooPartie::Precedent(int32 idx) noexcept {
                for (int32 i = 0; i < NK_SONGOO_TROUS; ++i) {
                    if (kSuivant[i] == idx) { return i; }
                }
                return 0;
            }

            int32 NkSongooPartie::SuivantSemis(int32 courant, int32 origine) noexcept {
                int32 n = Suivant(courant);
                if (n == origine) { n = Suivant(n); }
                return n;
            }

            int32 NkSongooPartie::TotalGraines() const noexcept {
                int32 t = mGain[0] + mGain[1];
                for (int32 i = 0; i < NK_SONGOO_TROUS; ++i) { t += mTrous[i]; }
                return t;
            }

            bool NkSongooPartie::CoupLegal(int32 idx) const noexcept {
                if (mFinie || idx < 0 || idx >= NK_SONGOO_TROUS) { return false; }
                if (CampDe(idx) != mTrait) { return false; }
                return mTrous[idx] > 0;
            }

            int32 NkSongooPartie::Ramasser(int32 idx) noexcept {
                if (idx < 0 || idx >= NK_SONGOO_TROUS) { return 0; }
                const int32 n = mTrous[idx];
                mTrous[idx] = 0;
                return n;
            }

            void NkSongooPartie::Deposer(int32 idx) noexcept {
                if (idx >= 0 && idx < NK_SONGOO_TROUS) { ++mTrous[idx]; }
            }

            void NkSongooPartie::Capturer(int32 dernier) noexcept {
                // On remonte a reculons depuis le dernier trou tant qu'il contient 2 ou 3
                // graines ET qu'il appartient a l'adversaire. Jamais dans son propre camp.
                int32 i = dernier;
                for (int32 garde = 0; garde < NK_SONGOO_TROUS; ++garde) {
                    const int32 n = Graines(i);
                    if (n != 2 && n != 3) { break; }
                    if (CampDe(i) == mTrait) { break; }
                    mGain[(int32)mTrait] += n;
                    mTrous[i] = 0;
                    i = Precedent(i);
                }
            }

            bool NkSongooPartie::CampVide(NkSongooJoueur camp) const noexcept {
                const int32 debut = (camp == NkSongooJoueur::NK_J1) ? 0 : 7;
                for (int32 i = debut; i < debut + 7; ++i) {
                    if (mTrous[i] > 0) { return false; }
                }
                return true;
            }

            void NkSongooPartie::RamasserRestes() noexcept {
                for (int32 i = 0; i < 7; ++i)  { mGain[0] += mTrous[i]; mTrous[i] = 0; }
                for (int32 i = 7; i < 14; ++i) { mGain[1] += mTrous[i]; mTrous[i] = 0; }
            }

            void NkSongooPartie::Conclure() noexcept {
                const bool fin = CampVide(NkSongooJoueur::NK_J1) || CampVide(NkSongooJoueur::NK_J2)
                              || mGain[0] >= NK_SONGOO_SEUIL_VICTOIRE
                              || mGain[1] >= NK_SONGOO_SEUIL_VICTOIRE;
                if (fin) {
                    RamasserRestes();
                    mFinie = true;
                    return;
                }
                mTrait = (mTrait == NkSongooJoueur::NK_J1) ? NkSongooJoueur::NK_J2 : NkSongooJoueur::NK_J1;
            }

            bool NkSongooPartie::Jouer(int32 idx) noexcept {
                if (!CoupLegal(idx)) { return false; }
                int32 restant = Ramasser(idx);
                int32 courant = idx;
                while (restant > 0) {
                    courant = SuivantSemis(courant, idx);
                    Deposer(courant);
                    --restant;
                }
                Capturer(courant);
                Conclure();
                return true;
            }

            int32 NkSongooPartie::CoupIA(NkSongooJoueur camp) const noexcept {
                const int32 debut = (camp == NkSongooJoueur::NK_J1) ? 0 : 7;
                for (int32 i = debut; i < debut + 7; ++i) {
                    if (mTrous[i] > 0) { return i; }
                }
                return -1;
            }

            int32 NkSongooPartie::CoupIAProfondeur(NkSongooJoueur camp, int32 niveau, uint32 graine) const noexcept {
                if (mFinie || camp != mTrait) { return -1; }
                if (niveau > 5) { niveau = 5; }
                // ---- Niveau 0 : DEBUTANT -------------------------------------------------
                // Aucune recherche : un coup legal tire au hasard. C'est le palier qui
                // accueille les dix premiers defis de l'aventure, pour qu'un joueur qui
                // decouvre le Songo'o puisse gagner ses premieres parties.
                if (niveau <= 0) {
                    int32 coups[7];
                    int32 nombre = 0;
                    const int32 debut0 = (camp == NkSongooJoueur::NK_J1) ? 0 : 7;
                    for (int32 i = debut0; i < debut0 + 7; ++i) {
                        if (CoupLegal(i)) { coups[nombre++] = i; }
                    }
                    if (!nombre) { return -1; }
                    if (!graine) { return coups[0]; }   // sans graine : choix deterministe
                    graine ^= graine << 13; graine ^= graine >> 17; graine ^= graine << 5;
                    return coups[graine % (uint32)nombre];
                }
                const int32 profondeur = niveau + 1;
                const int32 debut = camp == NkSongooJoueur::NK_J1 ? 0 : 7;
                int32 meilleurs[7];
                int32 nombre = 0, scoreMax = -kInfiniIA;
                for (int32 i = debut; i < debut + 7; ++i) {
                    if (!CoupLegal(i)) { continue; }
                    NkSongooPartie copie = *this;
                    copie.Jouer(i);
                    // Fenetre complete pour chaque racine : les egalites sont exactes.
                    const int32 score = ChercherIA(copie, profondeur - 1, -kInfiniIA, kInfiniIA, camp);
                    if (score > scoreMax) { scoreMax = score; nombre = 0; }
                    if (score == scoreMax) { meilleurs[nombre++] = i; }
                }
                if (!nombre) { return -1; }
                if (!graine || nombre == 1) { return meilleurs[0]; }
                graine ^= graine << 13; graine ^= graine >> 17; graine ^= graine << 5;
                return meilleurs[graine % (uint32)nombre];
            }

            NkSongooVerdict NkSongooPartie::Verdict() const noexcept {
                if (mGain[0] > mGain[1]) { return NkSongooVerdict::NK_VICTOIRE_J1; }
                if (mGain[1] > mGain[0]) { return NkSongooVerdict::NK_VICTOIRE_J2; }
                return NkSongooVerdict::NK_EGALITE;
            }

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
