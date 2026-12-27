// SongooJeu.cpp - Songo'o sur Nkentseu (NkCanvasApp + NKGui, contexte et backend propres).
#include "Songoo/SongooJeu.h"
#include "Songoo/SongooBanc.h"
#include "Songoo/SongooAssets.h"
#include "Songoo/SongooPolice.h"

#include <cstring>
#include "NKImage/Core/NkImage.h"
#include "NKPlatform/NkEnv.h"
/* #include "NKLogger/NkLog.h" */
#include "NKMath/NKMath.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
#include <android_native_app_glue.h>
#include <android/native_activity.h>
namespace nkentseu { extern android_app *nk_android_global_app; }
#endif

using namespace nkentseu::nkgui;
using namespace nkentseu::renderer;

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            // constantes
            namespace {
                const float32 kLogW = 1600.f;
                const float32 kLogH = 900.f;
                const float32 kAppuiLong = 0.35f;
                const float32 kVitesseMain = 700.f;

                const uint32 kTexPolice = 0x4E4B4654u;
                const uint32 kTexImage  = 0x4E4B4900u;

                const float32 kPolTaille[4] = {18.f, 26.f, 40.f, 72.f};

                enum Id : int32 {
                    B_NOUVELLE = 1, B_HISTOIRE, B_OPTIONS, B_CREDITS, B_MENU, B_REJOUER, B_MENU_FIN,
                    B_RETOUR, B_SONS, B_TAMBOUR, B_MODE_DUO, B_MODE_IA, B_PLEIN_ECRAN, B_QUITTER, B_IA_MOINS, B_IA_PLUS,
                    B_AVENTURE, B_PAGE_PRECEDENTE, B_PAGE_SUIVANTE, B_CARTE, B_ANNULER_TOUR, B_MUSIQUE, B_VOIX,
                    B_DEMANDER_RECOMMENCER, B_CONFIRMER_RECOMMENCER, B_GARDER_PARTIE,
                    B_ENTRAINEMENT, B_TUTO_PRECEDENT, B_TUTO_SUIVANT, B_TUTO_QUITTER,
                    B_LAN_MENU, B_LAN_CREER, B_LAN_JOINDRE, B_LAN_RETOUR, B_LAN_EFFACER, B_LAN_POINT, B_LAN_MANUEL,
                    B_LAN_PARTIE_0 = 300, B_LAN_PARTIE_1, B_LAN_PARTIE_2, B_LAN_PARTIE_3,
                    B_LAN_0 = 200, B_LAN_1, B_LAN_2, B_LAN_3, B_LAN_4, B_LAN_5, B_LAN_6, B_LAN_7, B_LAN_8, B_LAN_9
                };

                // Images d'interface : l'ordre doit suivre kUiNoms ci-dessous ET mUi[18] du .h.
                enum UiId : int32 {
                    U_BTN = 0, U_BTN_SURVOL, U_BTN_APPUI,                  // boutons generiques (texte dessine par le jeu)
                    U_PANEL_J1, U_PANEL_J1_ON, U_PANEL_J2, U_PANEL_J2_ON,
                    U_PLAQUE, U_FOND_PARTIE,
                    U_M_NOUVELLE, U_M_HISTOIRE, U_M_OPTIONS, U_M_CREDITS, U_M_QUITTER,   // boutons du menu = vos images
                    U_LOGO,                                                 // logo + sous-titre = votre image
                    U_B_MENU, U_B_OPTIONS, U_B_CREDITS,                     // boutons du bas de la partie = vos images
                    U_NB
                };
                static_assert(U_NB == 18, "mUi[18] de SongooJeu.h doit suivre UiId");
                const char *kUiNoms[U_NB] = {
                    "assets/ui_btn_normal.png", "assets/ui_btn_survol.png", "assets/ui_btn_appui.png",
                    "assets/ui_panel_j1.png", "assets/ui_panel_j1_on.png", "assets/ui_panel_j2.png", "assets/ui_panel_j2_on.png",
                    "assets/ui_plaque.png", "assets/ui_fond_partie.png",
                    "assets/ui_m_nouvelle.png", "assets/ui_m_histoire.png", "assets/ui_m_options.png",
                    "assets/ui_m_credits.png", "assets/ui_m_quitter.png",
                    "assets/ui_logo.png",
                    "assets/ui_b_menu.png", "assets/ui_b_options.png", "assets/ui_b_credits.png"
                };

                // Geometrie des images de boutons (voir tools/generer_ui.py) : marge transparente et capuchon, en pixels image.
                const float32 kBtnMarge = 20.f;
                const float32 kBtnCap   = 130.f;

#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
                const bool kAndroid = true;
#else
                const bool kAndroid = false;
#endif
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__) || defined(NKENTSEU_PLATFORM_IOS) || \
    defined(NKENTSEU_PLATFORM_HARMONYOS) || defined(NKENTSEU_ENABLE_EMSCRIPTEN)
                const bool kBureau = false;
#else
                const bool kBureau = true;
#endif

                // Le parchemin couvre tout l'ecran ; le texte se pose dedans.
                const char *kParcheminNom = "assets/parchemin_histoire.png";

                // Zone ecrite, en fraction du parchemin : le decor (masque, tambour, tissu)
                // occupe les bords, donc le texte reste dans la partie claire.
                const float32 kHisX0 = 0.265f, kHisX1 = 0.785f;
                const float32 kHisYHaut = 0.185f, kHisYBas = 0.800f;
                // Taille de la police d'ecriture, en pixels de l'ecran : elle suit la
                // fenetre, de sorte que le texte garde la meme presence a l'oeil et
                // tienne toujours dans la zone, du telephone a l'ecran 4K.
                const float32 kHisPoliceMin = 12.f, kHisPoliceMax = 44.f;
                const float32 kHisInterligne = 1.06f;

                struct CredLigne { const char *t; float32 taille; bool titre; uint8 r, g, b; };
                const CredLigne kCredits[] = {
                    {"SONGO'O", 3.0f, true, 255, 200, 40},
                    {"Jeu Traditionnel Camerounais", 1.2f, false, 210, 160, 60},
                    {"", 0.8f, false, 0, 0, 0},
                    {"", 0.8f, false, 140, 80, 20},
                    {"", 0.8f, false, 0, 0, 0},
                    {"AUTEUR & DÉVELOPPEUR", 1.1f, true, 255, 160, 30},
                    {"NGIATE KAMNANG INGRID", 1.3f, false, 255, 230, 150},
                    {"", 0.7f, false, 0, 0, 0},
                    {"ÉTUDIANT INGÉNIEUR", 1.0f, false, 200, 160, 80},
                    {"École Nationale Supérieure Polytechnique de Yaoundé", 0.9f, false, 200, 160, 80},
                    {"ENSPY", 1.1f, false, 255, 185, 40},
                    {"Filière : ARTS NUMÉRIQUE INGÉNIEUR", 1.0f, false, 200, 160, 80},
                    {"", 0.8f, false, 0, 0, 0},
                    {"", 0.8f, false, 140, 80, 20},
                    {"", 0.8f, false, 0, 0, 0},
                    {"REMERCIEMENTS", 1.2f, true, 255, 160, 30},
                    {"Ma chère famille", 1.0f, false, 230, 200, 130},
                    {"qui m'a toujours soutenue et encouragée", 0.9f, false, 180, 150, 100},
                    {"", 0.7f, false, 0, 0, 0},
                    {"Mes encadreurs à RIHEN", 1.0f, false, 230, 200, 130},
                    {"pour leur soutien permanent et leur soutien infaillible", 0.9f, false, 180, 150, 100},
                    {"", 0.7f, false, 0, 0, 0},
                    {"Ma petite amie", 1.0f, false, 230, 200, 130},
                    {"pour son soutien et son amour", 0.9f, false, 180, 150, 100},
                    {"", 0.7f, false, 0, 0, 0},
                    {"Département Génie Informatique – ENSPY", 0.9f, false, 180, 150, 100},
                    {"", 0.8f, false, 0, 0, 0},
                    {"", 0.8f, false, 140, 80, 20},
                    {"", 0.8f, false, 0, 0, 0},
                    {"DÉDICACE", 1.2f, true, 255, 160, 30},
                    {"À tous les bâtisseurs du numérique camerounais", 1.0f, false, 230, 200, 130},
                    {"et à la jeunesse africaine créatrice", 0.9f, false, 180, 150, 100},
                    {"", 0.8f, false, 0, 0, 0},
                    {"VIVE LA CULTURE CAMEROUNAISE", 1.1f, false, 255, 185, 40},
                    {"", 1.0f, false, 0, 0, 0},
                    {"", 0.8f, false, 140, 80, 20},
                    {"", 1.0f, false, 0, 0, 0},
                    {"© 2026 RIHEN UNIVERS", 0.85f, false, 140, 110, 60},
                    {"Tous droits réservés", 0.8f, false, 120, 90, 50},
                    {"", 2.0f, false, 0, 0, 0},
                };
                const int32 kNbCredits = (int32)(sizeof(kCredits) / sizeof(kCredits[0]));
                const float32 kCredBase = 22.f;

                float32 Abs(float32 v) { return v < 0.f ? -v : v; }
                float32 Borne01(float32 v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
                bool Egal(const char *a, const char *b) {
                    if (!a || !b) { return false; }
                    while (*a && *b) { if (*a != *b) { return false; } ++a; ++b; }
                    return *a == *b;
                }
                int32 EntierTexte(int32 v, char *buf, int32 cap) {
                    if (cap < 2) { return 0; }
                    if (v < 0) { v = 0; }
                    char tmp[16]; int32 n = 0;
                    do { tmp[n++] = (char)('0' + (v % 10)); v /= 10; } while (v > 0 && n < 15);
                    int32 k = 0;
                    while (n > 0 && k < cap - 1) { buf[k++] = tmp[--n]; }
                    buf[k] = 0;
                    return k;
                }
                void Assembler(char *dst, int32 cap, const char *a, const char *b) {
                    int32 k = 0;
                    while (a && *a && k < cap - 1) { dst[k++] = *a++; }
                    while (b && *b && k < cap - 1) { dst[k++] = *b++; }
                    dst[k] = 0;
                }
                void Copier(char *dst, int32 cap, const char *src) { Assembler(dst, cap, src, nullptr); }

                // 
                // AFFICHAGE PLEIN ECRAN
                // Ces deux fonctions dessinent dans les pixels REELS du framebuffer
                // (0,0,W,H), et non dans le repere logique 1600x900. Elles garantissent
                // qu'aucun pixel du clearColor brun ne reste visible, sur n'importe
                // quelle resolution, ratio ou plateforme (bureau, telephone, web).
                // 
                void FondPleinEcran(NkGuiDrawList &dl, uint32 id, int32 tw, int32 th,
                                    float32 W, float32 H) {
                    if (id == 0 || tw <= 0 || th <= 0 || W <= 0.f || H <= 0.f) { return; }
                    const float32 ta = (float32)tw / (float32)th;   // ratio de la texture
                    const float32 ra = W / H;                        // ratio de l'ecran
                    float32 u0 = 0.f, u1 = 1.f, v0 = 0.f, v1 = 1.f;
                    if (ta > ra) { const float32 vis = ra / ta; u0 = (1.f - vis) * 0.5f; u1 = 1.f - u0; }
                    else         { const float32 vis = ta / ra; v0 = (1.f - vis) * 0.5f; v1 = 1.f - v0; }
                    dl.AddImage(id, {0.f, 0.f, W, H}, {u0, v0}, {u1, v1}, {255, 255, 255, 255});
                }

                // Repli pendant le chargement : aucune texture n'est encore disponible.
                // Decor kente plein ecran au lieu d'une plage brune unie.
                void FondPleinEcranDefaut(NkGuiDrawList &dl, float32 W, float32 H) {
                    if (W <= 0.f || H <= 0.f) { return; }
                    dl.AddRectFilled({0.f, 0.f, W, H},
                                     {theme::fondMotif.r, theme::fondMotif.g, theme::fondMotif.b, 255});
                    const float32 bande = H / 12.f;
                    for (int32 k = 0; k < 12; k += 2) {
                        dl.AddRectFilled({0.f, (float32)k * bande, W, bande},
                                         {theme::fond.r, theme::fond.g, theme::fond.b, 255});
                    }
                    const NkCoul cols[3] = {theme::terreCuite, theme::orChaud, theme::vertForet};
                    const float32 seg = W / 14.f, ep = H * 0.012f + 1.f;
                    for (int32 k = 0; k < 14; ++k) {
                        const NkCoul &c = cols[k % 3];
                        dl.AddRectFilled({(float32)k * seg, 0.f,   seg + 1.f, ep}, {c.r, c.g, c.b, 255});
                        dl.AddRectFilled({(float32)k * seg, H - ep, seg + 1.f, ep}, {c.r, c.g, c.b, 255});
                    }
                }

                void RapportBanc(const char *ligne, bool ok) {
                    if (ok) { /* logger.Infof("[banc] OK  %s", ligne);  */}
                    else    { /* logger.Warnf("[banc] KO  %s", ligne); */ }
                }
            } // namespace anonyme

            // coquille
            NkSongooJeu::NkSongooJeu() {
                NkCanvasAppConfig &cfg = Config();
                cfg.title     = "Songo'o";
                cfg.width     = 1280;
                cfg.height    = 720;
                cfg.centered  = true;
                cfg.resizable = true;
                // Simple securite : le fond est dessine en plein ecran des la
                // premiere frame, ce brun ne doit donc jamais apparaitre.
                cfg.clearColor = NkColor2D{12, 10, 8, 255};
                cfg.backend = NkGraphicsApi::NK_GFX_API_OPENGL;
            }

            bool NkSongooJeu::OnInit() {
                /* logger.Infof("[DIAG] OnInit: debut"); */

                if (kBureau) {
                    // (18/11/2026) Sous NK_FENETRE_CACHEE=1 (essais, captures), pas de plein ecran : sous
                    // Win32, SetFullscreen pose WS_VISIBLE et MONTRAIT la fenetre cachee, plein ecran, sur
                    // l'ecran de l'utilisateur. Sans la variable : rien ne change.
                    const char *cachee = env::GetEnvVar("NK_FENETRE_CACHEE");
                    if (cachee == nullptr || cachee[0] != '1') {
                        Window().SetFullscreen(true);
                        mPleinEcran = true;
                    }
                } else if (kAndroid) {
                    Window().SetHideSystemUI(true);
                    // (18/11/2026) PAYSAGE A L'EXECUTION : le manifeste dit landscape, mais la fenetre
                    // Android applique a sa creation l'orientation de sa configuration (AUTO, donc
                    // FULL_SENSOR) et l'ecrase : sur l'emulateur, le plateau sortait en portrait, texte coupe.
                    Window().SetScreenOrientation(NkScreenOrientation::NK_SCREEN_ORIENTATION_LANDSCAPE);
                }

                const math::NkVec2u size = Target().GetSize();
                const int32 w = (size.x > 0) ? (int32)size.x : 1280;
                const int32 h = (size.y > 0) ? (int32)size.y : 720;
                /* logger.Infof("[DIAG] OnInit: Target().GetSize() = %ux%u -> w=%d h=%d",
                             (unsigned)size.x, (unsigned)size.y, w, h); */

                if (!mGuiContext.Init(w, h)) {
                    /* logger.Error("[songoo] initialisation de NkGuiContext ECHOUEE"); */
                    return false;
                }
                mGuiContext.viewW = w;
                mGuiContext.viewH = h;
                nkgui::SetCurrentContext(&mGuiContext);

                if (!mGuiBackend.Init(Target().GetRenderer())) {
                    /* logger.Error("[songoo] initialisation de NkGuiCanvasBackend ECHOUEE"); */
                    return false;
                }
                mGuiPret = true;

                NkLayoutInfo info;
                info.width = (uint32)w;
                info.height = (uint32)h;
                info.density = 1.f;
                OnLayout(info);

                if (!mPolicesPretes) {
                    /* logger.Error("[songoo] les polices n'ont pas pu etre chargees"); */
                    return false;
                }
                mGuiContext.font = &mPol[1];

                // Le logo doit etre charge avant le premier dessin de l'introduction.
                const uint8 *logo = nullptr; usize tailleLogo = 0;
                if (NkSongooAssetTrouver("assets/logo_rihen_intro.png", logo, tailleLogo))
                    ChargerImage("assets/logo_rihen_intro.png", kTexImage + 59u, mLogoRihen);
                mTempsIntro = 0.f; mIntroSautee = false;
                mChargementEtape = 0;
                mChargementFini  = false;

                /* logger.Infof("[DIAG] OnInit: fin OK (assets pas encore charges)"); */
                return true;
            }

            void NkSongooJeu::FixerPleinEcran(bool actif) {
                Window().SetFullscreen(actif);
                mPleinEcran = actif;
            }

            void NkSongooJeu::OnUpdate(float32 deltaTime) {
                mLastDelta = deltaTime;
                // Le temps de jeu inclut la reflexion et les animations, pas les menus ni la pause OS.
                if (mEcran == NkEcran::NK_PARTIE && !mAppEnPause && deltaTime > 0.f) {
                    mDureePartie += deltaTime;
                }
                OnTick(deltaTime);
            }

            void NkSongooJeu::OnRender(NkRenderWindow &target) {
                const math::NkVec2u size = target.GetSize();
                mGuiContext.BeginFrame(mLastDelta);
                OnDraw(mGuiContext.dl);
                mGuiContext.EndFrame();
                mGuiBackend.Submit(mGuiContext.dl, size.x, size.y);
                mGuiBackend.Submit(mGuiContext.dlOverlay, size.x, size.y);
            }

            NkOptional<int> NkSongooJeu::OnCommandLine(const NkVector<NkString> &args) {
                for (usize i = 0; i < args.Size(); ++i) {
                    if (Egal(args[i].CStr(), "--lan-host")) { mLanDemande = 1; }
                    if (Egal(args[i].CStr(), "--lan-join") && i + 1 < args.Size()) {
                        mLanDemande = 2; Copier(mLanAdresse, 64, args[++i].CStr());
                    }
                    if (Egal(args[i].CStr(), "--selftest")) {
                        const int32 echecs = NkSongooBancLancer(&RapportBanc);
                        //logger.Infof("[songoo] banc : %d echec(s)", (int)echecs);
                        NkOptional<int> res;
                        res = echecs;
                        return res;
                    }
                }
                return NkOptional<int>();
            }

            bool NkSongooJeu::OnGuiInit() {
                mPartie.Initialiser();
                ChargerProgression();
                MessageTour();
                mHistoireAuto = PremierLancement();
                AllerA(mHistoireAuto ? NkEcran::NK_HISTOIRE : NkEcran::NK_MENU);
                return true;
            }

            void NkSongooJeu::ChargerEtape() {
                if (mChargementEtape < 16) {
                    const int32 i = mChargementEtape;
                    char nombre[8]; EntierTexte(i, nombre, 8);
                    char nom[64]; Assembler(nom, 64, "assets/trou", nombre);
                    char nom2[64]; Assembler(nom2, 64, nom, ".png");
                    ChargerImage(nom2, kTexImage + (uint32)i, mTrou[i]);
                    ++mChargementEtape;
                    return;
                }
                if (mChargementEtape == 16) {
                    ChargerImage("assets/Background.png", kTexImage + 16u, mFondPlateau);
                    ++mChargementEtape;
                    return;
                }
                if (mChargementEtape == 17) {
                    ChargerImage("assets/hand.png", kTexImage + 17u, mMain);
                    ++mChargementEtape;
                    return;
                }
                if (mChargementEtape == 18) {
                    ChargerImage("assets/Songo'oIcon.png", kTexImage + 18u, mFondMenu);
                    ++mChargementEtape;
                    return;
                }
                if (mChargementEtape == 19) {
                    ChargerImage(kParcheminNom, kTexImage + 20u, mParchemin);
                    ++mChargementEtape;
                    return;
                }
                if (mChargementEtape < 20 + U_NB) {
                    const int32 i = mChargementEtape - 20;
                    ChargerImage(kUiNoms[i], kTexImage + 40u + (uint32)i, mUi[i]);
                    ++mChargementEtape;
                    return;
                }
                if (mChargementEtape == 20 + U_NB) {
                    // Optionnelle : pas d'erreur si l'image personnalisée n'est pas encore fournie.
                    const uint8 *image = nullptr; usize taille = 0;
                    if (NkSongooAssetTrouver("assets/ui_m_aventure.png", image, taille)) {
                        ChargerImage("assets/ui_m_aventure.png", kTexImage + 58u, mImageAventure);
                    }
                    /* logger.Infof("[songoo] chargement audio..."); */
                    InitAudio();
                    /* logger.Infof("[songoo] audio charge"); */
                    ++mChargementEtape;
                    return;
                }
                if (mChargementEtape == 21 + U_NB) {
                    OnGuiInit();
                    mChargementEtape = -1;
                    mChargementFini  = true;
                    /* logger.Infof("[songoo] chargement termine, pret a jouer"); */
                    return;
                }
            }

            void NkSongooJeu::OnShutdown() {
                mCalculIA.ArreterEtAttendre();
                mDecouverteLocale.reset();
                if (mTransportLocal) mTransportLocal->Arreter();
                mTransportLocal.reset(); mSessionLocal.reset();
                if (mAudioPret) {
                    audio::AudioEngine::Instance().Shutdown();
                    audio::AudioSample *tous[] = {&mSonDepot, &mSonRamasse, &mSonTambour,
                        &mSonClic, &mSonSelection, &mSonCapture, &mSonErreur, &mSonAnnuler,
                        &mSonEtoile, &mSonVictoire, &mSonDefaite, &mMusiqueMenu, &mMusiquePartie, &mMusiqueCredits};
                    for (usize i = 0; i < sizeof(tous)/sizeof(tous[0]); ++i) {
                        if (tous[i]->IsValid()) { audio::AudioLoader::Free(*tous[i]); }
                    }
                    mAudioPret = false;
                }
                NkCanvasApp::OnShutdown();
            }

            void NkSongooJeu::OnPause() {
                if (mAppEnPause) return;
                mAppEnPause = true;
                if (mCalculLance) mCalculPerime = true;
                if (mAudioPret) audio::AudioEngine::Instance().PauseAll();
            }
            void NkSongooJeu::OnResume() {
                if (!mAppEnPause) return;
                mAppEnPause = false;
                if (mAudioPret) audio::AudioEngine::Instance().ResumeAll();
            }

            //  ressources
            void NkSongooJeu::ChargerPolices(float32 echelle) {
                // La taille des polices suit la fenetre, comme le plateau et les
                // boutons. Bornee pour rester lisible sur un tout petit ecran et
                // ne pas produire un atlas geant sur un ecran 4K / 8K.
                const float32 k = (echelle < 0.45f) ? 0.45f : ((echelle > 2.5f) ? 2.5f : echelle);
                mPolicesPretes = false;
                bool toutesOk = true;
                for (int32 i = 0; i < 4; ++i) {
                    const float32 taille = kPolTaille[i] * k;
                    if (!mPol[i].LoadEmbedded(NkEmbeddedFontId::Inter, taille)) {
                        /* logger.Warnf("[songoo] police %d Inter echouee, fallback DroidSans", (int)i); */
                        if (!mPol[i].LoadEmbedded(NkEmbeddedFontId::DroidSans, taille)) {
                            /* logger.Errorf("[songoo] police %d : AUCUN fallback disponible", (int)i); */
                            toutesOk = false;
                            continue;
                        }
                    }
                    mPol[i].texId = kTexPolice + (uint32)i;
                    if (mPol[i].Valid()) {
                        if (mGuiPret) {
                            mGuiBackend.UploadFontGray8(mPol[i].TexId(), mPol[i].pixels, mPol[i].atlasW, mPol[i].atlasH);
                        }
                    } else {
                        /* logger.Errorf("[songoo] police %d : Valid()==false", (int)i); */
                        toutesOk = false;
                    }
                }
                mPolicesPretes = toutesOk;
                mEchPolices = k;
            }

            bool NkSongooJeu::ChargerImage(const char *nom, uint32 texId, Tex &sortie) {
                NkImage img;
                const uint8 *d = nullptr; usize t = 0;
                if (!NkSongooAssetTrouver(nom, d, t)) {
                    /* logger.Errorf("[songoo] asset introuvable : %s", nom); */
                    return false;
                }
                if (!img.LoadFromMemory(d, t, 4)) {
                    /* logger.Errorf("[songoo] echec LoadFromMemory : %s", nom); */
                    return false;
                }
                if (img.Width() <= 0 || img.Height() <= 0 || !img.Pixels()) {
                    /* logger.Errorf("[songoo] image invalide : %s", nom); */
                    return false;
                }
                const int32 w = img.Width(), h = img.Height();
                mRgba.Resize((usize)w * (usize)h * 4u);
                for (int32 y = 0; y < h; ++y) {
                    const uint8 *src = img.RowPtr(y);
                    uint8 *dst = mRgba.Data() + (usize)y * (usize)w * 4u;
                    for (int32 x = 0; x < w * 4; ++x) { dst[x] = src[x]; }
                }
                if (!mGuiBackend.UploadImageRGBA(texId, mRgba.Data(), w, h)) {
                    /* logger.Errorf("[songoo] UploadImageRGBA echoue : %s", nom); */
                    return false;
                }
                sortie.id = texId; sortie.w = w; sortie.h = h;
                return true;
            }

            bool NkSongooJeu::ChargerSon(const char *nom, audio::AudioSample &sample) {
                const uint8 *d = nullptr; usize t = 0;
                if (!NkSongooAssetTrouver(nom, d, t)) {
                    /* logger.Warnf("[songoo] son absent : %s", nom); */
                    return false;
                }
                sample = audio::AudioLoader::LoadFromMemory(d, t);
                if (!sample.IsValid()) {
                    /* logger.Warnf("[songoo] son illisible : %s", nom); */
                    return false;
                }
                return true;
            }

            bool NkSongooJeu::ChargerSonOptionnel(const char *nom, audio::AudioSample &sample, const char *repli) {
                const uint8 *donnees = nullptr; usize taille = 0;
                if (NkSongooAssetTrouver(nom, donnees, taille) && ChargerSon(nom, sample)) return true;
                if (repli && NkSongooAssetTrouver(repli, donnees, taille)) return ChargerSon(repli, sample);
                return false;
            }

            void NkSongooJeu::InitAudio() {
                audio::AudioEngine &e = audio::AudioEngine::Instance();
                mAudioPret = e.Initialize(audio::AudioEngineConfig{});
                if (!mAudioPret) { /* logger.Warn("[songoo] audio indisponible"); */ return; }
                // (18/11/2026) Essais sans son : NK_SONGOO_MUET=1 garde tout le chemin audio (moteur,
                // chargement, lecture) et ne coupe que le volume general. Sans la variable : rien ne change.
                {
                    const char *muet = env::GetEnvVar("NK_SONGOO_MUET");
                    if (muet != nullptr && muet[0] == '1') { e.SetMasterVolume(0.f); }
                }

                ChargerSonOptionnel("audio/deposer_graine.wav", mSonDepot, "audio/deposit.mp3");
                ChargerSonOptionnel("audio/ramasser_graines.wav", mSonRamasse, "audio/pickup.mp3");
                ChargerSonOptionnel("audio/changement_tour_tambour.wav", mSonTambour, "audio/tambour.mp3");
                ChargerSonOptionnel("audio/clic_bouton.wav", mSonClic);
                ChargerSonOptionnel("audio/selection_trou.wav", mSonSelection);
                ChargerSonOptionnel("audio/capture.wav", mSonCapture);
                ChargerSonOptionnel("audio/coup_impossible.wav", mSonErreur);
                ChargerSonOptionnel("audio/annuler_coup.wav", mSonAnnuler);
                ChargerSonOptionnel("audio/etoile.wav", mSonEtoile);
                ChargerSonOptionnel("audio/victoire.wav", mSonVictoire);
                ChargerSonOptionnel("audio/defaite.wav", mSonDefaite);
                ChargerSonOptionnel("audio/ambiance_menu_aventure_boucle.wav", mMusiqueMenu);
                ChargerSonOptionnel("audio/ambiance_partie_boucle.wav", mMusiquePartie);
                // WAV prefere pour les versions du moteur dont le MP3 est incomplet.
                ChargerSonOptionnel("audio/credit.wav", mMusiqueCredits, "audio/credit.mp3");
            }

            void NkSongooJeu::JouerSon(const audio::AudioSample &s, bool actif, const char *bus) {
                if (!mAudioPret || mAppEnPause || !actif || !s.IsValid()) { return; }
                audio::VoiceParams vp;
                vp.bus = bus;
                vp.volume = mOpt.volSons / 100.f;
                audio::AudioEngine::Instance().Play(const_cast<audio::AudioSample &>(s), vp);
            }

            void NkSongooJeu::MajAudio(float32 dt) {
                if (!mAudioPret || mAppEnPause) return;
                audio::AudioEngine &e = audio::AudioEngine::Instance();
                if (mEcran == NkEcran::NK_FIN) {
                    if (mAttenteResultat > 0.f) mAttenteResultat -= dt;
                    if (mEtoilesSonRestantes > 0) {
                        mAttenteEtoile -= dt;
                        if (mAttenteEtoile <= 0.f) {
                            JouerSon(mSonEtoile, mOpt.sons, "SFX");
                            --mEtoilesSonRestantes; mAttenteEtoile = 0.25f;
                        }
                    }
                } else { mAttenteResultat=0.f; mEtoilesSonRestantes=0; }
                int32 cible=0;
                if (mOpt.musique && !(mEcran == NkEcran::NK_FIN && mAttenteResultat > 0.f)) {
                    const bool partie = mEcran == NkEcran::NK_PARTIE
                        || ((mEcran == NkEcran::NK_OPTIONS || mEcran == NkEcran::NK_CONFIRM_RECOMMENCER)
                            && mEcranPrec == NkEcran::NK_PARTIE);
                    cible = (mEcran == NkEcran::NK_CREDITS && mMusiqueCredits.IsValid()) ? 3 : (partie ? 2 : 1);
                    if ((cible==1 && !mMusiqueMenu.IsValid()) || (cible==2 && !mMusiquePartie.IsValid())) cible=0;
                }
                if (cible != mMusiqueActuelle || (cible && !e.IsPlaying(mHMusique))) {
                    if (mMusiqueActuelle && mHMusique.IsValid()) e.Stop(mHMusique, 0.4f);
                    mHMusique = audio::AudioHandle{}; mMusiqueActuelle=0; mVolumeMusiqueActuel=0.f;
                    if (cible && mEssaiMusique <= 0.f) {
                        audio::VoiceParams p; p.bus="Music"; p.looping=true; p.volume=0.f; p.priority=200;
                        mHMusique=e.Play(cible==1 ? mMusiqueMenu : (cible==2 ? mMusiquePartie : mMusiqueCredits), p);
                        if (mHMusique.IsValid()) mMusiqueActuelle=cible;
                        else mEssaiMusique=2.f; // evite une tentative et des allocations a chaque image
                    }
                }
                if (mEssaiMusique > 0.f) mEssaiMusique -= dt;
                if (mMusiqueActuelle && mHMusique.IsValid()) {
                    const float32 cibleVolume = mOpt.volMusique / 100.f;
                    const float32 k = dt*4.f < 1.f ? dt*4.f : 1.f;
                    mVolumeMusiqueActuel += (cibleVolume-mVolumeMusiqueActuel)*k;
                    e.SetVolume(mHMusique, mVolumeMusiqueActuel);
                }
            }

            void NkSongooJeu::OnLayout(const NkLayoutInfo &info) {
                mLarg = (float32)info.width;  mHaut = (float32)info.height;
                if (mLarg < 1.f || mHaut < 1.f) { mLarg = kLogW; mHaut = kLogH; }
                mSafeG = info.safeArea.left; 
                mSafeD = info.safeArea.right;
                mSafeH = info.safeArea.top;  
                mSafeB = info.safeArea.bottom;
                float32 zw = mLarg - mSafeG - mSafeD, zh = mHaut - mSafeH - mSafeB;
                float32 zx = mSafeG, zy = mSafeH;
                if (zw < 100.f || zh < 100.f) { zw = mLarg; zh = mHaut; zx = 0.f; zy = 0.f; }
                const float32 ex = zw / kLogW, ey = zh / kLogH;
                mEchX = ex;
                mEchY = ey;
                mEch  = mEchX < mEchY ? mEchX : mEchY;
                mDecX = zx;
                mDecY = zy;
                mGuiContext.viewW = (int32)mLarg;
                mGuiContext.viewH = (int32)mHaut;
                if (mGuiPret) {
                    const float32 cible   = (mEch < 0.45f) ? 0.45f : ((mEch > 2.5f) ? 2.5f : mEch);
                    const float32 courant = mEchPolices > 0.0001f ? mEchPolices : 1.f;
                    if (!mPolicesPretes || cible / courant > 1.12f || cible / courant < 0.89f) {
                        ChargerPolices(cible);
                    }
                }
            }

            void NkSongooJeu::VersEcran(float32 lx, float32 ly, float32 &px, float32 &py) const {
                px = mDecX + lx * mEchX; py = mDecY + ly * mEchY;
            }
            void NkSongooJeu::VersLogique(float32 px, float32 py, float32 &lx, float32 &ly) const {
                const float32 ex = mEchX > 0.0001f ? mEchX : 1.f;
                const float32 ey = mEchY > 0.0001f ? mEchY : 1.f;
                lx = (px - mDecX) / ex; ly = (py - mDecY) / ey;
            }

            NkSongooJeu::Rc NkSongooJeu::RectTrou(int32 idx) {
                const float32 DX = 130.f, DY = 262.5f, w = 168.f, h = 188.f, gap = 98.f, pas = w + 30.f;
                const int32 id = idx + 1;
                if (id <= 7) {
                    const float32 x = (id == 1) ? (DX + 0.f * w - 10.f) : (DX + (float32)(id - 1) * pas);
                    return Rc{x, DY, w, h};
                }
                const float32 x = (id == 8) ? (DX - 10.f) : (DX + (float32)(id - 8) * pas);
                return Rc{x, DY + h + gap, w, h};
            }

            int32 NkSongooJeu::TrouEn(float32 lx, float32 ly) const {
                for (int32 i = 0; i < NK_SONGOO_TROUS; ++i) {
                    const Rc r = RectTrou(i);
                    if (lx >= r.x - 15.f && lx < r.x + r.w + 15.f && ly >= r.y && ly < r.y + r.h) { return i; }
                }
                return -1;
            }

            //  jeu
            void NkSongooJeu::Message(const char *texte, bool alerte) {
                Copier(mMsg, 64, texte);
                mMsgAlerte = alerte;
            }

            void NkSongooJeu::MessageTour() {
                if (mLanActif) {
                    if (mLanErreur) Message("Reseau interrompu : retournez au menu", true);
                    else if (!mLanConnecte) Message("Reseau : attente de connexion...");
                    else if (mSessionLocal && mSessionLocal->EnAttente()) Message("Confirmation du coup en attente...");
                    else Message(mPartie.Trait() == mLanJoueur ? "Reseau : a vous de jouer" : "Reseau : tour adverse");
                    return;
                }
                const bool solo = mAventureActive || mOpt.mode == NkModeJeu::NK_CONTRE_IA;
                if (solo) {
                    Message(mPartie.Trait() == NkSongooJoueur::NK_J1 ? "À vous de jouer" : "Tour de l'IA");
                } else {
                    Message(mPartie.Trait() == NkSongooJoueur::NK_J1 ? "Joueur 1 : à vous" : "Joueur 2 : à vous");
                }
            }

            void NkSongooJeu::NouvellePartie() {
                if (mCalculLance) mCalculPerime = true;
                mPartie.Initialiser();
                mSemis = Semis();
                mPeutAnnuler = false;
                mDureePartie = 0.f;
                mNoteCourante = 0;
                mAttenteResultat = 0.f; mEtoilesSonRestantes = 0;
                if (mAventureActive) { mGraineIA = 0x51A7u + (uint32)mNiveauAventure * 7919u; }
                MessageTour();
                AllerA(NkEcran::NK_PARTIE);
            }

            void NkSongooJeu::AnnulerTour() {
                if (mLanActif || !mPeutAnnuler || !mCoupHumain || mSemis.actif
                    || mEcran != NkEcran::NK_PARTIE || mPartie.EstFinie()) { return; }
                mPartie = mAvantTour;
                mSemis = Semis();
                mPeutAnnuler = false;
                mCoupHumain  = false;
                JouerSon(mSonAnnuler, mOpt.sons, "SFX");
                Message("Tour annulé : rejouez votre coup");
            }

            void NkSongooJeu::AllerA(NkEcran e) {
                if (mEcran == NkEcran::NK_RESEAU && e != NkEcran::NK_RESEAU) {
                    mDecouverteLocale.reset(); mLanRechercheActive = false;
                }
                if (mLanActif && e == NkEcran::NK_MENU) {
                    mDecouverteLocale.reset();
                    if (mTransportLocal) mTransportLocal->Arreter();
                    mTransportLocal.reset(); mSessionLocal.reset();
                    mLanActif = false; mLanConnecte = false; mLanErreur = false;
                }
                if (mCalculLance && e != NkEcran::NK_PARTIE) mCalculPerime = true;
                if (e == NkEcran::NK_HISTOIRE) { mHisPage = 0; mHisT = 0.f; }
                if (e == NkEcran::NK_CREDITS)  { mCredY = 0.f; }
                mEcran = e;
            }

            // Espace et Echap avancent d'une page. Sur la derniere page ils sortent de
            // l'histoire et l'on arrive au menu : il n'y a pas de retour en arriere.
            void NkSongooJeu::PageSuivanteHistoire() {
                if (mHisPage + 1 < kHistoireNbPages) { ++mHisPage; mHisT = 0.f; return; }
                QuitterHistoire();
            }

            void NkSongooJeu::QuitterHistoire() {
                mHisPage = 0;
                mHisT = 0.f;
                AllerA(NkEcran::NK_MENU);
            }

            // La police du recit est stockee compressee dans le binaire. On la
            // decompresse au premier affichage de l'histoire, on construit son atlas,
            // puis on le televerse comme les autres polices. Rien n'est ecrit sur le
            // disque : cela marche aussi sur le web et sur telephone.
            bool NkSongooJeu::ChargerPoliceHistoire(float32 taillePx) {
                if (taillePx <= 0.f) { return false; }
                if (mPolHistoire.Valid() && mHisTaillePolice > taillePx * 0.93f &&
                    mHisTaillePolice < taillePx * 1.08f) {
                    return true;
                }
                uint32 taille = 0;
                uint8 *ttf = NkFontEmbedded::DecompressData(donnees::kPoliceHistoire, &taille);
                if (!ttf || taille == 0) { return false; }
                mPolHistoire.atlas.Clear();
                mPolHistoire.face = nullptr;
                mPolHistoire.pixels = nullptr;
                NkFontConfig cfg;
                cfg.glyphRanges = NkFontAtlas::GetGlyphRangesDefault();
                mPolHistoire.face = mPolHistoire.atlas.AddFontFromMemory(ttf, taille, taillePx, &cfg);
                NkFontEmbedded::FreeDecompressedData(ttf);
                if (!mPolHistoire.face) { return false; }
                if (!mPolHistoire.atlas.Build()) { return false; }
                int32 bpp = 0;
                mPolHistoire.atlas.GetTexDataAsAlpha8(&mPolHistoire.pixels, &mPolHistoire.atlasW,
                                                      &mPolHistoire.atlasH, &bpp);
                mPolHistoire.texId = kTexPolice + 4u;
                mHisTaillePolice = taillePx;
                if (mGuiPret && mPolHistoire.pixels) {
                    mGuiBackend.UploadFontGray8(mPolHistoire.TexId(), mPolHistoire.pixels,
                                                mPolHistoire.atlasW, mPolHistoire.atlasH);
                }
                return mPolHistoire.pixels != nullptr;
            }

            void NkSongooJeu::TenterCoup(int32 idx) {
                // - Didacticiel : un seul coup est attendu, celui de la lecon --
                if (mEcran == NkEcran::NK_ENTRAINEMENT) {
                    if (mSemis.actif || mPartie.EstFinie() || mTutoReussi) { return; }
                    const NkTutoLecon &l = NkTutoObtenir(mTutoLecon);
                    if (l.trouAJouer < 0) {
                        // Lecon de lecture : cliquer le plateau ne doit pas rester muet,
                        // sinon l'ecran donne l'impression d'etre bloque.
                        if (idx >= 0) { Message("Cette étape se lit : appuyez sur Suivant.", true); }
                        return;
                    }
                    if (idx != l.trouAJouer) {
                        JouerSon(mSonErreur, mOpt.sons, "SFX");
                        if (idx >= 0) { Message("Suivez le cercle d'or.", true); }
                        return;
                    }
                    JouerSon(mSonSelection, mOpt.sons, "SFX");
                    LancerSemis(idx, 0.25f, true);
                    return;
                }
                if (mEcran != NkEcran::NK_PARTIE || mSemis.actif || mPartie.EstFinie()) { return; }
                if (mLanActif) {
                    if (mLanErreur || !mLanConnecte || !mSessionLocal || mSessionLocal->EnAttente() || mPartie.Trait() != mLanJoueur) return;
                    if (!mPartie.CoupLegal(idx)) { Message("Coup impossible", true); return; }
                    uint8 message[NK_SONGOO_MESSAGE_COUP_TAILLE];
                    if (!mSessionLocal->Preparer(idx, message, sizeof message) || !mTransportLocal->Envoyer(message, sizeof message)) {
                        EchecReseau("Envoi impossible : partie interrompue"); return;
                    }
                    mLanTrouEnAttente = idx; mLanAttente = 0.f; MessageTour(); return;
                }
                if ((mAventureActive || mOpt.mode == NkModeJeu::NK_CONTRE_IA) && mPartie.Trait() == NkSongooJoueur::NK_J2) { return; }
                if (NkSongooPartie::CampDe(idx) != mPartie.Trait()) { JouerSon(mSonErreur,mOpt.sons,"SFX"); Message("Ce n'est pas votre camp !", true); return; }
                if (mPartie.Graines(idx) == 0) { JouerSon(mSonErreur,mOpt.sons,"SFX"); Message("Ce trou est vide !", true); return; }
                JouerSon(mSonSelection, mOpt.sons, "SFX");
                LancerSemis(idx, 0.3f, true);
            }

            void NkSongooJeu::LancerSemis(int32 idx, float32 pauseInitiale, bool coupHumain) {
                // Instantane pris AVANT Ramasser : annuler restaure exactement la position d'avant le coup.
                mAvantTour = mPartie;
                mCoupHumain = coupHumain;
                mPeutAnnuler = false;          // un nouveau coup commence : plus rien a annuler
                const int32 n = mPartie.Ramasser(idx);
                if (n <= 0) { return; }
                const Rc r = RectTrou(idx);
                mSemis = Semis();
                mSemis.actif = true; mSemis.phase = 0;
                mSemis.origine = idx; mSemis.courant = idx; mSemis.restant = n;
                mSemis.mx = r.x + r.w * 0.5f; mSemis.my = r.y + r.h * 0.5f;
                mSemis.pause = pauseInitiale;
                JouerSon(mSonRamasse, mOpt.sons, "SFX");
                Message("Semis en cours...");
            }

            void NkSongooJeu::MajSemis(float32 dt) {
                if (!mSemis.actif) { return; }
                if (mSemis.phase == 0) {
                    mSemis.pause -= dt;
                    if (mSemis.pause > 0.f) { return; }
                    if (mSemis.restant == 0) { TerminerSemis(); return; }
                    mSemis.courant = NkSongooPartie::SuivantSemis(mSemis.courant, mSemis.origine);
                    const Rc c = RectTrou(mSemis.courant);
                    mSemis.sx = mSemis.mx; mSemis.sy = mSemis.my;
                    mSemis.cx = c.x + c.w * 0.5f; mSemis.cy = c.y + c.h * 0.5f;
                    mSemis.t = 0.f;
                    mSemis.duree = (Abs(mSemis.cx - mSemis.sx) + Abs(mSemis.cy - mSemis.sy)) / kVitesseMain;
                    if (mSemis.duree < 0.05f) { mSemis.duree = 0.05f; }
                    mSemis.phase = 1;
                    return;
                }
                mSemis.t += dt;
                const float32 u = mSemis.t / mSemis.duree;
                if (u >= 1.f) {
                    mSemis.mx = mSemis.cx; mSemis.my = mSemis.cy;
                    JouerSon(mSonDepot, mOpt.sons, "SFX");
                    mPartie.Deposer(mSemis.courant);
                    --mSemis.restant;
                    mSemis.phase = 0; mSemis.pause = 0.12f;
                } else {
                    mSemis.mx = mSemis.sx + (mSemis.cx - mSemis.sx) * u;
                    mSemis.my = mSemis.sy + (mSemis.cy - mSemis.sy) * u;
                }
            }

            void NkSongooJeu::TerminerSemis() {
                mSemis.actif = false;
                const int32 gainAvant = mPartie.Gain(mPartie.Trait());
                mPartie.Capturer(mSemis.courant);
                const bool capture = mPartie.Gain(mPartie.Trait()) > gainAvant;
                if (capture) JouerSon(mSonCapture, mOpt.sons, "SFX");
                mPartie.Conclure();
                // Annuler n'est possible que si c'est le joueur qui vient de jouer,
                // et seulement tant que le coup suivant n'a pas commence.
                mPeutAnnuler = !mLanActif && mCoupHumain && !mPartie.EstFinie();
                if (mLanActif && mSessionLocal) {
                    uint8 a[NK_SONGOO_ETAT_TAILLE], b[NK_SONGOO_ETAT_TAILLE];
                    if (!NkSongooEncoderEtat(mPartie, a, sizeof a) || !NkSongooEncoderEtat(mSessionLocal->Partie(), b, sizeof b)
                        || std::memcmp(a, b, sizeof a) != 0) { EchecReseau("Desynchronisation : partie interrompue"); return; }
                }
                // Le didacticiel intercepte AVANT le traitement de fin : la derniere lecon
                // se termine justement sur une victoire, et ne doit pas ouvrir l'ecran de fin.
                if (mTutoActif) { TutoApresCoup(); return; }
                if (mPartie.EstFinie()) {
                    if (mAventureActive) {
                        const bool gagne = mPartie.Verdict() == NkSongooVerdict::NK_VICTOIRE_J1;
                        mNoteCourante = NkSongooAventure::Note(mDureePartie, gagne);
                        if (gagne) {
                            const bool modifiee = mAventure.EnregistrerVictoire(mNiveauAventure, mDureePartie);
                            if (modifiee || !mSauvegardeOK) { SauverProgression(); }
                        }
                    }
                    const NkSongooVerdict verdict = mPartie.Verdict();
                    const bool solo = mAventureActive || mOpt.mode == NkModeJeu::NK_CONTRE_IA;
                    if (verdict != NkSongooVerdict::NK_EGALITE) {
                        const bool defaite = solo && verdict == NkSongooVerdict::NK_VICTOIRE_J2;
                        audio::AudioSample &themeFin = defaite ? mSonDefaite : mSonVictoire;
                        if (mOpt.sons && themeFin.IsValid()) { JouerSon(themeFin, true, "SFX"); mAttenteResultat=3.7f; }
                    }
                    if (mAventureActive && mNoteCourante > 0) {
                        mEtoilesSonRestantes=mNoteCourante;
                        mAttenteEtoile=(mAttenteResultat > 0.f) ? 3.7f : 0.3f;
                    }
                    if (mEcran == NkEcran::NK_PARTIE) { mEcran = NkEcran::NK_FIN; }
                    else if (mEcranPrec == NkEcran::NK_PARTIE) { mEcranPrec = NkEcran::NK_FIN; }
                    return;
                }
                MessageTour();
                JouerSon(mSonTambour, mOpt.sons && mOpt.tambour, "SFX");
            }

            void NkSongooJeu::EchecReseau(const char *message) {
                mLanErreur = true; mLanConnecte = false; mDecouverteLocale.reset();
                Message(message, true);
            }

            void NkSongooJeu::MajDecouverte(float32 dt) {
                if (!mDecouverteLocale) return;
                if (mEcran == NkEcran::NK_RESEAU && mLanRechercheActive) {
                    for (int n = 0; n < 8; ++n) {
                        char adresse[16] = {}; const int resultat = mDecouverteLocale->Recevoir(adresse, sizeof adresse);
                        if (resultat < 0) { mLanRechercheActive = false; Copier(mLanStatut, 96, "Recherche interrompue ; saisie manuelle possible."); break; }
                        if (resultat == 0) break;
                        int place = -1;
                        for (int i = 0; i < 4; ++i) if (std::strcmp(mLanParties[i], adresse) == 0) { place = i; break; }
                        if (place < 0) for (int i = 0; i < 4; ++i) if (!mLanParties[i][0] || mTemps - mLanVues[i] >= 5.f) { place = i; break; }
                        if (place >= 0) { Copier(mLanParties[place], 16, adresse); mLanVues[place] = mTemps; }
                    }
                } else if (mLanActif && !mLanConnecte && !mLanErreur && mLanJoueur == NkSongooJoueur::NK_J1) {
                    mLanAnnonceTemps += dt;
                    if (mLanAnnonceTemps >= 1.f) { mLanAnnonceTemps = 0.f; (void)mDecouverteLocale->Annoncer(); }
                }
            }

            void NkSongooJeu::MajReseau(float32 dt) {
                if (mLanErreur || !mTransportLocal || !mSessionLocal) return;
                const auto etat = mTransportLocal->Etat();
                if (etat == NkEtatTransportLocal::Perdu || etat == NkEtatTransportLocal::Erreur) {
                    EchecReseau("Connexion perdue : partie interrompue"); return;
                }
                if (etat != NkEtatTransportLocal::Connecte) {
                    mLanAttente += dt;
                    if (mLanAttente > 300.f) EchecReseau("Connexion expiree : retournez au menu");
                    return;
                }
                if (!mLanConnecte) { mLanConnecte = true; mLanAttente = 0.f; mDecouverteLocale.reset(); MessageTour(); }
                if (mSessionLocal->EnAttente()) {
                    mLanAttente += dt;
                    if (mLanAttente > 180.f) { EchecReseau("Confirmation expiree : partie interrompue"); return; }
                }
                if (mSemis.actif || mEcran != NkEcran::NK_PARTIE) return;
                uint8 message[NK_SONGOO_MESSAGE_COUP_TAILLE];
                const int32 taille = mTransportLocal->Recevoir(message, sizeof message);
                if (taille < 0) { EchecReseau("Message reseau invalide"); return; }
                if (!taille) return;
                if (taille == NK_SONGOO_CONFIRMATION_TAILLE) {
                    if (mLanTrouEnAttente < 0 || !mSessionLocal->Confirmer(message, taille)) {
                        EchecReseau("Confirmation invalide"); return;
                    }
                    const int32 trou = mLanTrouEnAttente; mLanTrouEnAttente = -1; mLanAttente = 0.f;
                    LancerSemis(trou, 0.3f, true); return;
                }
                uint8 local[NK_SONGOO_ETAT_TAILLE], attendu[NK_SONGOO_ETAT_TAILLE], ack[NK_SONGOO_CONFIRMATION_TAILLE];
                if (!NkSongooEncoderEtat(mPartie, local, sizeof local) || !NkSongooEncoderEtat(mSessionLocal->Partie(), attendu, sizeof attendu)
                    || std::memcmp(local, attendu, sizeof local) != 0 || !mSessionLocal->Recevoir(message, taille, ack, sizeof ack)) {
                    EchecReseau("Coup adverse invalide ou desynchronise"); return;
                }
                if (!mTransportLocal->Envoyer(ack, sizeof ack)) { EchecReseau("Confirmation impossible"); return; }
                LancerSemis(message[10], 0.3f, false);
            }

            // - tick
            void NkSongooJeu::MajCalculIA(bool autorise) {
                if (mCalculLance) {
                    bool identique = mPositionIA.Trait() == mPartie.Trait()
                        && mPositionIA.EstFinie() == mPartie.EstFinie()
                        && mPositionIA.Gain(NkSongooJoueur::NK_J1) == mPartie.Gain(NkSongooJoueur::NK_J1)
                        && mPositionIA.Gain(NkSongooJoueur::NK_J2) == mPartie.Gain(NkSongooJoueur::NK_J2);
                    for (int32 i = 0; i < NK_SONGOO_TROUS; ++i)
                        if (mPositionIA.Graines(i) != mPartie.Graines(i)) identique = false;
                    if (!autorise || !identique) mCalculPerime = true;
                    if (mCalculPerime) (void)mCalculIA.DemanderAnnulation();
                    NkSongooEtatCalcul etat;
                    if (!mCalculIA.Lire(etat)) return;
                    mAnalyseIA = etat;
                    if (!etat.termine) return;
                    if (!mCalculIA.RecupererFil()) return;
                    mCalculLance = false;
                    if (!mCalculPerime && !etat.annule && autorise && mPartie.CoupLegal(etat.coup)) {
                        LancerSemis(etat.coup, 0.5f, false);
                        Message("L'IA joue");
                    }
                    mAnalyseIA = NkSongooEtatCalcul{};
                    return;
                }
                if (!autorise) return;
                int32 niveau = mAventureActive ? NkSongooAventure::NiveauIA(mNiveauAventure) : mOpt.niveauIA;
                if (mAventureActive) niveau = niveau <= 1 ? 1 : niveau <= 3 ? 2 : 3;
                if (niveau < 1) niveau = 1;
                if (niveau > 3) niveau = 3;
                const uint32 durees[] = {300u, 800u, 1500u};
                mGraineIA = mGraineIA * 1664525u + 1013904223u;
                mPositionIA = mPartie;
                mCalculPerime = false;
                mAnalyseIA = NkSongooEtatCalcul{};
                mCalculLance = mCalculIA.Demarrer(mPositionIA, mGraineIA | 1u, durees[niveau - 1]);
                if (mCalculLance) Message("L'IA réfléchit...");
                else Message("Calcul de l'IA indisponible", true);
            }

            void NkSongooJeu::OnTick(float32 dt) {
                if (dt > 0.1f) { dt = 0.1f; }
                mTemps += dt;
                if (mBas) { mBasT += dt; }

                if (!mChargementFini) {
                    ChargerEtape();
                }

                // Maintient le logo pendant le chargement lent ; entree et sortie restent fluides.
                if (!mAppEnPause && !mIntroSautee && mTempsIntro < 3.8f &&
                    (mTempsIntro < 1.65f || mChargementFini)) mTempsIntro += dt;
                if (!mChargementFini || (!mIntroSautee && mTempsIntro < 3.8f) || mAppEnPause) {
                    MajCalculIA(false);
                    return;
                }
                if (mLanDemande) {
                    const int demande = mLanDemande; mLanDemande = 0;
                    mDecouverteLocale.reset(); mLanRechercheActive = false;
                    mLanJoueur = demande == 1 ? NkSongooJoueur::NK_J1 : NkSongooJoueur::NK_J2;
                    mSessionLocal.reset(new NkSongooSessionLocal(mLanJoueur));
                    mTransportLocal.reset(new NkSongooTransportLocal());
                    mLanActif = true; mLanErreur = false; mLanConnecte = false; mLanAttente = 0.f;
                    mAventureActive = false; mOpt.mode = NkModeJeu::NK_DUO;
                    NouvellePartie();
                    if (!(demande == 1 ? mTransportLocal->Heberger(7777) : mTransportLocal->Rejoindre(mLanAdresse, 7777))) {
                        EchecReseau("Connexion impossible : retournez au menu");
                    } else if (demande == 1) {
                        mDecouverteLocale.reset(new NkSongooDecouverteLocale());
                        if (!mDecouverteLocale->DemarrerAnnonce()) mDecouverteLocale.reset();
                        mLanAnnonceTemps = 1.f;
                        if (!mTransportLocal->AdresseLocale(mLanAdresseLocale, sizeof mLanAdresseLocale))
                            Copier(mLanAdresseLocale, 64, "indisponible");
                    }
                }
                MajDecouverte(dt);
                if (mLanActif) MajReseau(dt);
                if (mHistoireAuto) {
                    // Au premier affichage, meme si l'utilisateur quitte l'histoire avant la fin.
                    MarquerHistoireAffichee();
                    mHistoireAuto = false;
                }

                // L'animation, le plateau et le chronometre sont en pause hors partie.
                // Le didacticiel doit etre traite ici aussi : c'est MajSemis() qui fait
                // avancer le semis et qui appelle TerminerSemis(), donc la validation du
                // coup. Sans cette ligne, le tuto se figeait des le premier clic.
                if ((mEcran == NkEcran::NK_PARTIE || mEcran == NkEcran::NK_ENTRAINEMENT)
                    && !mAppEnPause) { MajSemis(dt); }

                const bool tourIA = mEcran == NkEcran::NK_PARTIE && !mSemis.actif && !mPartie.EstFinie()
                    && !mAppEnPause && (mAventureActive || mOpt.mode == NkModeJeu::NK_CONTRE_IA)
                    && mPartie.Trait() == NkSongooJoueur::NK_J2;
                MajCalculIA(tourIA);

                if (mEcran == NkEcran::NK_HISTOIRE) {
                    mHisT += dt;
                } else if (mEcran == NkEcran::NK_CREDITS) {
                    float32 total = 0.f;
                    for (int32 i = 0; i < kNbCredits; ++i) { total += kCredits[i].taille * kCredBase * 1.6f; }
                    mCredY += 35.f * dt;
                    if (mCredY > total + kLogH) { mCredY = 0.f; }
                }
                MajAudio(dt);
            }

            // -- entrees
            namespace {
                bool Dedans(float32 x, float32 y, float32 w, float32 h, float32 px, float32 py) {
                    return px >= x && px < x + w && py >= y && py < y + h;
                }
            }

            void NkSongooJeu::MajCurseur(int32 index, float32 lx) {
                if (index < 0 || index >= mNbCurseurs) { return; }
                const Rc &r = mCurseurs[index].r;
                const float32 v = Borne01((lx - r.x) / r.w) * 100.f;
                if (index == 0) mOpt.volMusique = v;
                else if (index == 1) mOpt.volSons = v;
                else if (index == 2) {
                    mOpt.volVoix = v;
                    if (mAudioPret && mHVoix.IsValid()) audio::AudioEngine::Instance().SetVolume(mHVoix, v/100.f);
                }
            }

            bool NkSongooJeu::OnPointer(const NkPointer &p) {
                if (!mChargementFini || (!mIntroSautee && mTempsIntro < 3.8f)) {
                    if (p.phase == NkPointerPhase::NK_POINTER_UP) {
                        mIntroSautee = true;
                        return true;
                    }
                    return true;
                }

                float32 lx = 0.f, ly = 0.f;
                VersLogique(p.x, p.y, lx, ly);
                switch (p.phase) {
                    case NkPointerPhase::NK_POINTER_DOWN: {
                        mBas = true; mPx = lx; mPy = ly; mBasT = 0.f;
                        mCibleBouton = -1; mCibleTrou = -1; mCibleCurseur = -1;
                        for (int32 i = 0; i < mNbBoutons; ++i) {
                            const Rc &r = mBoutons[i].r;
                            if (Dedans(r.x, r.y, r.w, r.h, lx, ly)) { mCibleBouton = mBoutons[i].id; return true; }
                        }
                        for (int32 i = 0; i < mNbCurseurs; ++i) {
                            const Rc &r = mCurseurs[i].r;
                            if (Dedans(r.x - 20.f, r.y, r.w + 40.f, r.h, lx, ly)) { mCibleCurseur = i; MajCurseur(i, lx); return true; }
                        }
                        if (mEcran == NkEcran::NK_PARTIE || mEcran == NkEcran::NK_ENTRAINEMENT) {
                            mCibleTrou = TrouEn(lx, ly);
                        }
                        return true;
                    }
                    case NkPointerPhase::NK_POINTER_MOVE:
                        mPx = lx; mPy = ly;
                        if (mBas && mCibleCurseur >= 0) { MajCurseur(mCibleCurseur, lx); }
                        return mBas;
                    case NkPointerPhase::NK_POINTER_UP: {
                        if (!mBas) { return false; }
                        mBas = false;
                        if (mEcran == NkEcran::NK_HISTOIRE) { PageSuivanteHistoire(); return true; }
                        if (mCibleBouton >= 0) {
                            for (int32 i = 0; i < mNbBoutons; ++i) {
                                const Rc &r = mBoutons[i].r;
                                if (mBoutons[i].id == mCibleBouton && Dedans(r.x, r.y, r.w, r.h, lx, ly)) {
                                    const int32 id = mCibleBouton; mCibleBouton = -1;
                                    JouerSon(mSonClic, mOpt.sons, "UI");
                                    ActionBouton(id);
                                    return true;
                                }
                            }
                        } else if (mCibleTrou >= 0 && mBasT < kAppuiLong && TrouEn(lx, ly) == mCibleTrou) {
                            TenterCoup(mCibleTrou);
                        }
                        mCibleBouton = -1; mCibleTrou = -1; mCibleCurseur = -1;
                        return true;
                    }
                    case NkPointerPhase::NK_POINTER_CANCEL:
                        mBas = false; mCibleBouton = -1; mCibleTrou = -1; mCibleCurseur = -1;
                        return true;
                    case NkPointerPhase::NK_POINTER_NONE:
                        return false;
                }
                return false;
            }

            bool NkSongooJeu::OnKeyPress(const NkKeyPressEvent &e) {
                const NkKey touche = e.GetKey();
                if (touche != NkKey::NK_ESCAPE && touche != NkKey::NK_SPACE) { return false; }
                if (!mChargementFini || (!mIntroSautee && mTempsIntro < 3.8f)) { mIntroSautee = true; return true; }
                if (mEcran == NkEcran::NK_HISTOIRE) {
                    if (mIntroSautee) { PageSuivanteHistoire(); }
                    return true;
                }
                if (touche != NkKey::NK_ESCAPE) { return false; }
                switch (mEcran) {
                    case NkEcran::NK_RESEAU: AllerA(NkEcran::NK_OPTIONS); return true;
                    case NkEcran::NK_HISTOIRE: PageSuivanteHistoire(); return true;
                    case NkEcran::NK_CREDITS:
                    case NkEcran::NK_OPTIONS:  AllerA(mEcranPrec); return true;
                    case NkEcran::NK_PARTIE:
                    case NkEcran::NK_FIN:      AllerA(mAventureActive ? NkEcran::NK_AVENTURE : NkEcran::NK_MENU); return true;
                    case NkEcran::NK_AVENTURE: AllerA(NkEcran::NK_MENU); return true;
                    case NkEcran::NK_CONFIRM_RECOMMENCER: AllerA(NkEcran::NK_OPTIONS); return true;
                    case NkEcran::NK_ENTRAINEMENT: QuitterEntrainement(); return true;
                    case NkEcran::NK_MENU:     return false;
                }
                return false;
            }

            void NkSongooJeu::ActionBouton(int32 id) {
                if (mEcran == NkEcran::NK_RESEAU && id >= B_LAN_PARTIE_0 && id <= B_LAN_PARTIE_3) {
                    const int index = id - B_LAN_PARTIE_0;
                    if (mLanParties[index][0] && mTemps - mLanVues[index] < 5.f) {
                        Copier(mLanAdresse, 64, mLanParties[index]); mLanDemande = 2;
                    }
                    return;
                }
                if (mEcran == NkEcran::NK_RESEAU && id >= B_LAN_0 && id <= B_LAN_9) {
                    const usize n = std::strlen(mLanAdresse);
                    if (n < 15) { mLanAdresse[n] = static_cast<char>('0' + id - B_LAN_0); mLanAdresse[n + 1] = 0; }
                    mLanStatut[0] = 0; return;
                }
                if (id >= 1000 && id < 1100 && mEcran == NkEcran::NK_AVENTURE) {
                    const int32 niveau = id - 999;
                    if (niveau <= mAventure.DernierDebloque()) {
                        mNiveauAventure = niveau; mAventureActive = true; NouvellePartie();
                    }
                    return;
                }
                switch (id) {
                    case B_LAN_MENU: {
                        mLanStatut[0] = 0; mLanManuel = false;
                        for (int i = 0; i < 4; ++i) { mLanParties[i][0] = 0; mLanVues[i] = 0.f; }
                        mDecouverteLocale.reset(new NkSongooDecouverteLocale());
                        mLanRechercheActive = mDecouverteLocale->DemarrerRecherche();
                        if (!mLanRechercheActive) Copier(mLanStatut, 96, "Recherche indisponible ; saisie manuelle possible.");
                        AllerA(NkEcran::NK_RESEAU); break;
                    }
                    case B_LAN_RETOUR: AllerA(NkEcran::NK_OPTIONS); break;
                    case B_LAN_MANUEL: mLanManuel = !mLanManuel; break;
                    case B_LAN_CREER: mLanDemande = 1; break;
                    case B_LAN_JOINDRE: {
                        int octets = 0, chiffres = 0, valeur = 0; bool valide = true;
                        for (const char *p = mLanAdresse; *p && valide; ++p) {
                            if (*p >= '0' && *p <= '9') { valeur = valeur * 10 + (*p - '0'); ++chiffres; if (valeur > 255 || chiffres > 3) valide = false; }
                            else if (*p == '.' && chiffres) { ++octets; chiffres = 0; valeur = 0; }
                            else valide = false;
                        }
                        valide = valide && octets == 3 && chiffres > 0;
                        if (valide) { mLanDemande = 2; mLanStatut[0] = 0; }
                        else Copier(mLanStatut, 96, "Adresse IPv4 invalide : utilisez quatre nombres de 0 a 255.");
                        break;
                    }
                    case B_LAN_POINT: {
                        const usize n = std::strlen(mLanAdresse);
                        if (n > 0 && n < 15 && mLanAdresse[n-1] != '.') { mLanAdresse[n] = '.'; mLanAdresse[n+1] = 0; }
                        mLanStatut[0] = 0; break;
                    }
                    case B_LAN_EFFACER: {
                        const usize n = std::strlen(mLanAdresse); if (n) mLanAdresse[n-1] = 0;
                        mLanStatut[0] = 0; break;
                    }
                    case B_NOUVELLE: mAventureActive = false; NouvellePartie(); break;
                    case B_AVENTURE: mPageAventure = (mAventure.DernierDebloque()-1)/10; AllerA(NkEcran::NK_AVENTURE); break;
                    case B_PAGE_PRECEDENTE: if (mPageAventure > 0) --mPageAventure; break;
                    case B_PAGE_SUIVANTE: if (mPageAventure < 9) ++mPageAventure; break;
                    case B_CARTE: mPageAventure = (mNiveauAventure-1)/10; AllerA(NkEcran::NK_AVENTURE); break;
                    case B_ANNULER_TOUR: AnnulerTour(); break;
                    case B_DEMANDER_RECOMMENCER: AllerA(NkEcran::NK_CONFIRM_RECOMMENCER); break;
                    case B_CONFIRMER_RECOMMENCER: NouvellePartie(); break;
                    case B_GARDER_PARTIE: AllerA(NkEcran::NK_OPTIONS); break;
                    case B_REJOUER:  if (mLanActif) AllerA(NkEcran::NK_MENU); else NouvellePartie(); break;
                    case B_HISTOIRE: AllerA(NkEcran::NK_HISTOIRE); break;
                    case B_OPTIONS:  mEcranPrec = mEcran; AllerA(NkEcran::NK_OPTIONS); break;
                    case B_CREDITS:  mEcranPrec = mEcran; AllerA(NkEcran::NK_CREDITS); break;
                    case B_MENU:
                    case B_MENU_FIN: AllerA(mAventureActive ? NkEcran::NK_AVENTURE : NkEcran::NK_MENU); break;
                    case B_RETOUR:   AllerA(mEcran == NkEcran::NK_AVENTURE ? NkEcran::NK_MENU : mEcranPrec); break;
                    case B_SONS:     mOpt.sons = !mOpt.sons; break;
                    case B_MUSIQUE:  mOpt.musique = !mOpt.musique; break;
                    case B_VOIX:
                        mOpt.voix = !mOpt.voix;
                        if (!mOpt.voix && mAudioPret && mHVoix.IsValid()) audio::AudioEngine::Instance().Stop(mHVoix, 0.f);
                        break;
                    case B_TAMBOUR:  mOpt.tambour = !mOpt.tambour; break;
                    case B_MODE_DUO:
                        mOpt.mode = NkModeJeu::NK_DUO;
                        if (!mSemis.actif && !mPartie.EstFinie()) MessageTour();
                        break;
                    case B_MODE_IA:
                        mOpt.mode = NkModeJeu::NK_CONTRE_IA;
                        if (!mSemis.actif && !mPartie.EstFinie()) MessageTour();
                        break;
                    case B_IA_MOINS: if (mOpt.niveauIA > 1) { --mOpt.niveauIA; } break;
                    case B_IA_PLUS:  if (mOpt.niveauIA < 3) { ++mOpt.niveauIA; } break;
                    case B_PLEIN_ECRAN: FixerPleinEcran(!mPleinEcran); break;
                    case B_QUITTER:  Quit(); break;
                    case B_ENTRAINEMENT: EntrerEntrainement(); break;
                    case B_TUTO_PRECEDENT:
                        if (!mSemis.actif && mTutoLecon > 0) { TutoChargerLecon(mTutoLecon - 1); }
                        break;
                    case B_TUTO_SUIVANT:
                        // Une lecon de lecture (trouAJouer < 0) s'avance sans coup joue.
                        if (!mSemis.actif && (mTutoReussi || NkTutoObtenir(mTutoLecon).trouAJouer < 0)) {
                            if (mTutoLecon + 1 < NkTutoNombre()) { TutoChargerLecon(mTutoLecon + 1); }
                            else { QuitterEntrainement(); }   // didacticiel termine
                        }
                        break;
                    case B_TUTO_QUITTER: QuitterEntrainement(); break;
                    default: break;
                }
            }

            // Deux fichiers alternes : si une ecriture est interrompue, le precedent subsiste.
            namespace {
                NkPath DossierProgression() {
#if defined(NKENTSEU_PLATFORM_ANDROID) || defined(__ANDROID__)
                    android_app *app = nkentseu::nk_android_global_app;
                    if (!app || !app->activity || !app->activity->internalDataPath) { return NkPath(); }
                    return NkPath(app->activity->internalDataPath) / "Songoo";
#elif defined(NKENTSEU_ENABLE_EMSCRIPTEN)
                    // Une persistance Web exigerait IDBFS et une synchronisation explicite.
                    return NkPath();
#else
                    const NkPath base = NkDirectory::GetAppDataDirectory();
                    if (base.ToString().Empty()) { return NkPath(); }
                    return base / "Songoo";
#endif
                }
            }

            bool NkSongooJeu::PremierLancement() {
                const NkPath dir = DossierProgression();
                if (dir.ToString().Empty()) {
                    /* logger.Warn("[songoo] stockage indisponible : histoire proposee a chaque lancement"); */
                    return true;
                }
                return !NkFile::Exists(dir / "histoire_vue_v1.dat");
            }

            void NkSongooJeu::MarquerHistoireAffichee() {
                const NkPath dir = DossierProgression();
                if (dir.ToString().Empty() || !NkDirectory::CreateRecursive(dir)) {
                    /* logger.Warn("[songoo] impossible de memoriser le premier lancement"); */ return;
                }
                const NkString nom = (dir / "histoire_vue_v1.dat").ToString();
                if (!NkFile::WriteAllText(nom.CStr(), "SONGOO_HISTOIRE_VUE_1\n")) {}
                    /* logger.Warn("[songoo] impossible de memoriser le premier lancement"); */
            }

            void NkSongooJeu::ChargerProgression() {
                const NkPath dir = DossierProgression();
                if (dir.ToString().Empty() || !NkDirectory::CreateRecursive(dir)) {
                    mSauvegardeOK = false;
                    /* logger.Warn("[songoo] stockage de la progression indisponible"); */
                    return;
                }
                const NkPath a = dir / "aventure_a.dat", b = dir / "aventure_b.dat";
                const bool existeA = NkFile::Exists(a), existeB = NkFile::Exists(b);
                const NkString ta = NkFile::ReadAllText(a), tb = NkFile::ReadAllText(b);
                NkSongooAventure pa, pb;
                uint32 ga=0, gb=0;
                const bool va=pa.Decoder(ta.CStr(),ga), vb=pb.Decoder(tb.CStr(),gb);
                if (va && (!vb || ga>=gb)) { mAventure=pa; mGenerationSauvegarde=ga; }
                else if (vb) { mAventure=pb; mGenerationSauvegarde=gb; }
                else if (existeA || existeB) {
                    mSauvegardeBloquee=true; mSauvegardeOK=false;
                    /* logger.Error("[songoo] sauvegardes aventure illisibles : ecriture bloquee pour les proteger"); */
                }
            }

            void NkSongooJeu::SauverProgression() {
                if (mSauvegardeBloquee) { mSauvegardeOK=false; return; }
                const NkPath dir=DossierProgression();
                if (dir.ToString().Empty() || !NkDirectory::CreateRecursive(dir) || mGenerationSauvegarde == 0xFFFFFFFFu) {
                    mSauvegardeOK=false; /* logger.Error("[songoo] impossible de sauvegarder la progression"); */ return;
                }
                const uint32 prochaine=mGenerationSauvegarde+1u;
                char texte[NkSongooAventure::TAILLE_SAUVE]; mAventure.Encoder(texte, prochaine);
                const NkPath chemin=dir / ((prochaine & 1u) ? "aventure_a.dat" : "aventure_b.dat");
                const NkString nom=chemin.ToString();
                if (!NkFile::WriteAllText(nom.CStr(), texte)) {
                    mSauvegardeOK=false; /* logger.Error("[songoo] echec ecriture progression"); */ return;
                }
                mGenerationSauvegarde=prochaine; mSauvegardeOK=true;
            }

            // - dessin
            void NkSongooJeu::DessinerRempli(NkGuiDrawList &dl, const Rc &r, const NkCoul &c, float32 arrondi) {
                float32 px, py; VersEcran(r.x, r.y, px, py);
                dl.AddRectFilled({px, py, r.w * mEchX, r.h * mEchY}, {c.r, c.g, c.b, c.a}, arrondi * mEch);
            }

            void NkSongooJeu::DessinerContour(NkGuiDrawList &dl, const Rc &r, const NkCoul &c, float32 ep) {
                float32 px, py; VersEcran(r.x, r.y, px, py);
                dl.AddRect({px, py, r.w * mEchX, r.h * mEchY}, {c.r, c.g, c.b, c.a}, ep * mEch);
            }

            void NkSongooJeu::DessinerDisque(NkGuiDrawList &dl, float32 lx, float32 ly, float32 rayon, const NkCoul &c) {
                float32 px, py; VersEcran(lx, ly, px, py);
                dl.AddCircleFilled({px, py}, rayon * mEch, {c.r, c.g, c.b, c.a}, 0);
            }

            void NkSongooJeu::DessinerImage(NkGuiDrawList &dl, const Tex &t, const Rc &r, float32 alpha) {
                if (!t.Ok()) { return; }
                float32 px, py; VersEcran(r.x, r.y, px, py);
                dl.AddImage(t.id, {px, py, r.w * mEchX, r.h * mEchY}, {0.f, 0.f}, {1.f, 1.f},
                            {255, 255, 255, (uint8)(Borne01(alpha) * 255.f)});
            }

            void NkSongooJeu::DessinerImage3(NkGuiDrawList &dl, const Tex &t, const Rc &r, float32 marge, float32 cap) {
                if (!t.Ok() || t.h <= 2 * (int32)marge || t.w <= 0) { return; }
                // echelle : la hauteur utile de l'image (sans marges) = hauteur du rectangle demande
                const float32 s  = r.h / ((float32)t.h - 2.f * marge);
                const float32 x0 = r.x - marge * s;
                const float32 y0 = r.y - marge * s;
                const float32 w  = r.w + 2.f * marge * s;
                const float32 h  = (float32)t.h * s;
                float32 cw = cap * s;
                if (cw * 2.f > w) { cw = w * 0.5f; }
                const float32 uc = cap / (float32)t.w;
                float32 px, py; VersEcran(x0, y0, px, py);
                const float32 sw = cw * mEchX, sh = h * mEchY, tw = w * mEchX;
                dl.AddImage(t.id, {px,           py, sw,            sh}, {0.f,      0.f}, {uc,       1.f}, {255, 255, 255, 255});
                dl.AddImage(t.id, {px + sw,      py, tw - 2.f * sw, sh}, {uc,       0.f}, {1.f - uc, 1.f}, {255, 255, 255, 255});
                dl.AddImage(t.id, {px + tw - sw, py, sw,            sh}, {1.f - uc, 0.f}, {1.f,      1.f}, {255, 255, 255, 255});
            }

            void NkSongooJeu::DessinerTexteOmbre(NkGuiDrawList &dl, int32 police, const Rc &r, const char *s, const NkCoul &c) {
                const NkCoul ombre = NkAvecAlpha(theme::noir, 0.75f);
                DessinerTexteCentre(dl, police, Rc{r.x + 2.f, r.y + 2.f, r.w, r.h}, s, ombre);
                DessinerTexteCentre(dl, police, r, s, c);
            }

            float32 NkSongooJeu::LargeurTexte(int32 police, const char *s) {
                if (!mGuiPret || !mPolicesPretes || police < 0 || police > 3 || !mPol[police].Valid() || !s) { return 0.f; }
                return mPol[police].MeasureWidth(s);
            }

            void NkSongooJeu::DessinerTexte(NkGuiDrawList &dl, int32 police, float32 lx, float32 ly, const char *s, const NkCoul &c) {
                if (!mGuiPret || !mPolicesPretes || police < 0 || police > 3 || !mPol[police].Valid() || !s || !s[0]) { return; }
                float32 px, py; VersEcran(lx, ly, px, py);
                const float32 baseY = py + mPol[police].Ascent();
                dl.AddText(mPol[police].Face(), mPol[police].TexId(), {px, baseY}, s, {c.r, c.g, c.b, c.a});
            }

            void NkSongooJeu::DessinerTexteCentre(NkGuiDrawList &dl, int32 police, const Rc &r, const char *s, const NkCoul &c) {
                if (!mGuiPret || !mPolicesPretes || police < 0 || police > 3 || !mPol[police].Valid() || !s || !s[0]) { return; }
                float32 px, py; VersEcran(r.x, r.y, px, py);
                const float32 pw = r.w * mEchX, ph = r.h * mEchY;
                if (pw <= 0.f || ph <= 0.f) { return; }
                const float32 tw = mPol[police].MeasureWidth(s);
                const float32 x = px + (pw - tw) * 0.5f;
                const float32 baseY = py + (ph - mPol[police].LineHeight()) * 0.5f + mPol[police].Ascent();
                dl.AddText(mPol[police].Face(), mPol[police].TexId(), {x < px ? px : x, baseY}, s, {c.r, c.g, c.b, c.a}, pw);
            }

            int32 NkSongooJeu::Reflow(int32 police, const char *texte, float32 largeurLogique, char lignes[3][200]) {
                const float32 maxW = largeurLogique * mEchX;
                if (maxW <= 0.f) { return 0; }
                int32 n = 0;
                char cur[200]; cur[0] = 0;
                const char *p = texte;
                while (p && *p && n < 3) {
                    char mot[80]; int32 m = 0;
                    while (*p && *p != ' ' && m < 79) { mot[m++] = *p++; }
                    mot[m] = 0;
                    while (*p == ' ') { ++p; }
                    char essai[200];
                    if (cur[0]) { char tmp[200]; Assembler(tmp, 200, cur, " "); Assembler(essai, 200, tmp, mot); }
                    else        { Copier(essai, 200, mot); }
                    if (cur[0] && LargeurTexte(police, essai) > maxW) {
                        Copier(lignes[n++], 200, cur);
                        if (n >= 3) { return n; }
                        Copier(cur, 200, mot);
                    } else {
                        Copier(cur, 200, essai);
                    }
                }
                if (cur[0] && n < 3) { Copier(lignes[n++], 200, cur); }
                return n;
            }

            void NkSongooJeu::InscrireBouton(int32 id, const Rc &r) {
                if (mNbBoutons < kMaxBoutons) { mBoutons[mNbBoutons].r = r; mBoutons[mNbBoutons].id = id; ++mNbBoutons; }
            }

            void NkSongooJeu::DessinerBouton(NkGuiDrawList &dl, int32 id, const Rc &r, const char *label, const NkCoul *teinte) {
                InscrireBouton(id, r);
                const bool appui  = mBas && mCibleBouton == id;
                const bool survol = kBureau && !mBas && Dedans(r.x, r.y, r.w, r.h, mPx, mPy);
                const int32 image = appui ? U_BTN_APPUI : ((survol || teinte) ? U_BTN_SURVOL : U_BTN);
                DessinerImage3(dl, mUi[image], r, kBtnMarge, kBtnCap);
                Rc zone = r;
                if (appui) { zone.y += 2.f; }
                DessinerTexteOmbre(dl, 1, zone, label, appui ? theme::orChaud : theme::blancChaud);
            }

            void NkSongooJeu::DessinerBoutonImage(NkGuiDrawList &dl, int32 id, float32 cx, float32 cy, float32 largeur, const Tex &t) {
                if (!t.Ok() || t.w <= 0) { return; }
                const float32 h = largeur * (float32)t.h / (float32)t.w;
                const Rc zone{cx - largeur * 0.5f, cy - h * 0.5f, largeur, h};
                InscrireBouton(id, zone);
                const bool appui  = mBas && mCibleBouton == id;
                const bool survol = kBureau && !mBas && Dedans(zone.x, zone.y, zone.w, zone.h, mPx, mPy);
                const float32 k = appui ? 0.96f : (survol ? 1.04f : 1.f);
                DessinerImage(dl, t, Rc{cx - largeur * k * 0.5f, cy - h * k * 0.5f, largeur * k, h * k});
            }

            void NkSongooJeu::DessinerImageCouvrir(NkGuiDrawList &dl, const Tex &t, const Rc &r) {
                if (!t.Ok() || t.w <= 0 || t.h <= 0 || r.h <= 0.f) { return; }
                const float32 ta = (float32)t.w / (float32)t.h;
                const float32 ra = (r.w * mEchX) / (r.h * mEchY);   // ratio reel a l'ecran
                float32 u0 = 0.f, u1 = 1.f, v0 = 0.f, v1 = 1.f;
                if (ta > ra) { const float32 vis = ra / ta; u0 = (1.f - vis) * 0.5f; u1 = 1.f - u0; }
                else         { const float32 vis = ta / ra; v0 = (1.f - vis) * 0.5f; v1 = 1.f - v0; }
                float32 px, py; VersEcran(r.x, r.y, px, py);
                dl.AddImage(t.id, {px, py, r.w * mEchX, r.h * mEchY}, {u0, v0}, {u1, v1}, {255, 255, 255, 255});
            }

            void NkSongooJeu::DessinerBandeauKente(NkGuiDrawList &dl, float32 ly, float32 h) {
                const NkCoul cols[3] = {theme::terreCuite, theme::orChaud, theme::vertForet};
                const float32 seg = kLogW / 14.f;
                for (int32 k = 0; k < 14; ++k) {
                    DessinerRempli(dl, Rc{(float32)k * seg, ly, seg + 1.f, h}, NkAvecAlpha(cols[k % 3], 200.f / 255.f));
                }
            }

            void NkSongooJeu::DessinerIntroduction(NkGuiDrawList &dl) {
                // Cette mise en scene est propre a Songo'o : le fichier de marque reste intact.
                if (mFondMenu.Ok()) {
                    FondPleinEcran(dl, mFondMenu.id, mFondMenu.w, mFondMenu.h, mLarg, mHaut);
                } else {
                    FondPleinEcranDefaut(dl, mLarg, mHaut);
                }
                // Voile leger : le logo reste lisible sur n'importe quel fond.
                dl.AddRectFilled({0.f, 0.f, mLarg, mHaut}, {12, 8, 4, 110});
                DessinerBandeauKente(dl, 0.f, 16.f);
                DessinerBandeauKente(dl, kLogH - 16.f, 16.f);
                const float32 t = mTempsIntro;
                const float32 entree = Borne01(t / 0.7f);
                const float32 sortie = (!mChargementFini || t < 3.1f) ? 1.f : Borne01((3.8f-t)/0.7f);
                const float32 a = entree * sortie;
                const float32 souffle = 1.f + 0.015f * math::NkSin(t * 2.f);
                const float32 largeur = 750.f * souffle;
                const float32 hauteur = mLogoRihen.Ok() ? largeur * (float32)mLogoRihen.h / (float32)mLogoRihen.w : 220.f;
                const float32 y = 270.f + (1.f-entree)*28.f;
                DessinerContour(dl, Rc{330.f,185.f,940.f,465.f}, NkAvecAlpha(theme::orChaud, 0.35f*a), 2.f);
                // Quatorze graines comme les trous du plateau, s'illuminent successivement.
                for (int32 i=0; i<14; ++i) {
                    const float32 allume = Borne01(t*3.f - (float32)i*0.22f);
                    DessinerDisque(dl, 358.f + (float32)i*68.f, 680.f, 5.f + 3.f*allume,
                        NkAvecAlpha(theme::orChaud, a*(0.25f+0.75f*allume)));
                }
                if (mLogoRihen.Ok()) DessinerImage(dl, mLogoRihen, Rc{(kLogW-largeur)*0.5f,y,largeur,hauteur}, a);
                else DessinerTexteCentre(dl, 3, Rc{400.f,y,800.f,150.f}, "RIHEN", NkAvecAlpha(theme::blancChaud,a));
                DessinerTexteCentre(dl, 1, Rc{350.f,565.f,900.f,48.f}, "Songo'o  -  Jeu traditionnel camerounais", NkAvecAlpha(theme::orPur,a));
                DessinerTexteCentre(dl, 0, Rc{350.f,780.f,900.f,45.f}, "Toucher ou appuyer sur Echap pour passer", NkAvecAlpha(theme::blancChaud,0.7f*a));
            }

            void NkSongooJeu::OnDraw(NkGuiDrawList &dl) {
                if (!mChargementFini || (!mIntroSautee && mTempsIntro < 3.8f)) {
                    DessinerIntroduction(dl);
                    return;
                }

                mNbBoutons = 0; mNbCurseurs = 0;
                if (mEcran == NkEcran::NK_HISTOIRE) {
                    DessinerHistoire(dl);
                    return;
                }
                // FOND PLEIN ECRAN : image recadree en COVER sur tout le framebuffer.
                // Remplace l'ancien rectangle brun uni qui laissait voir le clearColor.
                if (mUi[U_FOND_PARTIE].Ok()) {
                    FondPleinEcran(dl, mUi[U_FOND_PARTIE].id, mUi[U_FOND_PARTIE].w,
                                   mUi[U_FOND_PARTIE].h, mLarg, mHaut);
                } else if (mFondPlateau.Ok()) {
                    FondPleinEcran(dl, mFondPlateau.id, mFondPlateau.w, mFondPlateau.h, mLarg, mHaut);
                } else if (mFondMenu.Ok()) {
                    FondPleinEcran(dl, mFondMenu.id, mFondMenu.w, mFondMenu.h, mLarg, mHaut);
                } else {
                    FondPleinEcranDefaut(dl, mLarg, mHaut);
                }
                switch (mEcran) {
                    case NkEcran::NK_HISTOIRE: break;
                    case NkEcran::NK_MENU:     DessinerMenu(dl);     break;
                    case NkEcran::NK_RESEAU:   DessinerReseau(dl);   break;
                    case NkEcran::NK_PARTIE:   DessinerPartie(dl);   break;
                    case NkEcran::NK_FIN:      DessinerFin(dl);      break;
                    case NkEcran::NK_CREDITS:  DessinerCredits(dl);  break;
                    case NkEcran::NK_OPTIONS:  DessinerOptions(dl);  break;
                    case NkEcran::NK_AVENTURE: DessinerAventure(dl); break;
                    case NkEcran::NK_CONFIRM_RECOMMENCER: DessinerConfirmation(dl); break;
                    case NkEcran::NK_ENTRAINEMENT: DessinerEntrainement(dl); break;
                }
            }

            // Decoupe un texte en lignes qui tiennent dans la largeur demandee. Les
            // retours a la ligne ecrits dans le texte sont respectes. Rend le nombre
            // de lignes trouve (24 au plus, ce qui suffit pour deux paragraphes).
            int32 NkSongooJeu::DecouperHistoire(const nkgui::NkGuiFont &pol, const char *texte, float32 largeur,
                                               const char *debut[24], const char *fin[24]) {
                if (!pol.Valid() || !texte || !texte[0] || largeur <= 0.f) { return 0; }
                const bool poser = (debut != nullptr && fin != nullptr);
                const float32 espace = pol.MeasureWidth(" ");
                int32 n = 0;
                for (const char *bloc = texte; ; ) {
                    const char *fbloc = bloc;
                    while (*fbloc && *fbloc != '\n') { ++fbloc; }
                    const char *d = bloc;
                    float32 x = 0.f;
                    for (const char *p = bloc; p < fbloc; ) {
                        const char *q = p;
                        while (q < fbloc && *q != ' ') { ++q; }
                        const float32 mot = pol.MeasureWidth(p, q);
                        // Un signe de fermeture ne commence jamais une ligne : il reste
                        // colle au mot precedent, quitte a depasser un peu.
                        const bool fermeture = (q - p) >= 2 && (uint8)p[0] == 0xC2 && (uint8)p[1] == 0xBB;
                        if (x > 0.f && !fermeture && x + espace + mot > largeur) {
                            if (n < 24) { if (poser) { debut[n] = d; fin[n] = p - 1; } ++n; }
                            d = p;
                            x = 0.f;
                        }
                        x += (x > 0.f ? espace : 0.f) + mot;
                        p = (q < fbloc) ? q + 1 : q;
                    }
                    if (n < 24) { if (poser) { debut[n] = d; fin[n] = fbloc; } ++n; }
                    if (!*fbloc) { break; }
                    bloc = fbloc + 1;
                }
                return n;
            }

            // Ecrit un texte dans une zone : lignes centrees horizontalement, bloc
            // centre verticalement. Tout est calcule en pixels de l'ecran, parce que
            // la police est elle-meme dimensionnee en pixels de l'ecran.
            void NkSongooJeu::DessinerPageHistoire(NkGuiDrawList &dl, const nkgui::NkGuiFont &pol, const char *texte,
                                                   const Rc &zone, const NkCoul &couleur, float32 interligne) {
                if (zone.w <= 0.f || zone.h <= 0.f) { return; }
                const float32 hLigne = pol.LineHeight() * interligne;
                if (hLigne <= 0.f) { return; }
                float32 px0, py0; VersEcran(zone.x, zone.y, px0, py0);
                const float32 pw = zone.w * mEchX;
                const float32 ph = zone.h * mEchY;
                if (pw <= 1.f || ph <= 1.f) { return; }
                const char *debut[24]; const char *fin[24];
                const int32 n = DecouperHistoire(pol, texte, pw, debut, fin);
                if (n <= 0) { return; }
                float32 y = py0 + (ph - (float32)n * hLigne) * 0.5f;
                if (y < py0) { y = py0; }
                for (int32 i = 0; i < n; ++i) {
                    if (fin[i] <= debut[i]) { continue; }
                    const float32 lw = pol.MeasureWidth(debut[i], fin[i]);
                    const float32 x = px0 + (pw - lw) * 0.5f;
                    dl.AddText(pol.Face(), pol.TexId(), {x < px0 ? px0 : x, y + pol.Ascent()}, debut[i],
                               {couleur.r, couleur.g, couleur.b, couleur.a}, -1.f, 0.f, fin[i]);
                    y += hLigne;
                }
            }

            // Le parchemin tient tout l'ecran ; la page courante est ecrite dessus, le
            // francais dans la partie haute, l'anglais dans la partie basse. La taille
            // du texte suit la fenetre : elle est cherchee pour que tout tienne.
            void NkSongooJeu::DessinerHistoire(NkGuiDrawList &dl) {
                if (mParchemin.Ok()) {
                    DessinerImageCouvrir(dl, mParchemin, Rc{0.f, 0.f, kLogW, kLogH});
                } else {
                    FondPleinEcranDefaut(dl, mLarg, mHaut);
                }
                if (!mChargementFini) { return; }

                const int32 page = (mHisPage >= 0 && mHisPage < kHistoireNbPages) ? mHisPage : 0;
                const NkHistoirePage &p = kHistoirePages[page];

                // Les reperes sont donnes sur l'image du parchemin. Comme l'image est
                // recadree pour couvrir l'ecran, on les ramene au rectangle visible :
                // le texte reste sur le cuir quelle que soit la forme de la fenetre.
                float32 u0 = 0.f, v0 = 0.f, visU = 1.f, visV = 1.f;
                if (mParchemin.Ok()) {
                    const float32 ta = (float32)mParchemin.w / (float32)mParchemin.h;
                    const float32 ra = (kLogW * mEchX) / (kLogH * mEchY);
                    if (ta > ra) { visU = ra / ta; u0 = (1.f - visU) * 0.5f; }
                    else         { visV = ta / ra; v0 = (1.f - visV) * 0.5f; }
                }
                // Si la fenetre est etroite, une partie de la zone ecrite peut sortir du
                // cadre : on laisse le texte deborder sur le decor plutot que de le
                // laisser sortir de l'ecran.
                const float32 xg = (kHisX0 - u0) / visU;
                const float32 xd = (kHisX1 - u0) / visU;
                const float32 yh = (kHisYHaut - v0) / visV;
                const float32 yb = (kHisYBas - v0) / visV;
                const Rc zone{xg * kLogW, yh * kLogH, (xd - xg) * kLogW, (yb - yh) * kLogH};
                if (zone.w < 40.f || zone.h < 40.f) { return; }

                const float32 largeur = zone.w * mEchX;
                const float32 hauteur = zone.h * mEchY;
                const float32 moitie = hauteur * 0.5f;

                // La police est d'abord chargee a sa plus grande taille. Les avances
                // etant proportionnelles a la taille, mesurer a cette taille avec une
                // largeur elargie donne les coupures qu'on obtiendrait a une taille
                // plus petite : la bonne taille se trouve sans reconstruire l'atlas
                // a chaque essai. Un seul rechargement suffit ensuite.
                const bool chargee = ChargerPoliceHistoire(kHisPoliceMax);
                const nkgui::NkGuiFont *ref = chargee ? &mPolHistoire : &mPol[1];
                if (!ref->Valid()) { return; }
                float32 taille = kHisPoliceMin;
                if (chargee) {
                    const float32 hLigneMax = ref->LineHeight() * kHisInterligne;
                    const float32 echelleMin = kHisPoliceMin / kHisPoliceMax;
                    const int32 nMinFR = DecouperHistoire(*ref, p.francais, largeur / echelleMin, nullptr, nullptr);
                    const int32 nMinEN = DecouperHistoire(*ref, p.anglais,  largeur / echelleMin, nullptr, nullptr);
                    const int32 plusMin = nMinFR > nMinEN ? nMinFR : nMinEN;
                    if ((float32)(nMinFR + nMinEN) * hLigneMax * echelleMin <= hauteur &&
                        (float32)plusMin * hLigneMax * echelleMin <= moitie) {
                        float32 bas = echelleMin, haut = 1.f;
                        for (int32 passe = 0; passe < 14 && (haut - bas) > 0.003f; ++passe) {
                            const float32 milieu = 0.5f * (bas + haut);
                            const int32 a = DecouperHistoire(*ref, p.francais, largeur / milieu, nullptr, nullptr);
                            const int32 b = DecouperHistoire(*ref, p.anglais,  largeur / milieu, nullptr, nullptr);
                            const int32 plus = a > b ? a : b;
                            if ((float32)(a + b) * hLigneMax * milieu <= hauteur &&
                                (float32)plus * hLigneMax * milieu <= moitie) { bas = milieu; }
                            else { haut = milieu; }
                        }
                        taille = kHisPoliceMax * bas;
                    }
                }
                if (taille < kHisPoliceMin) { taille = kHisPoliceMin; }
                if (taille > kHisPoliceMax) { taille = kHisPoliceMax; }
                const nkgui::NkGuiFont *pol = ref;
                if (!ChargerPoliceHistoire(taille)) { pol = &mPol[1]; }
                if (!pol->Valid()) { return; }

                const char *dFR[24]; const char *fFR[24];
                const char *dEN[24]; const char *fEN[24];
                const int32 nFR = DecouperHistoire(*pol, p.francais, largeur, dFR, fFR);
                const int32 nEN = DecouperHistoire(*pol, p.anglais,  largeur, dEN, fEN);
                if (nFR + nEN <= 0) { return; }

                const float32 hFrancais = zone.h * 0.5f;
                const float32 hAnglais  = zone.h - hFrancais;
                const float32 ySep = zone.y + hFrancais;

                // Le texte arrive en fondu a chaque nouvelle page.
                const float32 apparition = Borne01(mHisT / 0.25f);
                const NkCoul encre = theme::brunCacao;
                DessinerPageHistoire(dl, *pol, p.francais, Rc{zone.x, zone.y, zone.w, hFrancais},
                                     NkAvecAlpha(encre, apparition), kHisInterligne);
                DessinerPageHistoire(dl, *pol, p.anglais, Rc{zone.x, ySep, zone.w, hAnglais},
                                     NkAvecAlpha(encre, 0.86f * apparition), kHisInterligne);

                // Un filet d'or separe les deux langues.
                const float32 trait = zone.w * 0.22f;
                DessinerRempli(dl, Rc{zone.x + (zone.w - trait) * 0.5f, ySep - 1.f, trait, 2.f},
                               NkAvecAlpha(theme::orChaud, 0.40f * apparition));

                // Page courante, puis la touche a presser.
                char num[8]; EntierTexte(page + 1, num, 8);
                char tot[8]; EntierTexte(kHistoireNbPages, tot, 8);
                char pages[24]; Assembler(pages, 24, num, " / ");
                char suite[24]; Assembler(suite, 24, pages, tot);
                const bool derniere = (page + 1 >= kHistoireNbPages);
                const char *aide = derniere ? "Échap ou Espace pour sortir" : "Échap ou Espace pour continuer";
                DessinerTexteCentre(dl, 0, Rc{zone.x, zone.y + zone.h - 44.f, zone.w, 20.f},
                                    suite, NkAvecAlpha(encre, 0.55f * apparition));
                DessinerTexteCentre(dl, 0, Rc{zone.x, zone.y + zone.h - 24.f, zone.w, 20.f},
                                    aide, NkAvecAlpha(encre, 0.45f * apparition));
            }

            void NkSongooJeu::DessinerMenu(NkGuiDrawList &dl) {
                DessinerImageCouvrir(dl, mFondMenu, Rc{0.f, 0.f, kLogW, kLogH});
                // Le logo (avec son sous-titre) est une image : plus aucun texte de titre n'est dessine ici.
                const float32 lw = 660.f;
                const float32 lh = mUi[U_LOGO].Ok() ? lw * (float32)mUi[U_LOGO].h / (float32)mUi[U_LOGO].w : 260.f;
                DessinerImage(dl, mUi[U_LOGO], Rc{(kLogW - lw) * 0.5f, 6.f, lw, lh});

                const float32 cx = kLogW * 0.5f;
                // Garde la proportion des images tout en bornant leur hauteur : les zones
                // cliquables restent separees meme avec des images personnalisees hautes.
                auto largeurMenu = [](const Tex &t) -> float32 {
                    const float32 maxW=420.f, maxH=76.f;
                    if (t.w <= 0 || t.h <= 0) return maxW;
                    const float32 hauteur=maxW*(float32)t.h/(float32)t.w;
                    return hauteur > maxH ? maxW*maxH/hauteur : maxW;
                };
                DessinerBoutonImage(dl, B_NOUVELLE, cx, 320.f, largeurMenu(mUi[U_M_NOUVELLE]), mUi[U_M_NOUVELLE]);
                if (mImageAventure.Ok()) {
                    // Cette image optionnelle contient elle-meme le texte, comme les autres images du menu.
                    DessinerBoutonImage(dl, B_AVENTURE, cx, 410.f, largeurMenu(mImageAventure), mImageAventure);
                } else {
                    // Image de bouton generique embarquee + texte : aucun fichier supplementaire requis.
                    DessinerBouton(dl, B_AVENTURE, Rc{cx-210.f, 375.f, 420.f, 70.f}, "Aventure du génie");
                }
                DessinerBoutonImage(dl, B_HISTOIRE, cx, 500.f, largeurMenu(mUi[U_M_HISTOIRE]), mUi[U_M_HISTOIRE]);
                DessinerBoutonImage(dl, B_OPTIONS, cx, 590.f, largeurMenu(mUi[U_M_OPTIONS]), mUi[U_M_OPTIONS]);
                DessinerBoutonImage(dl, B_CREDITS, cx, 680.f, largeurMenu(mUi[U_M_CREDITS]), mUi[U_M_CREDITS]);
                if (kBureau) { DessinerBoutonImage(dl, B_QUITTER, cx, 770.f, largeurMenu(mUi[U_M_QUITTER]), mUi[U_M_QUITTER]); }
            }

            void NkSongooJeu::DessinerReseau(NkGuiDrawList &dl) {
                DessinerImageCouvrir(dl, mFondMenu, Rc{0.f, 0.f, kLogW, kLogH});
                DessinerRempli(dl, Rc{100.f, 65.f, 1400.f, 770.f}, NkCoul{25, 15, 8, 235}, 16.f);
                DessinerTexteCentre(dl, 2, Rc{250.f, 90.f, 1100.f, 65.f}, "Jouer en reseau local", theme::orPur);
                DessinerTexteCentre(dl, 1, Rc{220.f, 160.f, 1160.f, 50.f}, "Connectez les deux appareils au meme reseau.", theme::blancChaud);
                DessinerRempli(dl, Rc{160.f, 245.f, 565.f, 450.f}, NkCoul{55, 33, 18, 230}, 12.f);
                DessinerRempli(dl, Rc{775.f, 245.f, 665.f, 450.f}, NkCoul{55, 33, 18, 230}, 12.f);
                DessinerTexteCentre(dl, 2, Rc{180.f, 275.f, 525.f, 60.f}, "Creer", theme::orPur);
                DessinerTexteCentre(dl, 1, Rc{195.f, 350.f, 495.f, 65.f}, "Invitez un autre joueur a vous rejoindre.", theme::blancChaud);
                DessinerBouton(dl, B_LAN_CREER, Rc{220.f, 470.f, 445.f, 75.f}, "Creer une partie");
                DessinerTexteCentre(dl, 2, Rc{805.f, 270.f, 605.f, 60.f}, "Rejoindre", theme::orPur);
                if (!mLanManuel) {
                    DessinerTexteCentre(dl, 0, Rc{805.f, 335.f, 605.f, 35.f}, "Parties disponibles sur le reseau", theme::blancChaud);
                    int visible = 0;
                    for (int i = 0; i < 4; ++i) {
                        if (!mLanParties[i][0] || mTemps - mLanVues[i] >= 5.f) continue;
                        char nombre[8], label[40]; EntierTexte(i + 1, nombre, 8); Assembler(label, 40, "Rejoindre la partie ", nombre);
                        DessinerBouton(dl, B_LAN_PARTIE_0 + i, Rc{840.f, 375.f + visible * 55.f, 540.f, 48.f}, label); ++visible;
                    }
                    if (!visible) DessinerTexteCentre(dl, 0, Rc{830.f, 390.f, 550.f, 55.f}, "Recherche en cours...", theme::grisDoux);
                    DessinerBouton(dl, B_LAN_MANUEL, Rc{840.f, 610.f, 540.f, 55.f}, "Saisir une adresse manuellement");
                } else {
                    DessinerRempli(dl, Rc{845.f, 342.f, 530.f, 50.f}, NkCoul{0,0,0,170}, 6.f);
                    DessinerTexteCentre(dl, 1, Rc{845.f, 342.f, 530.f, 50.f}, mLanAdresse[0] ? mLanAdresse : "Adresse de l'hote", theme::blancChaud);
                    for (int i = 0; i < 10; ++i) {
                        char chiffre[2] = {static_cast<char>('0' + i), 0};
                        DessinerBouton(dl, B_LAN_0 + i, Rc{845.f + (i % 5) * 105.f, 405.f + (i / 5) * 55.f, 90.f, 48.f}, chiffre);
                    }
                    DessinerBouton(dl, B_LAN_POINT, Rc{845.f, 520.f, 140.f, 48.f}, ".");
                    DessinerBouton(dl, B_LAN_EFFACER, Rc{1000.f, 520.f, 375.f, 48.f}, "Effacer dernier");
                    DessinerBouton(dl, B_LAN_JOINDRE, Rc{845.f, 577.f, 260.f, 56.f}, "Rejoindre");
                    DessinerBouton(dl, B_LAN_MANUEL, Rc{1115.f, 577.f, 260.f, 56.f}, "Recherche auto");
                }
                if (mLanStatut[0]) DessinerTexteCentre(dl, 0, Rc{300.f, 710.f, 1000.f, 35.f}, mLanStatut, theme::orange);
                DessinerBouton(dl, B_LAN_RETOUR, Rc{650.f, 760.f, 300.f, 62.f}, "Retour aux options");
            }

            void NkSongooJeu::DessinerPlateau(NkGuiDrawList &dl) {
                const Rc zone{50.f, 225.f, 1500.f, 551.f};
                DessinerImage(dl, mFondPlateau, zone);
                // Ne pas teinter toute la rangee active : les trous jouables sont
                // signales individuellement dans DessinerTrou.
                for (int32 i = 0; i < NK_SONGOO_TROUS; ++i) { DessinerTrou(dl, i); }
                // Repere textuel pour associer les deux rangees aux joueurs.
                DessinerRempli(dl, Rc{55.f,295.f,56.f,34.f}, NkCoul{8,5,3,210}, 6.f);
                DessinerRempli(dl, Rc{55.f,581.f,56.f,34.f}, NkCoul{8,5,3,210}, 6.f);
                DessinerTexteCentre(dl, 0, Rc{55.f,295.f,56.f,34.f}, "J1", theme::texteJ1);
                DessinerTexteCentre(dl, 0, Rc{55.f,581.f,56.f,34.f}, "J2", theme::texteJ2);
            }

            void NkSongooJeu::DessinerTrou(NkGuiDrawList &dl, int32 idx) {
                const int32 n = mPartie.Graines(idx);
                const Rc r = RectTrou(idx);
                const int32 idxImg = (n > 15) ? 15 : (n < 0 ? 0 : n);
                DessinerImage(dl, mTrou[idxImg], r);
                const bool iaAuTrait = (mAventureActive || mOpt.mode == NkModeJeu::NK_CONTRE_IA)
                                     && mPartie.Trait() == NkSongooJoueur::NK_J2;
                if (!mTutoActif && mEcran == NkEcran::NK_PARTIE && !mSemis.actif && !iaAuTrait
                    && (!mLanActif || (!mLanErreur && mLanConnecte && mSessionLocal && !mSessionLocal->EnAttente() && mPartie.Trait() == mLanJoueur))
                    && mPartie.CoupLegal(idx)) {
                    float32 cx, cy; VersEcran(r.x + r.w*0.5f, r.y + r.h*0.5f, cx, cy);
                    const NkCoul &col = mPartie.Trait() == NkSongooJoueur::NK_J1 ? theme::orPur : theme::texteJ2;
                    dl.AddCircle({cx,cy}, 76.f*mEch, {col.r,col.g,col.b,210}, 3.f*mEch);
                }
                // Le nombre exact reste visible meme lorsque l'image plafonne a 15 graines.
                const Rc badge{r.x+r.w-42.f, r.y+5.f, 38.f, 30.f};
                DessinerRempli(dl, badge, NkCoul{10, 7, 4, 225}, 7.f);
                char nombre[8]; EntierTexte(n, nombre, 8);
                DessinerTexteCentre(dl, 0, badge, nombre, theme::blancChaud);
                if (mEcran == NkEcran::NK_PARTIE && mCalculLance && !mCalculPerime && mAnalyseIA.actif
                    && mAnalyseIA.analyse[idx].trou == idx) {
                    const NkSongooAnalyseCoup &a = mAnalyseIA.analyse[idx];
                    char valeur[16] = "--";
                    if (a.visites) {
                        char pourcentage[8];
                        EntierTexte(static_cast<int32>(a.score * 100.0 + 0.5), pourcentage, 8);
                        Assembler(valeur, 16, pourcentage, "%");
                    }
                    const Rc estimation{r.x + 8.f, r.y + r.h - 34.f, r.w - 16.f, 30.f};
                    DessinerRempli(dl, estimation, NkCoul{10, 7, 4, 225}, 6.f);
                    DessinerTexteCentre(dl, 0, estimation, valeur, theme::orPur);
                }
            }

            void NkSongooJeu::DessinerMain(NkGuiDrawList &dl) {
                if (!mSemis.actif) { return; }
                DessinerImage(dl, mMain, Rc{mSemis.mx - 84.f, mSemis.my - 94.f, 168.f, 188.f});
                if (mSemis.restant > 0) {
                    char num[8]; EntierTexte(mSemis.restant, num, 8);
                    DessinerTexteCentre(dl, 2, Rc{mSemis.mx - 60.f, mSemis.my - 96.f, 120.f, 50.f}, num, theme::blancChaud);
                }
            }

            void NkSongooJeu::DessinerPanneauJoueur(NkGuiDrawList &dl, const Rc &r, NkSongooJoueur j) {
                const bool j1    = j == NkSongooJoueur::NK_J1;
                const bool actif = mPartie.Trait() == j && !mPartie.EstFinie();
                const NkCoul &teinte = j1 ? theme::texteJ1 : theme::texteJ2;
                const float32 pulse = 0.55f + 0.45f * math::NkSin(mTemps * 3.5f);

                // cadre : image normale, et par-dessus l'image "lumineuse" qui pulse quand c'est le tour
                DessinerImage(dl, mUi[j1 ? U_PANEL_J1 : U_PANEL_J2], r);
                if (actif) { DessinerImage(dl, mUi[j1 ? U_PANEL_J1_ON : U_PANEL_J2_ON], r, 0.35f + 0.65f * pulse); }

                // Le medaillon est a gauche pour J1, a droite pour J2 ; l'encart des graines de l'autre cote.
                const float32 xNom = j1 ? 140.f : 205.f;
                DessinerTexte(dl, 1, r.x + xNom, r.y + 26.f, j1 ? "Joueur 1" : "Joueur 2", teinte);
                if (mAventureActive || mOpt.mode == NkModeJeu::NK_CONTRE_IA) {
                    DessinerTexte(dl, 0, r.x + xNom, r.y + 62.f, (!j1) ? "IA" : "Humain", theme::grisDoux);
                }
                if (actif) {
                    const bool solo = mAventureActive || mOpt.mode == NkModeJeu::NK_CONTRE_IA;
                    const char *tour = solo ? (j1 ? "À VOUS" : "TOUR DE L'IA") : "SON TOUR";
                    DessinerTexte(dl, 1, r.x + xNom, r.y + 92.f, tour, NkAvecAlpha(teinte, 0.75f + 0.25f * pulse));
                }

                const Rc enc = j1 ? Rc{r.x + 320.f, r.y + 26.f, 175.f, 88.f} : Rc{r.x + 15.f, r.y + 26.f, 175.f, 88.f};
                DessinerTexteCentre(dl, 0, Rc{enc.x, enc.y + 6.f, enc.w, 26.f}, "Graines gagnées", theme::blancChaud);
                char num[8]; EntierTexte(mPartie.Gain(j), num, 8);
                DessinerTexteCentre(dl, 2, Rc{enc.x, enc.y + 30.f, enc.w, 54.f}, num, teinte);
            }

            void NkSongooJeu::DessinerPartie(NkGuiDrawList &dl) {
                DessinerImage(dl, mUi[U_FOND_PARTIE], Rc{0.f, 0.f, kLogW, kLogH});
                DessinerPlateau(dl);
                if (mLanActif && mLanJoueur == NkSongooJoueur::NK_J1 && mLanAdresseLocale[0]) {
                    char adresse[96]; Assembler(adresse, 96, "Adresse hote : ", mLanAdresseLocale);
                    DessinerTexteCentre(dl, 0, Rc{450.f, 202.f, 700.f, 25.f}, adresse, theme::blancChaud);
                }
                DessinerMain(dl);
                DessinerPanneauJoueur(dl, Rc{50.f, 52.f, 510.f, 140.f}, NkSongooJoueur::NK_J1);
                DessinerPanneauJoueur(dl, Rc{1040.f, 52.f, 510.f, 140.f}, NkSongooJoueur::NK_J2);

                // plaque centrale : 460 x 165 (meme proportions que l'image 920 x 330)
                const Rc plaque{570.f, 36.f, 460.f, 165.f};
                DessinerImage(dl, mUi[U_PLAQUE], plaque);
                DessinerTexteOmbre(dl, 1, Rc{plaque.x + 50.f, plaque.y + 72.f, plaque.w - 100.f, 62.f}, mMsg,
                                   mMsgAlerte ? theme::orange : theme::blancChaud);

                const Rc annuler{45.f, 808.f, 270.f, 60.f};
                if (mPeutAnnuler) {
                    DessinerBouton(dl, B_ANNULER_TOUR, annuler, "Annuler mon coup");
                } else {
                    // Desactive = visible mais volontairement non inscrit aux clics.
                    DessinerImage3(dl, mUi[U_BTN], annuler, kBtnMarge, kBtnCap);
                    DessinerRempli(dl, annuler, NkCoul{0,0,0,145}, 6.f);
                    DessinerTexteCentre(dl, 1, annuler, "Annuler mon coup", theme::grisDoux);
                }
                if (mAventureActive) {
                    char num[8]; EntierTexte(mNiveauAventure, num, 8);
                    char titre[32]; Assembler(titre, 32, "Défi ", num);
                    DessinerTexte(dl, 0, 330.f, 810.f, titre, theme::orPur);
                    const int32 secondes = (int32)(mDureePartie < 360000.f ? mDureePartie : 360000.f);
                    char minutes[8], horloge[24]; EntierTexte(secondes/60, minutes, 8);
                    Assembler(horloge, 24, minutes, ":");
                    int32 pos=0; while(horloge[pos] && pos<20) ++pos;
                    horloge[pos++]=(char)('0'+(secondes%60)/10); horloge[pos++]=(char)('0'+secondes%10); horloge[pos]=0;
                    DessinerTexte(dl, 0, 330.f, 838.f, horloge, theme::blancChaud);
                }
                DessinerBoutonImage(dl, B_MENU,    1010.f, 838.f, 210.f, mUi[U_B_MENU]);
                if (!mLanActif) DessinerBoutonImage(dl, B_OPTIONS, 1230.f, 838.f, 210.f, mUi[U_B_OPTIONS]);
                DessinerBoutonImage(dl, B_CREDITS, 1450.f, 838.f, 210.f, mUi[U_B_CREDITS]);
                if (mBas && mCibleTrou >= 0 && mCibleTrou < NK_SONGOO_TROUS && mBasT >= kAppuiLong) {
                    char num[8]; EntierTexte(mPartie.Graines(mCibleTrou), num, 8);
                    const Rc bulle{mPx + 14.f, mPy - 70.f, 96.f, 60.f};
                    DessinerRempli(dl, bulle, theme::panneau, 12.f);
                    DessinerContour(dl, bulle, theme::orChaud, 2.f);
                    DessinerTexteCentre(dl, 1, bulle, num, theme::blancChaud);
                }
            }

            void NkSongooJeu::DessinerFin(NkGuiDrawList &dl) {
                DessinerPlateau(dl);
                DessinerRempli(dl, Rc{0.f, 0.f, kLogW, kLogH}, NkAvecAlpha(theme::noir, 0.7f));
                const Rc p{400.f, 140.f, 800.f, 600.f};
                DessinerRempli(dl, p, theme::panneau, 18.f);
                DessinerContour(dl, p, theme::orChaud, 3.f);
                DessinerTexteCentre(dl, 3, Rc{400.f, 160.f, 800.f, 110.f}, "FIN DE PARTIE", theme::texteTitre);
                char g1[8], g2[8];
                EntierTexte(mPartie.Gain(NkSongooJoueur::NK_J1), g1, 8);
                EntierTexte(mPartie.Gain(NkSongooJoueur::NK_J2), g2, 8);
                DessinerTexteCentre(dl, 1, Rc{430.f, 290.f, 340.f, 50.f}, "Joueur 1", theme::texteJ1);
                DessinerTexteCentre(dl, 2, Rc{430.f, 340.f, 340.f, 110.f}, g1, theme::texteJ1);
                DessinerTexteCentre(dl, 1, Rc{830.f, 290.f, 340.f, 50.f}, "Joueur 2", theme::texteJ2);
                DessinerTexteCentre(dl, 2, Rc{830.f, 340.f, 340.f, 110.f}, g2, theme::texteJ2);
                switch (mPartie.Verdict()) {
                    case NkSongooVerdict::NK_VICTOIRE_J1: DessinerTexteCentre(dl, 2, Rc{400.f, 465.f, 800.f, 60.f}, "VICTOIRE JOUEUR 1 !", theme::texteJ1); break;
                    case NkSongooVerdict::NK_VICTOIRE_J2: DessinerTexteCentre(dl, 2, Rc{400.f, 465.f, 800.f, 60.f}, "VICTOIRE JOUEUR 2 !", theme::texteJ2); break;
                    case NkSongooVerdict::NK_EGALITE:     DessinerTexteCentre(dl, 2, Rc{400.f, 465.f, 800.f, 60.f}, "ÉGALITÉ !", theme::blancChaud); break;
                }
                if (mAventureActive) {
                    for (int32 i=0; i<3; ++i) { DessinerEtoile(dl, 758.f + (float32)i*42.f, 522.f, 15.f, i < mNoteCourante); }
                    if (!mSauvegardeOK) DessinerTexteCentre(dl,0,Rc{430.f,700.f,740.f,35.f},"Progression non sauvegardée !",theme::orange);
                }
                DessinerBouton(dl, B_REJOUER,   Rc{500.f, 550.f, 600.f, 64.f}, "Rejouer");
                DessinerBouton(dl, B_MENU_FIN,  Rc{500.f, 630.f, 600.f, 64.f}, mAventureActive ? "Carte des défis" : "Menu principal");
            }

            void NkSongooJeu::DessinerInterrupteur(NkGuiDrawList &dl, int32 id, const Rc &r, const char *label, bool actif) {
                InscrireBouton(id, r);
                DessinerRempli(dl, Rc{r.x, r.y + 4.f, 64.f, 42.f}, actif ? theme::orChaud : theme::boutonSombre, 21.f);
                DessinerContour(dl, Rc{r.x, r.y + 4.f, 64.f, 42.f}, theme::orChaud, 2.f);
                DessinerDisque(dl, r.x + (actif ? 46.f : 18.f), r.y + 25.f, 14.f,
                               actif ? theme::blancChaud : theme::grisDoux);
                DessinerTexte(dl, 1, r.x + 82.f, r.y + 8.f, label, theme::blancChaud);
                DessinerTexteCentre(dl, 0, Rc{r.x+r.w-100.f,r.y+4.f,100.f,42.f},
                                    actif ? "ACTIVÉ" : "DÉSACTIVÉ", actif ? theme::orPur : theme::grisDoux);
            }

            void NkSongooJeu::DessinerCurseur(NkGuiDrawList &dl, int32 index, const Rc &r, const char *label, float32 valeur) {
                if (index < 0 || index > 2) { return; }
                mCurseurs[index].r = Rc{r.x, r.y + 30.f, r.w, 44.f};
                mCurseurs[index].id = index;
                if (mNbCurseurs < index + 1) { mNbCurseurs = index + 1; }
                const float32 v = Borne01(valeur / 100.f);
                DessinerTexte(dl, 1, r.x, r.y, label, theme::blancChaud);
                char num[8]; EntierTexte((int32)(valeur + 0.5f), num, 8);
                char txt[12]; Assembler(txt, 12, num, "%");
                const float32 largeur = LargeurTexte(1, txt) / (mEchX > 0.0001f ? mEchX : 1.f);
                DessinerTexte(dl, 1, r.x + r.w - largeur, r.y, txt, theme::orChaud);
                DessinerRempli(dl, Rc{r.x, r.y + 44.f, r.w, 14.f}, theme::boisSombre, 7.f);
                if (v > 0.f) { DessinerRempli(dl, Rc{r.x, r.y + 44.f, r.w * v, 14.f}, theme::orChaud, 7.f); }
                DessinerDisque(dl, r.x + r.w * v, r.y + 51.f, 18.f, theme::orPur);
            }

            void NkSongooJeu::DessinerOptions(NkGuiDrawList &dl) {
                DessinerImageCouvrir(dl, mUi[U_FOND_PARTIE], Rc{0.f,0.f,kLogW,kLogH});
                DessinerRempli(dl, Rc{0.f,0.f,kLogW,kLogH}, NkCoul{8,5,2,225});
                DessinerBandeauKente(dl, 0.f, 12.f);
                DessinerTexteCentre(dl, 3, Rc{0.f, 20.f, kLogW, 100.f}, "OPTIONS", theme::texteTitre);
                const Rc gauche{80.f, 135.f, 690.f, 620.f}, droite{830.f, 135.f, 690.f, 620.f};
                DessinerRempli(dl, gauche, NkCoul{24,14,8,235}, 16.f); DessinerContour(dl, gauche, NkAvecAlpha(theme::orChaud,0.65f), 2.f);
                DessinerRempli(dl, droite, NkCoul{24,14,8,235}, 16.f); DessinerContour(dl, droite, NkAvecAlpha(theme::orChaud,0.65f), 2.f);
                DessinerTexte(dl, 2, 130.f, 160.f, "Son et affichage", theme::orPur);
                DessinerInterrupteur(dl, B_MUSIQUE, Rc{130.f, 225.f, 280.f, 50.f}, "Musique", mOpt.musique);
                DessinerInterrupteur(dl, B_SONS, Rc{435.f, 225.f, 280.f, 50.f}, "Effets", mOpt.sons);
                DessinerInterrupteur(dl, B_VOIX, Rc{130.f, 280.f, 280.f, 50.f}, "Voix", mOpt.voix);
                DessinerInterrupteur(dl, B_TAMBOUR, Rc{435.f, 280.f, 280.f, 50.f}, "Tambour", mOpt.tambour);
                if (kBureau) DessinerInterrupteur(dl, B_PLEIN_ECRAN, Rc{130.f, 335.f, 580.f, 50.f}, "Plein ecran", mPleinEcran);
                DessinerCurseur(dl, 0, Rc{130.f, 395.f, 580.f, 60.f}, "Volume musique", mOpt.volMusique);
                DessinerCurseur(dl, 1, Rc{130.f, 478.f, 580.f, 60.f}, "Volume effets", mOpt.volSons);
                DessinerCurseur(dl, 2, Rc{130.f, 561.f, 580.f, 60.f}, "Volume voix", mOpt.volVoix);
                const bool enPartie = mEcranPrec == NkEcran::NK_PARTIE;
                DessinerTexte(dl, 2, 880.f, 160.f, "Partie", theme::orPur);
                if (mAventureActive && enPartie) {
                    DessinerTexteCentre(dl, 1, Rc{880.f, 230.f, 580.f, 60.f}, "Difficulte imposee par l'aventure", theme::orPur);
                } else {
                    const bool duo = mOpt.mode == NkModeJeu::NK_DUO;
                    DessinerBouton(dl, B_MODE_DUO, Rc{880.f, 235.f, 275.f, 64.f}, duo ? "J1 vs J2 actif" : "J1 vs J2", duo ? &theme::ok : nullptr);
                    DessinerBouton(dl, B_MODE_IA, Rc{1180.f, 235.f, 275.f, 64.f}, !duo ? "J1 vs IA actif" : "J1 vs IA", !duo ? &theme::modeIA : nullptr);
                    if (!duo) {
                        static const char *kNiveauxIA[3] = {"Facile", "Moyen", "Fort"};
                        DessinerBouton(dl, B_IA_MOINS, Rc{880.f, 320.f, 110.f, 58.f}, "-");
                        DessinerTexteCentre(dl, 1, Rc{1000.f, 320.f, 335.f, 58.f}, kNiveauxIA[mOpt.niveauIA - 1], theme::blancChaud);
                        DessinerBouton(dl, B_IA_PLUS, Rc{1345.f, 320.f, 110.f, 58.f}, "+");
                    }
                }
                DessinerTexte(dl, 1, 880.f, 430.f, "Jouer avec un ami sur le meme reseau", theme::blancChaud);
                if (!enPartie) DessinerBouton(dl, B_LAN_MENU, Rc{880.f, 480.f, 575.f, 70.f}, "Reseau local");
                else DessinerTexteCentre(dl, 0, Rc{880.f, 480.f, 575.f, 60.f}, "Retournez au menu pour lancer une partie reseau.", theme::grisDoux);
                if (enPartie) DessinerBouton(dl, B_DEMANDER_RECOMMENCER, Rc{880.f, 635.f, 575.f, 65.f}, "Recommencer la partie");
                else DessinerBouton(dl, B_ENTRAINEMENT, Rc{880.f, 635.f, 575.f, 65.f}, "Entrainement");
                DessinerBouton(dl, B_RETOUR, Rc{600.f, 780.f, 400.f, 65.f}, "Retour");
            }

            void NkSongooJeu::DessinerEtoile(NkGuiDrawList &dl, float32 x, float32 y, float32 r, bool active) {
                // Eventail de 10 triangles : pas de dependance a un glyphe de police.
                const NkCoul &c = active ? theme::orPur : theme::grisDoux;
                float32 cx, cy; VersEcran(x, y, cx, cy);
                for (int32 i=0; i<10; ++i) {
                    const float32 a = -1.57079632679f + (float32)i * 0.62831853072f;
                    const float32 b = a + 0.62831853072f;
                    const float32 r1 = ((i & 1) ? 0.43f : 1.f) * r * mEch;
                    const float32 r2 = ((i & 1) ? 1.f : 0.43f) * r * mEch;
                    dl.AddTriangleFilled({cx,cy}, {cx+math::NkCos(a)*r1,cy+math::NkSin(a)*r1},
                                         {cx+math::NkCos(b)*r2,cy+math::NkSin(b)*r2}, {c.r,c.g,c.b,c.a});
                }
            }

            void NkSongooJeu::DessinerAventure(NkGuiDrawList &dl) {
                DessinerImageCouvrir(dl, mUi[U_FOND_PARTIE], Rc{0.f,0.f,kLogW,kLogH});
                DessinerRempli(dl, Rc{0.f,0.f,kLogW,kLogH}, NkCoul{8,5,2,224});
                DessinerBandeauKente(dl, 0.f, 12.f);
                DessinerTexteCentre(dl, 3, Rc{0.f, 18.f, 1600.f, 90.f}, "AVENTURE DU GÉNIE", theme::texteTitre);
                char n[8], titre[72]; EntierTexte(mAventure.TotalEtoiles(), n, 8);
                Assembler(titre, 72, "Étoiles : ", n);
                char ligne[96]; Assembler(ligne, 96, titre, " / 300");
                DessinerTexteCentre(dl, 1, Rc{180.f, 108.f, 550.f, 40.f}, ligne, theme::blancChaud);
                int32 termines = mAventure.DernierDebloque() - 1;
                if (mAventure.Etoiles(100) > 0) termines = 100;
                EntierTexte(termines, n, 8); Assembler(titre, 72, "Défis terminés : ", n);
                Assembler(ligne, 96, titre, " / 100");
                DessinerTexteCentre(dl, 1, Rc{870.f, 108.f, 550.f, 40.f}, ligne, theme::blancChaud);
                DessinerRempli(dl, Rc{510.f,154.f,580.f,9.f}, theme::boisSombre,4.f);
                if (termines > 0) DessinerRempli(dl, Rc{510.f,154.f,580.f*(float32)termines/100.f,9.f}, theme::orChaud,4.f);
                DessinerTexteCentre(dl, 0, Rc{0.f, 169.f, 1600.f, 35.f}, "Victoire : moins de 20 min = 3 étoiles  •  moins de 25 min = 2  •  sinon 1", theme::blancChaud);
                // Une route en serpentin de dix cases par page, dix pages = 100 defis.
                for (int32 k=0; k<10; ++k) {
                    const int32 row=k/5, col=(row==0 ? k%5 : 4-k%5);
                    const float32 x=225.f+(float32)col*286.f, y=285.f+(float32)row*260.f;
                    if (k<9) {
                        const int32 next=k+1, nr=next/5, nc=(nr==0 ? next%5 : 4-next%5);
                        const float32 nx=225.f+(float32)nc*286.f, ny=285.f+(float32)nr*260.f;
                        float32 x1,y1,x2,y2; VersEcran(x,y,x1,y1); VersEcran(nx,ny,x2,y2);
                        dl.AddLine({x1,y1},{x2,y2},{188,130,64,190},5.f*mEch);
                        const float32 dx = nx == x ? 0.f : (nx > x ? 1.f : -1.f);
                        const float32 dy = ny == y ? 0.f : (ny > y ? 1.f : -1.f);
                        const float32 mx=(x1+x2)*0.5f, my=(y1+y2)*0.5f, z=8.f*mEch;
                        dl.AddTriangleFilled({mx+dx*z,my+dy*z},
                                             {mx-dx*z-dy*z*0.7f,my-dy*z+dx*z*0.7f},
                                             {mx-dx*z+dy*z*0.7f,my-dy*z-dx*z*0.7f}, {235,181,83,220});
                    }
                }
                for (int32 k=0; k<10; ++k) {
                    const int32 niveau=mPageAventure*10+k+1, row=k/5, col=(row==0 ? k%5 : 4-k%5);
                    const float32 x=225.f+(float32)col*286.f, y=285.f+(float32)row*260.f;
                    const bool ouvert=niveau<=mAventure.DernierDebloque();
                    const Rc box{x-93.f,y-60.f,186.f,120.f};
                    const int32 etoiles=mAventure.Etoiles(niveau);
                    const bool prochain=ouvert && etoiles==0;
                    const bool survol=ouvert && kBureau && !mBas && Dedans(box.x,box.y,box.w,box.h,mPx,mPy);
                    DessinerRempli(dl, Rc{box.x+5.f,box.y+7.f,box.w,box.h}, NkCoul{0,0,0,125}, 15.f);
                    DessinerRempli(dl,box,ouvert ? NkCoul{47,27,15,245} : NkCoul{23,17,14,235},16.f);
                    DessinerContour(dl,box,(prochain || survol) ? theme::orPur : (ouvert ? theme::orChaud : theme::grisDoux), prochain ? 3.f : 2.f);
                    if (ouvert) InscrireBouton(999+niveau,box);
                    DessinerDisque(dl,x,y-22.f,25.f,ouvert ? NkCoul{92,53,21,255} : NkCoul{44,38,33,255});
                    char nombre[8]; EntierTexte(niveau,nombre,8);
                    DessinerTexteCentre(dl,1,Rc{x-45.f,y-47.f,90.f,50.f},nombre,ouvert ? theme::blancChaud : theme::grisDoux);
                    if (ouvert) {
                        for(int32 j=0;j<3;++j) DessinerEtoile(dl,x-29.f+(float32)j*29.f,y+23.f,10.f,j<etoiles);
                        DessinerTexteCentre(dl,0,Rc{x-75.f,y+35.f,150.f,22.f},prochain ? "À JOUER" : "TERMINÉ",prochain ? theme::orPur : theme::blancChaud);
                    } else DessinerTexteCentre(dl,0,Rc{x-80.f,y+13.f,160.f,32.f},"Verrouillé",theme::grisDoux);
                }
                if (!mSauvegardeOK) DessinerTexteCentre(dl,0,Rc{0.f,675.f,1600.f,35.f},"Attention : progression non sauvegardée. Vérifiez le stockage.",theme::orange);
                char page[8], label[32], pagination[48]; EntierTexte(mPageAventure+1,page,8); Assembler(label,32,"Page ",page);
                Assembler(pagination,48,label," / 10");
                DessinerTexteCentre(dl,1,Rc{610.f,730.f,380.f,55.f},pagination,theme::blancChaud);
                if (mPageAventure>0) DessinerBouton(dl,B_PAGE_PRECEDENTE,Rc{300.f,730.f,260.f,60.f},"Précédent");
                if (mPageAventure<9) DessinerBouton(dl,B_PAGE_SUIVANTE,Rc{1040.f,730.f,260.f,60.f},"Suivant");
                DessinerBouton(dl,B_RETOUR,Rc{650.f,812.f,300.f,60.f},"Menu principal");
            }


            //  didacticiel
            void NkSongooJeu::EntrerEntrainement() {
                // On met la partie en cours de cote : le didacticiel reutilise mPartie et
                // mSemis, et doit la rendre intacte en sortant.
                mAvantTuto.partie      = mPartie;
                mAvantTuto.avant       = mAvantTour;
                mAvantTuto.aventure    = mAventureActive;
                mAvantTuto.peutAnnuler = mPeutAnnuler;
                mAvantTuto.coupHumain  = mCoupHumain;
                mAvantTuto.duree       = mDureePartie;
                mAvantTuto.note        = mNoteCourante;

                mTutoActif = true;
                mEcranPrec = mEcran;
                AllerA(NkEcran::NK_ENTRAINEMENT);
                TutoChargerLecon(0);
                /* logger.Infof("[songoo] didacticiel ouvert : %d lecons", (int)NkTutoNombre()); */
            }

            void NkSongooJeu::QuitterEntrainement() {
                mTutoActif = false;
                mPartie         = mAvantTuto.partie;
                mAvantTour      = mAvantTuto.avant;
                mAventureActive = mAvantTuto.aventure;
                mPeutAnnuler    = mAvantTuto.peutAnnuler;
                mCoupHumain     = mAvantTuto.coupHumain;
                mDureePartie    = mAvantTuto.duree;
                mNoteCourante   = mAvantTuto.note;
                mSemis = Semis();
                AllerA(NkEcran::NK_OPTIONS);
                // Sans cela, "Retour" depuis les options ramenerait vers un didacticiel
                // inactif : l'ecran et mTutoActif doivent rester solidaires.
                mEcranPrec = NkEcran::NK_MENU;
            }

            void NkSongooJeu::TutoChargerLecon(int32 index) {
                if (index < 0) { index = 0; }
                if (index >= NkTutoNombre()) { index = NkTutoNombre() - 1; }
                mTutoLecon   = index;
                mTutoReussi  = false;
                mSemis       = Semis();
                mPeutAnnuler = false;
                mCoupHumain  = false;
                NkTutoInstaller(mPartie, index);
                mAvantTour = mPartie;
                Message(NkTutoObtenir(index).titre);
            }

            void NkSongooJeu::TutoApresCoup() {
                const NkTutoLecon &l = NkTutoObtenir(mTutoLecon);
                if (!NkTutoValider(l, mPartie)) {
                    // Ne doit jamais arriver : le banc verifie les sept lecons a chaque build.
                    /* logger.Errorf("[songoo] didacticiel : la lecon %d ne donne pas le resultat annonce",
                                  (int)mTutoLecon + 1); */
                    TutoChargerLecon(mTutoLecon);
                    Message("Reprenons cette étape.", true);
                    return;
                }
                mTutoReussi = true;
                JouerSon(mSonEtoile, mOpt.sons, "SFX");
                Message(l.bravo);
            }

            void NkSongooJeu::DessinerRepereTuto(NkGuiDrawList &dl, int32 idx) {
                if (idx < 0 || idx >= NK_SONGOO_TROUS) { return; }
                const Rc r = RectTrou(idx);
                float32 cx, cy; VersEcran(r.x + r.w * 0.5f, r.y + r.h * 0.5f, cx, cy);
                const float32 puls = 0.5f + 0.5f * math::NkSin(mTemps * 3.2f);
                const uint8 a1 = (uint8)(210.f + 45.f * puls);
                const uint8 a2 = (uint8)(60.f + 70.f * puls);
                // Deux anneaux qui respirent : lisible meme sur un plateau charge.
                dl.AddCircle({cx, cy}, (84.f + 8.f * puls) * mEch, {255, 208, 74, a1}, 4.f * mEch);
                dl.AddCircle({cx, cy}, (99.f + 12.f * puls) * mEch, {255, 208, 74, a2}, 2.f * mEch);
                // La main du jeu designe le trou. Elle est centree DANS le trou, comme dans
                // l'animation de semis : posee au-dessus, elle deborderait sur la carte de la
                // lecon pour les trous de la rangee du haut.
                if (mMain.Ok()) {
                    DessinerImage(dl, mMain,
                                  Rc{r.x + r.w * 0.5f - 42.f,
                                     r.y + r.h * 0.5f - 47.f - 6.f * puls, 84.f, 94.f},
                                  0.72f + 0.28f * puls);
                }
            }

            void NkSongooJeu::DessinerEntrainement(NkGuiDrawList &dl) {
                if (!mTutoActif) { DessinerMenu(dl); return; }   // filet de securite
                const NkTutoLecon &l = NkTutoObtenir(mTutoLecon);
                const bool lecture = (l.trouAJouer < 0);
                const bool peutAvancer = lecture || mTutoReussi;
                const bool dernier = (mTutoLecon + 1 >= NkTutoNombre());

                // Meme famille visuelle que les autres ecrans : image de partie + voile sombre.
                DessinerImageCouvrir(dl, mUi[U_FOND_PARTIE], Rc{0.f, 0.f, kLogW, kLogH});
                DessinerRempli(dl, Rc{0.f, 0.f, kLogW, kLogH}, NkCoul{8, 5, 2, 214});
                DessinerBandeauKente(dl, 0.f, 12.f);
                DessinerTexteCentre(dl, 2, Rc{0.f, 14.f, kLogW, 54.f}, "ENTRAÎNEMENT", theme::texteTitre);

                // - carte de la lecon 
                const Rc carte{50.f, 72.f, 1500.f, 142.f};
                DessinerRempli(dl, carte, NkCoul{24, 14, 8, 232}, 14.f);
                DessinerContour(dl, carte, NkAvecAlpha(theme::orChaud, 0.70f), 2.f);

                char num[8]; EntierTexte(mTutoLecon + 1, num, 8);
                const Rc pastille{66.f, 86.f, 44.f, 44.f};
                DessinerDisque(dl, 88.f, 108.f, 22.f, mTutoReussi ? theme::ok : theme::orChaud);
                DessinerTexteCentre(dl, 1, pastille, num, theme::noir);

                DessinerTexte(dl, 1, 124.f, 84.f, l.titre, theme::orPur);

                char total[8]; EntierTexte(NkTutoNombre(), total, 8);
                char etape[24]; Assembler(etape, 24, num, " / ");
                int32 pos = 0; while (etape[pos]) { ++pos; }
                for (int32 k = 0; total[k] && pos < 22; ++k) { etape[pos++] = total[k]; }
                etape[pos] = 0;
                DessinerTexte(dl, 0, 1380.f, 90.f, etape, theme::grisDoux);

                // La consigne avant le coup, la felicitation apres. Trois lignes de 28 px
                // a partir de 118 : la carte se termine a 214, rien ne deborde.
                char lignes[3][200];
                const int32 n = Reflow(1, mTutoReussi ? l.bravo : l.consigne, 1380.f, lignes);
                for (int32 k = 0; k < n && k < 3; ++k) {
                    DessinerTexte(dl, 1, 124.f, 118.f + (float32)k * 28.f, lignes[k],
                                  mTutoReussi ? theme::ok : theme::blancChaud);
                }

                // - le plateau, identique a celui d'une vraie partie 
                DessinerPlateau(dl);
                DessinerMain(dl);                    // l'animation de semis reste visible
                if (!mTutoReussi && !mSemis.actif && !lecture) { DessinerRepereTuto(dl, l.trouAJouer); }

                // - bas de l'ecran : gains, regle a retenir, commandes 
                const Rc bas{50.f, 780.f, 1500.f, 112.f};
                DessinerRempli(dl, bas, NkCoul{16, 10, 5, 232}, 14.f);
                DessinerContour(dl, bas, NkAvecAlpha(theme::orChaud, 0.45f), 1.f);

                char g1[8], g2[8], lbl1[24], lbl2[32];
                EntierTexte(mPartie.Gain(NkSongooJoueur::NK_J1), g1, 8);
                EntierTexte(mPartie.Gain(NkSongooJoueur::NK_J2), g2, 8);
                Assembler(lbl1, 24, "Vous : ", g1);
                Assembler(lbl2, 32, "Adversaire : ", g2);
                DessinerTexte(dl, 1, 72.f, 784.f, lbl1, theme::texteJ1);
                DessinerTexte(dl, 1, 72.f, 814.f, lbl2, theme::texteJ2);

                // La regle a retenir occupe la place ; un message d'erreur la remplace.
                if (mMsgAlerte && mMsg[0]) {
                    DessinerTexte(dl, 1, 420.f, 786.f, mMsg, theme::orange);
                } else {
                    char regle[3][200];
                    const int32 nr = Reflow(0, l.regle, 880.f, regle);
                    for (int32 k = 0; k < nr && k < 2; ++k) {
                        DessinerTexte(dl, 0, 420.f, 786.f + (float32)k * 26.f, regle[k], theme::blancChaud);
                    }
                }

                // Commandes. "Suivant" n'est actif qu'une fois l'etape reussie.
                DessinerBouton(dl, B_TUTO_QUITTER, Rc{72.f, 838.f, 200.f, 48.f}, "Quitter");
                if (mTutoLecon > 0) {
                    DessinerBouton(dl, B_TUTO_PRECEDENT, Rc{288.f, 838.f, 230.f, 48.f}, "Précédent");
                }
                const Rc zoneSuivant{1310.f, 838.f, 220.f, 48.f};
                if (peutAvancer) {
                    DessinerBouton(dl, B_TUTO_SUIVANT, zoneSuivant,
                                   dernier ? "Terminer" : "Suivant");
                } else {
                    // Desactive : visible, mais volontairement non inscrit aux clics.
                    DessinerImage3(dl, mUi[U_BTN], zoneSuivant, kBtnMarge, kBtnCap);
                    DessinerRempli(dl, zoneSuivant, NkCoul{0, 0, 0, 145}, 6.f);
                    DessinerTexteCentre(dl, 1, zoneSuivant, "Suivant", theme::grisDoux);
                }
            }

            void NkSongooJeu::DessinerConfirmation(NkGuiDrawList &dl) {
                DessinerBandeauKente(dl,0.f,12.f);
                DessinerRempli(dl,Rc{345.f,215.f,910.f,445.f},theme::panneau,18.f);
                DessinerContour(dl,Rc{345.f,215.f,910.f,445.f},theme::orChaud,3.f);
                DessinerTexteCentre(dl,2,Rc{370.f,260.f,860.f,75.f},"Recommencer la partie ?",theme::orPur);
                DessinerTexteCentre(dl,1,Rc{390.f,350.f,820.f,70.f},"La partie en cours sera perdue.",theme::blancChaud);
                DessinerBouton(dl,B_GARDER_PARTIE,Rc{430.f,485.f,330.f,65.f},"Continuer");
                DessinerBouton(dl,B_CONFIRMER_RECOMMENCER,Rc{840.f,485.f,330.f,65.f},"Recommencer");
            }

            void NkSongooJeu::DessinerCredits(NkGuiDrawList &dl) {
                DessinerImageCouvrir(dl, mUi[U_FOND_PARTIE], Rc{0.f,0.f,kLogW,kLogH});
                DessinerRempli(dl, Rc{0.f,0.f,kLogW,kLogH}, NkCoul{8,4,2,235});
                float32 y = kLogH - mCredY;
                for (int32 i = 0; i < kNbCredits; ++i) {
                    const CredLigne &l = kCredits[i];
                    const float32 h = l.taille * kCredBase * 1.6f;
                    if (y + h > 0.f && y < kLogH && l.t[0]) {
                        if (Egal(l.t, "")) {
                            DessinerRempli(dl, Rc{400.f, y + h * 0.5f - 1.f, 800.f, 2.f}, NkCoul{l.r, l.g, l.b, 255});
                        } else {
                            const int32 police = l.taille >= 1.5f ? 3 : (l.taille >= 1.1f ? 2 : (l.taille >= 0.95f ? 1 : 0));
                            if (l.titre) { DessinerRempli(dl, Rc{0.f, y - 4.f, kLogW, h + 8.f}, NkCoul{(uint8)(l.r / 2), (uint8)(l.g / 2), 0, 60}); }
                            DessinerTexteCentre(dl, police, Rc{0.f, y, kLogW, h}, l.t, NkCoul{l.r, l.g, l.b, 255});
                        }
                    }
                    y += h;
                }
                DessinerBandeauKente(dl, kLogH - 12.f, 12.f);
                DessinerBouton(dl, B_RETOUR, Rc{1380.f, 810.f, 170.f, 56.f}, "Retour");
            }

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu