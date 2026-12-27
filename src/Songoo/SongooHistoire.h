#pragma once
// SongooHistoire.h - le recit du songo'o, en pages.

#include "NKCore/NkTypes.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            // Une page : le francais et l'anglais du meme passage.
            struct NkHistoirePage {
                const char *francais;
                const char *anglais;
            };

            extern const NkHistoirePage kHistoirePages[];
            extern const int32 kHistoireNbPages;

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
