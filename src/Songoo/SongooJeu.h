// SongooJeu.h - le jeu Songo'o sur la coquille NkCanvasApp (Nkentseu).
#pragma once

#include "NKCanvas/App/NkCanvasApp.h"
#include "NKCanvas/UI/NkGuiCanvasBackend.h"
#include "NKGui/Core/NkGuiContext.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkPointerEvent.h"
#include "NKGui/NKGui.h"
#include "NKAudio/NkAudio.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkOptional.h"
#include "Songoo/SongooRegles.h"
#include "Songoo/SongooCalculIA.h"
#include "Songoo/SongooAventure.h"
#include "Songoo/SongooTheme.h"
#include "Songoo/SongooTuto.h"
#include "Songoo/SongooHistoire.h"
#include "Songoo/SongooTransportLocal.h"
#include "Songoo/SongooDecouverteLocale.h"
#include "Songoo/SongooSessionLocal.h"
#include <memory>

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            enum class NkEcran : uint8 { NK_HISTOIRE, NK_MENU, NK_PARTIE, NK_FIN, NK_CREDITS, NK_OPTIONS, NK_AVENTURE, NK_CONFIRM_RECOMMENCER, NK_ENTRAINEMENT, NK_RESEAU };
            enum class NkModeJeu : uint8 { NK_DUO, NK_CONTRE_IA };

            struct NkOptions {
                bool      sons       = true;
                bool      musique    = false;
                bool      voix       = true;
                bool      tambour    = true;
                float32   volMusique = 13.f;
                float32   volVoix    = 14.f;
                float32   volSons    = 14.f;
                NkModeJeu mode       = NkModeJeu::NK_DUO;
                int32     niveauIA   = 1;
            };

            class NkSongooJeu : public renderer::NkCanvasApp {
                public:
                    NkSongooJeu();
                    NkOptional<int> OnCommandLine(const NkVector<NkString> &args) override;
                    bool OnInit() override;
                    void OnUpdate(float32 deltaTime) override;
                    void OnRender(renderer::NkRenderWindow &target) override;
                    bool OnPointer(const NkPointer &pointer) override;
                    bool OnKeyPress(const NkKeyPressEvent &e) override;
                    void OnLayout(const renderer::NkLayoutInfo &info) override;
                    void OnPause() override;
                    void OnResume() override;
                    void OnShutdown() override;

                private:
                    struct Rc { float32 x, y, w, h; };
                    struct Tex { uint32 id = 0; int32 w = 0; int32 h = 0; bool Ok() const { return id != 0; } };
                    struct Bouton { Rc r; int32 id; };
                    struct Semis {
                        bool    actif = false;
                        int32   phase = 0;
                        int32   origine = 0, courant = 0, restant = 0;
                        float32 mx = 0.f, my = 0.f;
                        float32 sx = 0.f, sy = 0.f;
                        float32 cx = 0.f, cy = 0.f;
                        float32 t = 0.f, duree = 0.2f, pause = 0.f;
                    };

                    bool OnGuiInit();
                    void OnTick(float32 deltaTime);
                    void MajCalculIA(bool autorise);
                    void MajReseau(float32 dt);
                    void MajDecouverte(float32 dt);
                    void EchecReseau(const char *message);
                    void OnDraw(nkgui::NkGuiDrawList &dl);

                    void ChargerEtape();

                    void InitAudio();
                    void MajAudio(float32 dt);
                    bool ChargerSonOptionnel(const char *nom, audio::AudioSample &sample, const char *repli = nullptr);
                    void ChargerPolices(float32 echelle);
                    bool ChargerImage(const char *nom, uint32 texId, Tex &sortie);
                    bool ChargerSon(const char *nom, audio::AudioSample &sample);
                    bool ChargerImages();
                    bool ChargerHistoire();
                    void JouerSon(const audio::AudioSample &s, bool actif, const char *bus);

                    void NouvellePartie();
                    void AnnulerTour();
                    void ChargerProgression();
                    void SauverProgression();
                    bool PremierLancement();
                    void MarquerHistoireAffichee();
                    void DessinerIntroduction(nkgui::NkGuiDrawList &dl);
                    void DessinerAventure(nkgui::NkGuiDrawList &dl);
                    void DessinerConfirmation(nkgui::NkGuiDrawList &dl);
                    void DessinerEtoile(nkgui::NkGuiDrawList &dl, float32 x, float32 y, float32 r, bool active);
                    // coupHumain=false : le coup vient de l'IA. L'annulation ne doit
                    // jamais rendre la main sur un coup que le joueur n'a pas joue.
                    void LancerSemis(int32 idx, float32 pauseInitiale, bool coupHumain = true);
                    void MajSemis(float32 dt);
                    void TerminerSemis();
                    void AllerA(NkEcran e);
                    void ActionBouton(int32 id);
                    void QuitterHistoire();
                    void PageSuivanteHistoire();
                    bool ChargerPoliceHistoire(float32 taillePx);
                    void Message(const char *texte, bool alerte = false);
                    void TenterCoup(int32 idx);
                    void MajCurseur(int32 index, float32 lx);
                    void MessageTour();

                    void FixerPleinEcran(bool actif);

                    // ---- Didacticiel (Entrainement) --------------------------------
                    void EntrerEntrainement();
                    void QuitterEntrainement();
                    void TutoChargerLecon(int32 index);
                    void TutoApresCoup();
                    void DessinerEntrainement(nkgui::NkGuiDrawList &dl);
                    void DessinerRepereTuto(nkgui::NkGuiDrawList &dl, int32 idx);

                    static Rc    RectTrou(int32 idx);
                    int32        TrouEn(float32 lx, float32 ly) const;
                    void         VersEcran(float32 lx, float32 ly, float32 &px, float32 &py) const;
                    void         VersLogique(float32 px, float32 py, float32 &lx, float32 &ly) const;

                    void DessinerRempli(nkgui::NkGuiDrawList &dl, const Rc &r, const NkCoul &c, float32 arrondi = 0.f);
                    void DessinerContour(nkgui::NkGuiDrawList &dl, const Rc &r, const NkCoul &c, float32 ep = 2.f);
                    void DessinerDisque(nkgui::NkGuiDrawList &dl, float32 lx, float32 ly, float32 rayon, const NkCoul &c);
                    void DessinerImage(nkgui::NkGuiDrawList &dl, const Tex &t, const Rc &r, float32 alpha = 1.f);
                    // Image en 3 morceaux (capuchon gauche, milieu etire, capuchon droit) : seul le milieu s'allonge.
                    // marge = pixels transparents autour du cadre dans l'image ; cap = largeur d'un capuchon (pixels image).
                    void DessinerImage3(nkgui::NkGuiDrawList &dl, const Tex &t, const Rc &r, float32 marge, float32 cap);
                    void DessinerTexteOmbre(nkgui::NkGuiDrawList &dl, int32 police, const Rc &r, const char *s, const NkCoul &c);
                    void DessinerTexte(nkgui::NkGuiDrawList &dl, int32 police, float32 lx, float32 ly, const char *s, const NkCoul &c);
                    void DessinerTexteCentre(nkgui::NkGuiDrawList &dl, int32 police, const Rc &r, const char *s, const NkCoul &c);
                    float32 LargeurTexte(int32 police, const char *s);
                    int32   Reflow(int32 police, const char *texte, float32 largeurLogique, char lignes[3][200]);
                    // Bouton generique (image de cadre + texte dessine par le jeu). teinte != nullptr : bouton "selectionne" (cadre lumineux).
                    void DessinerBouton(nkgui::NkGuiDrawList &dl, int32 id, const Rc &r, const char *label,
                                        const NkCoul *teinte = nullptr);
                    // Bouton = une image complete (texte et icone deja dessines dedans), centree en (cx, cy), de largeur donnee ;
                    // la hauteur suit les proportions de l'image. Plus grand au survol, un peu enfonce a l'appui.
                    void DessinerBoutonImage(nkgui::NkGuiDrawList &dl, int32 id, float32 cx, float32 cy, float32 largeur, const Tex &t);
                    // Image qui remplit tout le rectangle sans se deformer (les bords qui depassent sont rognes).
                    void DessinerImageCouvrir(nkgui::NkGuiDrawList &dl, const Tex &t, const Rc &r);
                    void DessinerBandeauKente(nkgui::NkGuiDrawList &dl, float32 ly, float32 h);
                    void DessinerHistoire(nkgui::NkGuiDrawList &dl);
                    int32 DecouperHistoire(const nkgui::NkGuiFont &pol, const char *texte, float32 largeur,
                                           const char *debut[24], const char *fin[24]);
                    void DessinerPageHistoire(nkgui::NkGuiDrawList &dl, const nkgui::NkGuiFont &pol,
                                              const char *texte, const Rc &zone, const NkCoul &couleur,
                                              float32 interligne);
                    void DessinerMenu(nkgui::NkGuiDrawList &dl);
                    void DessinerReseau(nkgui::NkGuiDrawList &dl);
                    void DessinerPartie(nkgui::NkGuiDrawList &dl);
                    void DessinerPlateau(nkgui::NkGuiDrawList &dl);
                    void DessinerTrou(nkgui::NkGuiDrawList &dl, int32 idx);
                    void DessinerMain(nkgui::NkGuiDrawList &dl);
                    void DessinerPanneauJoueur(nkgui::NkGuiDrawList &dl, const Rc &r, NkSongooJoueur j);
                    void DessinerFin(nkgui::NkGuiDrawList &dl);
                    void DessinerOptions(nkgui::NkGuiDrawList &dl);
                    void DessinerCredits(nkgui::NkGuiDrawList &dl);
                    void DessinerInterrupteur(nkgui::NkGuiDrawList &dl, int32 id, const Rc &r, const char *label, bool actif);
                    void DessinerCurseur(nkgui::NkGuiDrawList &dl, int32 index, const Rc &r, const char *label, float32 valeur);
                    void InscrireBouton(int32 id, const Rc &r);

                    nkgui::NkGuiContext           mGuiContext;
                    renderer::NkGuiCanvasBackend  mGuiBackend;
                    float32 mTempsIntro = 0.f;
                    bool mIntroSautee = false, mHistoireAuto = false;
                    float32                       mLastDelta = 1.f / 60.f;
                    NkEcran       mEcran     = NkEcran::NK_HISTOIRE;
                    NkEcran       mEcranPrec = NkEcran::NK_MENU;
                    NkOptions     mOpt;
                    std::unique_ptr<NkSongooTransportLocal> mTransportLocal;
                    std::unique_ptr<NkSongooDecouverteLocale> mDecouverteLocale;
                    char mLanParties[4][16] = {};
                    float32 mLanVues[4] = {};
                    float32 mLanAnnonceTemps = 0.f;
                    bool mLanManuel = false, mLanRechercheActive = false;
                    std::unique_ptr<NkSongooSessionLocal> mSessionLocal;
                    int32 mLanDemande = 0;
                    char mLanAdresse[64] = {};
                    char mLanAdresseLocale[64] = {};
                    char mLanStatut[96] = {};
                    bool mLanActif = false, mLanErreur = false, mLanConnecte = false;
                    float32 mLanAttente = 0.f;
                    int32 mLanTrouEnAttente = -1;
                    NkSongooJoueur mLanJoueur = NkSongooJoueur::NK_J1;
                    NkSongooPartie mPartie;
                    NkSongooPartie mAvantTour;
                    bool mPeutAnnuler = false;
                    bool mCoupHumain  = false;   // le dernier coup joue vient-il du joueur (et non de l'IA) ?
                    bool mAventureActive = false;
                    int32 mNiveauAventure = 1, mPageAventure = 0, mNoteCourante = 0;
                    float32 mDureePartie = 0.f;
                    NkSongooAventure mAventure;
                    uint32 mGenerationSauvegarde = 0;
                    bool mSauvegardeOK = true, mSauvegardeBloquee = false;
                    Semis         mSemis;
                    char          mMsg[64] = {};
                    bool          mMsgAlerte = false;
                    float32       mTemps = 0.f;
                    uint32        mGraineIA = 0x51A7u;
                    NkSongooCalculIA mCalculIA;
                    NkSongooEtatCalcul mAnalyseIA;
                    NkSongooPartie mPositionIA;
                    bool mCalculLance = false;
                    bool mCalculPerime = false;

                    bool          mPleinEcran = false;

                    int32   mChargementEtape = 0;
                    bool    mChargementFini  = false;

                    bool    mBas = false;
                    float32 mPx = 0.f, mPy = 0.f, mBasT = 0.f;
                    int32   mCibleBouton = -1, mCibleTrou = -1, mCibleCurseur = -1;

                    float32 mLarg = 1600.f, mHaut = 900.f;
                    float32 mSafeG = 0.f, mSafeH = 0.f, mSafeD = 0.f, mSafeB = 0.f;
                    // mEchX / mEchY : echelles independantes par axe (affichage adaptatif).
                    // mEch : echelle uniforme, conservee pour rayons / traits / texte.
                    float32 mEchX = 1.f, mEchY = 1.f, mEch = 1.f, mDecX = 0.f, mDecY = 0.f;
                    float32 mEchPolices = 0.f;
                    bool    mPolicesPretes = false;

                    bool           mGuiPret = false;
                    nkgui::NkGuiFont mPol[4];
                    Tex            mTrou[16];
                    Tex            mUi[18];          // images d'interface (voir enum UiId dans SongooJeu.cpp)
                    Tex            mFondPlateau, mMain, mFondMenu;
                    Tex            mParchemin;
                    nkgui::NkGuiFont mPolHistoire;
                    Tex            mLogoRihen;
                    Tex            mImageAventure; // optionnelle : bouton complet avec son texte
                    NkVector<uint8> mRgba;

                    bool                mAudioPret = false;
                    
                    // Les samples restent membres : AudioEngine conserve leur adresse pendant la lecture.
                    audio::AudioSample  mSonDepot, mSonRamasse, mSonTambour;
                    audio::AudioSample  mSonClic, mSonSelection, mSonCapture, mSonErreur, mSonAnnuler;
                    audio::AudioSample  mSonEtoile, mSonVictoire, mSonDefaite, mMusiqueMenu, mMusiquePartie, mMusiqueCredits;
                    audio::AudioHandle  mHVoix, mHMusique;
                    int32               mMusiqueActuelle = 0;
                    float32             mVolumeMusiqueActuel = 0.f, mEssaiMusique = 0.f;
                    float32             mAttenteResultat = 0.f, mAttenteEtoile = 0.f;
                    int32               mEtoilesSonRestantes = 0;
                    bool                mAppEnPause = false;

                    int32   mHisPage = 0;
                    float32 mHisT = 0.f;
                    float32 mHisTaillePolice = 0.f;

                    float32 mCredY = 0.f;

                    // ---- Didacticiel -------------------------------------------------
                    // Le didacticiel reutilise mPartie et mSemis : on met de cote l'etat de
                    // jeu avant d'entrer, et on le restaure en sortant.
                    bool          mTutoActif  = false;
                    int32         mTutoLecon  = 0;
                    bool          mTutoReussi = false;
                    struct NkEtatJeu {
                        NkSongooPartie partie, avant;
                        bool    aventure = false, peutAnnuler = false, coupHumain = false;
                        float32 duree = 0.f;
                        int32   note = 0;
                    };
                    NkEtatJeu     mAvantTuto;

                    // 32 et non 16 : la carte des defis en inscrit 13 a elle seule, et un
                    // depassement ne plantait pas -> le bouton devenait simplement muet.
                    static constexpr int32 kMaxBoutons = 32;
                    Bouton  mBoutons[kMaxBoutons];
                    int32   mNbBoutons = 0;
                    Bouton  mCurseurs[3];
                    int32   mNbCurseurs = 0;
            };

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu