# Diriger les voix : ce qu'on a fait, ce qui marche, ce qui n'a pas marché

Écrit le 1er janvier 2027 par la session Solstice, à la demande de Vincent, pour la session de *Limbo* (le roman).

**À savoir avant de lire :**
- Notre expérience de vidIQ est **petite** : 7 enregistrements, des scènes de 20 à 30 secondes au plus. Rien sur la durée d'un chapitre.
- **Je n'entends pas.** Je mesure (durée, silences, hauteur, niveau), et c'est Vincent qui juge à l'oreille. Ce qui suit dit à chaque fois si c'est un fait, un avis de Vincent ou une supposition.
- Les voix qui sont dans le jeu aujourd'hui viennent de **Piper**, pas de vidIQ. vidIQ n'a servi qu'à des essais. *(Dépassé le soir même : Clarisse, Deborah et le docteur sont maintenant enregistrés en entier sur vidIQ, 1 140 répliques en deux langues, des prises de 90 répliques et trois minutes. Ça marche : voir `README.md`. Les prises longues gardent la même voix ; les repères de temps rendus par vidIQ sont bons à un dixième de seconde près, sauf pour les répliques d'un seul mot.)*

## 1. vidIQ : comment on s'y prend

### Le mode dialogue, toujours
`vidiq_voiceover_generate` a deux modes, et la différence compte beaucoup pour un roman :

| | prix (description de l'outil) | ce qu'on reçoit |
|---|---|---|
| `script` (une seule voix) | jusqu'à 28 crédits par tranche de 1000 caractères | un MP3 |
| `dialogue` (2 à 10 voix) | 1 crédit par tranche de 100 caractères, donc 10 pour 1000 | un seul MP3, **avec le début et la durée de chaque réplique** (`turns`) |

Nous n'avons utilisé que `dialogue`. Il demande au moins deux voix différentes ; dans un roman, le narrateur et un personnage suffisent.
Les débuts de répliques (`startSeconds`) permettent de découper le fichier sans rien chercher à l'oreille. Ils gardent un peu de silence autour des mots : on le rogne après.

### Les indications de jeu
Un mot anglais entre crochets, **juste avant les mots qu'il concerne**, même quand le texte est français. Voici la scène de la caisse, telle qu'envoyée :

```
Caissière  [warmly] Alors ? Il était comment, ce jeu ?
Clarisse   [confused] Quel jeu ?
Caissière  Solstice. L'épée, la sorcière des glaces, le Roi à sauver. Vous y avez passé onze heures, …
Deborah    [coldly] Je ne suis pas dans un jeu. J'ai un château.
Clarisse   [worried] Qui est Clarisse ?
Caissière  C'est vous, mademoiselle.
Clarisse   [firmly] Je m'appelle Clare.
Deborah    [softly] Deborah... [sad] Quelqu'un m'appelait comme ça. Je ne sais plus qui.
```

Et celle de la bande-annonce : `[calm]` puis `[softly]` pour l'homme, `[worried]` ou `[whispers]` pour Clare.

Nos règles :
- **Une indication par réplique**, deux seulement si l'émotion change au milieu (Deborah, ci-dessus).
- **Aucune** sur une phrase qui se suffit : « C'est vous, mademoiselle. »
- On indique **l'état de la personne** (inquiète, froide), pas un effet.
- On donne la scène entière en un seul appel, pour que les voix se répondent. Je suppose que ça aide ; on n'a pas comparé avec des répliques faites une par une.
- La ponctuation dirige aussi : des points de suspension pour hésiter, des phrases courtes pour les silences.
- Les crochets comptent dans le nombre de caractères payés.

### Les réglages
**Aucun.** L'outil de vidIQ ne montre ni stabilité, ni style, ni vitesse, ni graine. On dirige avec trois choses : le choix de la voix, les crochets, la ponctuation. Ceux qui passent directement par ElevenLabs ont d'autres réglages ; nous ne les avons jamais essayés.

### Combien de prises
**Une seule par version.** On n'a jamais refait une réplique avec la même voix. À la place, on a fait varier **la distribution** : deux couples de voix par langue pour la bande-annonce, deux Deborah en anglais. Vincent compare et choisit.
Pour estimer un grand texte, on compte 1,5 fois le prix, pour les reprises. C'est une marge, pas une mesure.

### Les voix retenues par Vincent
| | français | anglais |
|---|---|---|
| l'homme | Guillaume | Daniel |
| Clare / Clarisse | Victoria | Lily |
| Deborah (pas encore choisie) | Adina | Sarah ou Alice |

- Son avis sur les essais : « Les voix, elles sont réussies ». Entre les deux couples, il a d'abord hésité, puis tranché par langue.
- Dans les deux langues, la Clare choisie était celle qui disait `[worried]`, pas celle qui disait `[whispers]`. Attention : la voix changeait aussi, donc ça ne prouve rien sur l'indication.
- **Limite importante en français :** dans la liste, nous n'avons trouvé que **quatre voix vraiment françaises**, deux femmes (Victoria, Adina) et deux hommes (Guillaume, Nicolas). Les autres parlent français, mais viennent d'une autre langue. Vérifiez la liste, elle a pu changer.

### Avant d'enregistrer
1. `quoteOnly: true` : le prix exact, gratuit.
2. L'accord de Vincent sur ce prix.
3. Le même appel avec `maxCredits` égal au prix annoncé.
4. Une scène d'essai courte avant tout le reste. Jamais un chapitre entier d'abord.

## 2. Après l'enregistrement
- **Niveau :** `ffmpeg loudnorm=I=-18:TP=-2` sur chaque réplique ou chaque scène, sinon les voix n'ont pas la même force.
- **Silences :** on rogne le début et la fin, puis on remet le silence voulu (0,35 s entre deux répliques dans nos essais).
- **Une voix pensée, pas parlée :** [`inside.py`](inside.py) `ENTREE.wav SORTIE.mp3`. La voix est très proche, doublée tout bas de chaque côté, dans un nuage qui n'est pas une pièce et qui commence avant le mot. Vincent adore cet effet. Pour un roman, ça peut servir aux pensées, à petite dose.
- **Comparer :** on fait une petite vidéo avec un carton avant chaque version (« Essai A, Guillaume et Victoria »). C'est bien plus facile à juger que des fichiers séparés.

## 3. Piper, les voix du jeu
Gratuit, sur l'ordinateur, mais **pas d'indications de jeu** : voir [`make_voices.py`](make_voices.py). Ce qu'on en a appris :
- **Réglages :** `noise_scale .6`, `noise_w_scale .7`, et la vitesse par personne (0,80 pour quelqu'un de très lent, 1,18 pour quelqu'un de pressé). On monte aussi un peu la hauteur pour faire un enfant.
- **Prises :** de 4 à 16 par réplique. Un programme compare chaque prise avec les mêmes mots dits par la voix du Mac, et garde la plus proche. Au-delà d'un certain écart, la réplique reste muette plutôt que fausse.
- **Pour les lignes longues**, on fait chaque phrase à part, on garde la meilleure prise de chacune, et on met 0,42 s entre elles.
- **Distribution :** chacun a sa voix, choisie par l'âge et la hauteur. C'est ce qui fait vivre la ville, plus que le jeu.

## 4. Ce qui n'a pas marché
- **Les phrases de deux mots avec le modèle français de Piper :** il bégaie. Il a fallu les placer au début d'une longue phrase et couper à la pause.
- **« Shh » :** Piper épelle les lettres. On écrit « Shush ».
- **Un seul personnage qui parle dans une scène à deux :** Vincent a trouvé ça bizarre dans la bande-annonce, et on a donné une voix à Clare aussi.
- **La voix seule ne dit pas qui parle :** à l'image, il a fallu rapprocher le texte du visage. Dans un livre audio, gardez les « dit-il » quand deux voix se ressemblent.

## 5. Ce que je ferais pour *Limbo*
Des conseils, pas des résultats :
1. Prendre **une page avec deux personnages et le narrateur**, en mode `dialogue`.
2. En faire deux versions : l'une **sans aucune indication**, l'autre avec une indication par réplique. C'est la comparaison qui nous manque.
3. Laisser le **narrateur presque sans indications**. La description de l'outil donne le même conseil pour une narration simple.
4. Si une réplique sonne faux, changer d'abord **la ponctuation**, puis l'indication, puis la voix.
5. Vérifier qu'une voix reste la même d'un appel à l'autre sur un texte long. Nous ne l'avons pas testé.

## 6. Droits
Nous avons lu les conditions de vidIQ (https://vidiq.com/terms/, section 14) : on peut utiliser l'audio à des fins commerciales, sans mention obligatoire, mais **on reste responsable de dire que c'est de l'IA** là où la plateforme le demande. Un livre audio vendu n'y est pas nommé. Les plateformes de livres audio ont leurs propres règles sur les voix de synthèse : à lire avant de publier.
