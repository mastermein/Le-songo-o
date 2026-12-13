# Fiche du jeu : SONGO-OR

**« Le songo'o contre une machine qui calcule ».**

**Équipe : A'TATSONE KENGNE BRAYAN et NGIATE KAMNANG INGRID.**

## Le joueur qui nous a appris la variante
Nous avons appris cette variante auprès de **[NGIATE KAMNANG INGRID]** qui joue au songo'o depuis peu.

## But du jeu
Le songo'o est un jeu de semailles pour deux joueurs, joué sur un plateau creusé de trous qui contiennent des graines. À tour de rôle, chaque joueur prend les graines d'un de ses trous et les sème dans les trous suivants. Le but est de **capturer plus de graines que l'adversaire**.

## Les règles de notre variante
- **Le plateau.** Il compte 2 lignes de 7 trous. Chaque joueur possède la ligne en face de lui. Dans le jeu, les 14 trous sont numérotés de 0 à 13 dans le sens du semis (le sens horaire) : le joueur 1 possède les trous 0 à 6, le joueur 2 les trous 7 à 13.
- **Le départ.** Chaque trou contient 5 graines, soit 70 graines en tout.
- **Qui commence.** Le premier joueur est tiré au hasard.
- **Un tour.** Le joueur choisit un de **ses** trous qui contient au moins 1 graine. Il retire toutes les graines de ce trou et les sème **une par une** dans les trous suivants, dans le sens horaire.
- **Un grand semis.** S'il y a assez de graines pour faire plus d'un tour (14 graines ou plus), on saute le trou de départ.
- **La prise.** Après le dernier semis, si la dernière graine est tombée dans un trou de **l'adversaire** et que ce trou contient alors **2, 3 ou 4 graines**, le joueur les capture. Il regarde ensuite le trou précédent : s'il est aussi chez l'adversaire et contient 2, 3 ou 4 graines, il les capture aussi, et ainsi de suite. On s'arrête au premier trou qui ne convient pas, ou en quittant le camp de l'adversaire. Les graines capturées vont dans la **réserve** du joueur et quittent le plateau.
- **Le tour passe** à l'adversaire après chaque coup.

## Victoire, défaite, égalité
La partie s'arrête dans l'un de ces trois cas :
1. Un joueur a **plus de 35 graines** dans sa réserve : il gagne tout de suite.
2. Le joueur dont c'est le tour n'a **plus aucune graine** dans son camp : chacun ajoute à sa réserve les graines restées dans son camp ; celui qui a le plus grand total gagne.
3. **200 coups** ont été joués (pour qu'une partie ne tourne jamais en rond) : même calcul qu'au cas 2.

- **On gagne** quand notre total est supérieur à celui de l'adversaire.
- **On perd** quand notre total est inférieur à celui de l'adversaire.
- **Égalité** : possible (35 contre 35).

## Le mode à deux joueurs
Deux joueurs en **réseau local** : une machine accueille la partie, l'autre la rejoint par son adresse. Le choix et sa raison sont dans `DECISIONS.md` (décision n° 1). On peut aussi jouer **contre la machine**.

## Ce que le jeu ajoute (notre sujet)
- **La machine à trois niveaux.** Elle choisit ses coups en jouant au hasard des milliers de fins de partie (recherche de Monte-Carlo). Les trois niveaux (facile, moyen, fort) ne diffèrent que par son **temps de réflexion**.
- **L'analyse affichée.** Pendant que la machine réfléchit, chaque case montre la chance de gagner que la machine y voit.
- **Une machine qui ne fige pas l'image.** Elle réfléchit dans un fil de travail à part et joue au bout du temps donné.
- **Les graines animées et sonores.** Chaque graine semée apparaît une à une, avec un bruit dans la case ; la prise est animée et entendue.
- **Le son.** Une musique et au moins cinq bruitages (graine semée, prise, choix refusé, victoire, défaite) ; volume et coupure du son dans les réglages, enregistrés.
- **Le texte.** Scores, tour de qui, messages et menus dans une police déclarée dans `CREDITS.md`, accents compris.
- **La sauvegarde.** Une partie enregistrée qu'on reprend où elle en était, les réglages et les meilleurs scores (format décrit dans `FORMAT.md`).
- **La preuve que les niveaux sont différents.** Un tournoi de cent parties entre les machines, sans fenêtre, dont le résultat est écrit dans `MESURES.md`.
