# Décisions de l'équipe

*Une décision par semaine au moins : le problème, deux options, le choix, la raison.*

## Décision n° 1 : comment jouer à deux ?

**Le problème.** Le jeu se joue à deux. Faut-il que les deux joueurs soient sur deux ordinateurs, ou sur le même ?

**Option A : réseau local.** Une machine accueille la partie, l'autre la rejoint par son adresse. Il faut écrire le module `reseau/` avec NKNetwork et traiter les messages perdus.

**Option B : même machine.** Les deux joueurs se partagent l'écran et jouent à tour de rôle. Plus simple, mais il n'y a pas de module réseau, et on ne mesure pas de latence.

**Le choix.** Option A, le réseau local.

**La raison.** Le songo'o se joue au tour par tour : on n'envoie qu'un chiffre par coup (le numéro du trou), donc très peu de données, et un message perdu se rattrape facilement en renvoyant la liste des coups. Comme la logique de `regles/` ne tire rien au hasard, les deux machines rejouent les mêmes coups et gardent exactement la même partie.
*Plan de repli :* si le kit publié pour le projet ne contient pas NKNetwork, nous passerons à l'option B et nous réécrirons cette décision.

## Décision n° 2 : comment représenter le plateau dans le code ?

**Le problème.** Il faut représenter 2 lignes de 7 trous, et semer dans le bon sens, en bouclant à la fin.

**Option A : deux tableaux de 7 trous** (un par joueur). Proche du dessin, mais le semis doit passer d'un tableau à l'autre et gérer le retour au début.

**Option B : un seul tableau de 14 trous en cercle.** Les trous 0 à 6 sont au joueur 0, 7 à 13 au joueur 1. Semer, c'est avancer d'un trou avec `(trou + 1) % 14`.

**Le choix.** Option B.

**La raison.** Semer devient une simple boucle sur un cercle, et le grand semis (qui dépasse 14 graines) n'est qu'un cas de plus. Le tableau a une taille fixe : pas d'allocation, donc pas de fuite de mémoire, et pas besoin de bibliothèque standard. Le code de `regles/` n'inclut que ses propres fichiers.

## Décision n° 3 : comment ne pas perdre la partie si le jeu est fermé brutalement ?
*Rédigée le 27 décembre 2026 (semaine 4).*

**Le problème.** Si le jeu s'arrête pendant qu'il écrit la sauvegarde (coupure de courant, fenêtre fermée de force), le fichier peut rester à moitié écrit. Le joueur risque de perdre toute sa partie, ou de reprendre une partie fausse.

**Option A : un seul fichier, réécrit à chaque coup.** Simple, mais une panne au mauvais moment abîme le seul fichier : tout est perdu, et rien n'indique que le fichier est abîmé.

**Option B : deux emplacements écrits à tour de rôle, avec une somme de contrôle.** À chaque coup on écrit dans l'autre emplacement que la fois d'avant. Chaque fichier se termine par une somme de contrôle (CRC-32) : au chargement, on ignore tout fichier dont la somme ne correspond pas, et on prend le plus récent des deux qui sont valides.

**Le choix.** Option B.

**La raison.** Avec deux emplacements, une panne ne peut abîmer que celui qu'on était en train d'écrire : l'autre contient la partie d'avant, donc on perd au plus le dernier coup, ce qui est ce que demande le sujet. Le prix est faible : 34 octets par emplacement. La somme de contrôle évite de charger une partie fausse. Nous l'avons vérifié par un test qui simule l'arrêt à chacun des 35 points possibles de l'écriture, pour deux façons de mal finir (fichier coupé et fichier à moitié écrasé), sur 30 parties : on retrouve toujours soit la partie d'avant le dernier coup, soit celle d'après, jamais un mélange.


