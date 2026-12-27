// SongooTuto.cpp - sept lecons, sept positions, sept coups attendus.
//
// Chaque lecon est une vraie position de jeu (les 70 graines sont toujours la, sauf la
// derniere qui montre volontairement une fin de partie) et un coup precis a jouer.
// NkTutoValider() compare l'etat obtenu a ce que la lecon annonce : le banc verifie les
// sept lecons a chaque compilation, donc une modification des regles qui casserait le
// didacticiel sera signalee immediatement.
#include "Songoo/SongooTuto.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            namespace {
                const int32 kFin = -1;

                const NkTutoLecon kLecons[] = {
                    // 1 ---------------------------------------------------------------
                    {
                        "Le plateau",
                        "Quatorze trous, deux camps de sept. Chacun commence avec cinq graines : "
                        "soixante-dix graines en tout, et elles ne disparaissent jamais.",
                        "",
                        "Vos trous sont la rangee du haut. Les cinq graines de chaque trou sont "
                        "la reserve ou vous puiserez pour semer.",
                        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5},
                        {0, 0}, NkSongooJoueur::NK_J1,
                        -1, {0, 0}, {kFin, kFin, kFin, kFin}, false
                    },
                    // 2 ---------------------------------------------------------------
                    {
                        "Le semis",
                        "Jouez le trou marque d'un cercle d'or : c'est le premier trou de "
                        "votre camp, en haut a gauche.",
                        "Vous venez de semer cinq graines, une par trou, dans le sens du "
                        "parcours. Votre trou est vide, les cinq suivants ont gagne une graine.",
                        "Un semis : on prend toutes les graines d'un trou et on en depose une "
                        "dans chacun des trous suivants, sans jamais s'arreter.",
                        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5},
                        {0, 0}, NkSongooJoueur::NK_J1,
                        0, {0, 0}, {0, kFin, kFin, kFin}, false
                    },
                    // 3 ---------------------------------------------------------------
                    {
                        "On saute le trou d'origine",
                        "Vos graines sont regroupees dans le trou 1, qui en contient quatorze. "
                        "Jouez-le : le parcours fait le tour complet du plateau.",
                        "La quatorzieme graine aurait du retomber dans le trou de depart : elle "
                        "le saute et atterrit dans le trou suivant.",
                        "Le trou d'origine est toujours saute. Il reste donc vide apres le semis, "
                        "meme quand on a fait le tour du plateau.",
                        {14, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 8, 8, 8},
                        {0, 0}, NkSongooJoueur::NK_J1,
                        0, {0, 0}, {0, kFin, kFin, kFin}, false
                    },
                    // 4 ---------------------------------------------------------------
                    {
                        "La capture",
                        "Votre dernier trou ne contient qu'une graine. Jouez-le : elle va "
                        "tomber dans le dernier trou adverse, qui en a deja deux.",
                        "Le trou adverse est passe a trois graines : deux ou trois graines chez "
                        "l'adversaire sont capturees. Elles sont a vous.",
                        "Apres un semis, si le dernier trou est dans le camp adverse et contient "
                        "deux ou trois graines, on les capture.",
                        {12, 5, 5, 5, 5, 5, 1, 5, 5, 5, 5, 5, 5, 2},
                        {0, 0}, NkSongooJoueur::NK_J1,
                        6, {3, 0}, {6, 13, kFin, kFin}, false
                    },
                    // 5 ---------------------------------------------------------------
                    {
                        "La chaine de capture",
                        "Votre dernier trou contient maintenant trois graines : le semis s'arrete "
                        "trois trous plus loin. Les trois trous adverses sont prets. Jouez-le.",
                        "Trois graines, puis trois, puis deux : sept graines d'un seul coup. La "
                        "prise remonte tant que la condition est remplie.",
                        "La capture ne s'arrete pas au premier trou : elle remonte le parcours a "
                        "reculons tant que les trous adverses contiennent deux ou trois graines.",
                        {18, 5, 5, 5, 5, 5, 3, 5, 5, 5, 5, 1, 2, 1},
                        {0, 0}, NkSongooJoueur::NK_J1,
                        6, {7, 0}, {6, 11, 12, 13}, false
                    },
                    // 6 ---------------------------------------------------------------
                    {
                        "Jamais dans son propre camp",
                        "Jouez votre cinquieme trou : la graine va tomber dans le trou suivant, "
                        "qui est encore chez vous et contient deja deux graines.",
                        "Le trou est bien passe a trois graines, mais vous n'avez rien capture.",
                        "On ne capture jamais dans son propre camp, meme avec deux ou trois "
                        "graines. Seuls les trous adverses rapportent.",
                        {12, 5, 5, 5, 1, 2, 5, 5, 5, 5, 5, 5, 5, 5},
                        {0, 0}, NkSongooJoueur::NK_J1,
                        4, {0, 0}, {4, kFin, kFin, kFin}, false
                    },
                    // 7 ---------------------------------------------------------------
                    {
                        "La fin de la partie",
                        "Vous avez trente-quatre graines, l'adversaire trente-trois. Il n'en "
                        "reste que trois sur le plateau. Jouez votre dernier trou.",
                        "Trente-sept graines : plus de la moitie du plateau. La partie s'arrete "
                        "immediatement, et vous gagnez.",
                        "La partie se termine des qu'un joueur atteint trente-sept graines, ou "
                        "qu'un camp se retrouve vide. Les graines restantes vont a leur camp.",
                        {0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 2},
                        {34, 33}, NkSongooJoueur::NK_J1,
                        6, {37, 33}, {kFin, kFin, kFin, kFin}, true
                    }
                };

                const int32 kNombre = (int32)(sizeof(kLecons) / sizeof(kLecons[0]));
            } // namespace anonyme

            int32 NkTutoNombre() noexcept { return kNombre; }

            const NkTutoLecon &NkTutoObtenir(int32 index) noexcept {
                if (index < 0) { index = 0; }
                if (index >= kNombre) { index = kNombre - 1; }
                return kLecons[index];
            }

            void NkTutoInstaller(NkSongooPartie &partie, int32 index) noexcept {
                const NkTutoLecon &l = NkTutoObtenir(index);
                // Initialiser() remet les gains a zero et la partie en cours : on pose ensuite
                // la position exacte de la lecon, graine par graine.
                partie.Initialiser();
                for (int32 i = 0; i < NK_SONGOO_TROUS; ++i) { partie.PoserGraines(i, l.graines[i]); }
                partie.PoserGain(NkSongooJoueur::NK_J1, l.gain[0]);
                partie.PoserGain(NkSongooJoueur::NK_J2, l.gain[1]);
                partie.PoserTrait(l.trait);
            }

            bool NkTutoValider(const NkTutoLecon &lecon, const NkSongooPartie &apres) noexcept {
                if (apres.Gain(NkSongooJoueur::NK_J1) != lecon.gainAttendu[0]) { return false; }
                if (apres.Gain(NkSongooJoueur::NK_J2) != lecon.gainAttendu[1]) { return false; }
                if (apres.EstFinie() != lecon.finAttendue) { return false; }
                for (int32 i = 0; i < 4; ++i) {
                    if (lecon.trousVides[i] == kFin) { break; }
                    // Un trou annonce vide doit l'etre encore, gain compris : la capture a
                    // vide le trou, elle ne l'a pas seulement reduit.
                    if (apres.Graines(lecon.trousVides[i]) != 0) { return false; }
                }
                return true;
            }

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
