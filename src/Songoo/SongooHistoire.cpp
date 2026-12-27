#include "Songoo/SongooHistoire.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            const NkHistoirePage kHistoirePages[] = {
                {
                    "Le songo'o était substitué aux l'affrontements polémiques, c'est-à-dire à la guerre.",
                    "Songo'o took the place of the polemical confrontation, that is to say, of war."
                },
                {
                    "Les clans qui voulaient entrer en guerre pouvaient se dire : « Parfois, la guerre nous risquons de perdre des vies humaines. »",
                    "Clans willing to go to war could say to one another: \"War may cost us human lives.\""
                },
                {
                    "« Alors, comme nous avons de grands différends, nous allons régler ce différend non par l'affrontement en main armée, mais en jouant au songo'o. »",
                    "\"So, since our dispute is great, we shall settle it not by armed confrontation, but by playing Songo'o.\""
                },
                {
                    "Le clan qui l'emportait était considérée comme ayant emporté une guerre.",
                    "The community that prevailed was held to have won a war."
                },
                {
                    "On donnait beaucoup de biens : des matériels et des biens comestibles. On allait même jusqu'à prendre des femmes et des enfants du camp adverse.",
                    "Great goods were given: materials and foodstuffs. Some went so far as to take women and children from the opposing camp."
                }
            };

            const int32 kHistoireNbPages =
                (int32)(sizeof(kHistoirePages) / sizeof(kHistoirePages[0]));

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
