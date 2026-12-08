# Fiche du jeu : [SONGO-OR]

**« Le songo'o contre une machine qui calcule ».**

**Équipe : A'TATSONE KENGNE BRAYAN && NGIATE KAMNANG INGRID.**


## Le joueur qui nous a appris la variante
Nous avons appris cette variante auprès de *NGIATE KAMNANG INGRID*, un ami qui joue y joue depuis quelques temps.

## But du jeu (en trois lignes)
Le songo'o est un jeu de semailles pour deux joueurs, joué sur un plateau creusé de trous qui contiennent des graines. À tour de rôle, chaque joueur prend les graines d'un de ses trous et les sème dans les trous suivants. Dans notre variante, le but est de capturer plus de graines que l'adversaire.

## Les règles de notre variante
- **Le plateau.** Il compte 02 lignes de 07 trous. Chaque joueur possède la ligne en face de lui.
- **Le départ.** Chaque trou contient 05 graines, soit 70 graines en tout.
- **Qui commence.** Le premier joueur est désigné ainsi aleatoirement.
- **Un tour.** Le joueur choisit un de **ses** trous qui contient au moins 01 graine. Il retire toutes les graines de ce trou et les sème **une par une** dans les trous suivants, dans le sens horaire. 
- **Un grand semis.** S'il y a assez de graines pour faire plus d'un tour, alors on saute le trou de départ.
- **La prise.** Après le dernier semis, si le joueur capture graines, prises dans son camps, Les graines capturées vont dans sa réserve de celui ci et sont retirées du jeu.
- **Cas particuliers.**
  - Si l'adversaire n'a plus de graines : on totalise le nombre de graines dans chaque camps et on le somme au nombre de graines gagnees de chaque membres . celui qui a le plus grand nombre de graines remporte la partie .
  - Si la partie tourne en rond : le jeu continue.

## Victoire, défaite, égalité
- **On gagne** quand notre total de graines depasse celui de l'adversaire a la fin de la partie ou lorsque notre total de graines est superieur a 35.
- **On perd** quand notre total de graines est inferieur a celui de l'adversaire a la fin de la partie .
- **Égalité** : oui possible.


## Le mode à deux joueurs
Notre choix est écrit dans `DECISIONS.md` (décision n° 1) : [réseau local, ou même machine].

## Ce que le jeu ajoute (notre sujet)
- **La machine à trois niveaux.** Elle choisit ses coups en jouant au hasard des milliers de fins de partie (recherche de Monte-Carlo). Les trois niveaux (facile, moyen, fort) ne diffèrent que par son **temps de réflexion**.
- **L'analyse affichée.** Pendant que la machine réfléchit, chaque case montre la chance de gagner que la machine y voit.
- **Une machine qui ne fige pas l'image.** Elle réfléchit dans un fil de travail à part et joue au bout du temps donné.
- **Les graines animées et sonores.** Chaque graine semée apparaît une à une, avec un bruit dans la case ; la prise est animée et entendue.
- **Le son.** Une musique et au moins cinq bruitages (par exemple : graine semée, prise, choix refusé, victoire, défaite) ; volume et coupure du son dans les réglages, enregistrés.
- **Le texte.** Scores, tour de qui, messages et menus dans une police déclarée dans `CREDITS.md`, accents compris.
- **La sauvegarde.** Une partie enregistrée qu'on reprend où elle en était, les réglages et les meilleurs scores (format décrit dans `FORMAT.md`).
- **La preuve que les niveaux sont différents.** Un tournoi de cent parties entre les machines, sans fenêtre, dont le résultat est écrit dans `MESURES.md`.

