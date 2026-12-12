
# L'équipe et les responsabilités

*Projet de décembre ANI-2053, classe AN2. Sujet AN2-J20 : « Le songo'o contre une machine qui calcule ».*
*Fichier arrêté le : ___ (semaine 1).*


## Les membres
| Membre | Nom | Matricule |
|---|---|---|
| A | A'TATSONE KENGNE BRAYAN | 25P922 |
| B | NGIATE KAMNANG INGRID | 25P933 |

Dépôt GitHub public de l'équipe : `github.com/mastermein/Le-songo-o`

## Les modules et leur responsable
| Module (dossier) | À quoi il sert | Responsable | Ce qu'il appelle dans le moteur |
|---|---|---|---|
| `regles/` | Les règles du jeu : plateau, trous, coups, prise, score, victoire, défaite, pas de temps fixe. **Rien de fenêtre, de son ni de réseau.** Contient aussi la machine de Monte-Carlo. | A | NkVector, NkString, NKTime (temps de réflexion) |
| `tests/` | Les tests sans fenêtre : le scénario de dix étapes, la sauvegarde relue, le tournoi de cent parties, et le script qui lance tout. | A | NkPrintf, le logger |
| Le fil de la machine | La machine réfléchit à part, sans figer l'image. | A | NKThreading |
| `ecran/` | Fenêtre, dessin du plateau, animation des graines, texte dans une police, menus. | B | NKWindow, NKEvent, NKCanvas, NKImage, NKFont |
| `son/` | Musique, bruitages, volume et coupure. | B | NKAudio |
| `reseau/` | Les deux joueurs qui se parlent (ou la partie à deux sur la même machine, selon `DECISIONS.md`). | B | NKNetwork, NKThreading |

## Notre façon de travailler
- Chacun travaille dans **sa propre branche** ; la fusion passe par la **relecture de l'autre**.
- Chacun pousse **au moins un commit utile par semaine** (au moins dix lignes), signé avec l'adresse de commit qu'il a déclarée sur le portail (`git config user.email`).
- On pousse **au plus tard le samedi soir**, jamais le dimanche à la dernière minute.
- Chacun écrit son journal de bord **lui-même** : ce qu'il a fait, ce qui a résisté, ce qu'il a mesuré, ce qu'il fait ensuite.
- Tout ce que nous n'avons pas fait nous-mêmes (code, image, son, texte, aide d'un outil) est déclaré dans `CREDITS.md`.
