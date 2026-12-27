#include "Songoo/SongooJeu.h"
#include "NKWindow/Core/NkEntry.h"
#include "NKWindow/NKMain.h"

NKENTSEU_DEFINE_APP_DATA(([]() {
    nkentseu::NkAppData d{};
    d.appName    = "Songo'o";
    d.appVersion = "1.0.0";
    return d;
})());

int nkmain(const nkentseu::NkEntryState &state) {
    return nkentseu::renderer::NkCanvasApp::Run<nkentseu::jeux::songoo::NkSongooJeu>(state);
}
