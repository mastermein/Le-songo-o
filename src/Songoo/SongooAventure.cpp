#include "Songoo/SongooAventure.h"
namespace nkentseu { namespace jeux { namespace songoo {
namespace {
    uint32 Somme(const char *p, int32 n) noexcept {
        uint32 h = 2166136261u;
        for (int32 i=0; i<n; ++i) { h ^= (uint8)p[i]; h *= 16777619u; }
        return h;
    }
    void Hex(uint32 n, char *s) noexcept {
        static const char h[] = "0123456789ABCDEF";
        for (int32 i=7; i>=0; --i) { s[i] = h[n & 15u]; n >>= 4; }
    }
    bool LireHex(const char *s, uint32 &v) noexcept {
        v = 0;
        for (int32 i=0; i<8; ++i) {
            const char c=s[i];
            if (c >= '0' && c <= '9') { v = (v << 4) | (uint32)(c-'0'); }
            else if (c >= 'A' && c <= 'F') { v = (v << 4) | (uint32)(c-'A'+10); }
            else { return false; }
        }
        return true;
    }
}
void NkSongooAventure::Effacer() noexcept { 
    for (int32 i=0; i<NB_NIVEAUX; ++i) { 
        mNotes[i]=0; 
    } 
}
int32 NkSongooAventure::Etoiles(int32 n) const noexcept { return n>=1 && n<=NB_NIVEAUX ? mNotes[n-1] : 0; }
int32 NkSongooAventure::DernierDebloque() const noexcept {
    for (int32 i=0; i<NB_NIVEAUX; ++i) { if (!mNotes[i]) { return i+1; } }
    return NB_NIVEAUX;
}
int32 NkSongooAventure::TotalEtoiles() const noexcept {
    int32 total=0; 
    for (int32 i=0; i<NB_NIVEAUX; ++i) { 
        total += mNotes[i]; 
    } 
    return total;
}

//Niveau de L'IA en fonction de la progression dans l"Histoire
int32 NkSongooAventure::NiveauIA(int32 n) noexcept {
    if (n<1) { n=1; }
    if (n>NB_NIVEAUX) { n=NB_NIVEAUX; }
    // Six paliers au lieu de cinq : on a ajoute un palier DEBUTANT (niveau 0) pour que
    // l'entree de l'aventure soit reellement accessible, sans pour autant rabaisser le
    // niveau 5 qui reste reserve aux vingt derniers defis.
    //   1..10   -> 0  debutant (le temps d'apprendre : parties gagnables)
    //  11..30   -> 1  facile        31..50 -> 2  intermediaire
    //  51..70   -> 3  avance        71..90 -> 4  difficile
    //  91..100  -> 5  expert
    // Dix defis d'apprentissage, puis des paliers de vingt : le debut est accessible
    // sans que les vingt derniers defis perdent leur difficulte.
    if (n<=10)  { return 0; }
    if (n<=30)  { return 1; }
    if (n<=50)  { return 2; }
    if (n<=70)  { return 3; }
    if (n<=90)  { return 4; }
    return 5;
}
int32 NkSongooAventure::Note(float32 secondes, bool victoire) noexcept {
    if (!victoire) return 0;
    if (secondes < 0.f) secondes=0.f;
    return secondes < 1200.f ? 3 : (secondes < 1500.f ? 2 : 1);
}
bool NkSongooAventure::EnregistrerVictoire(int32 n, float32 s) noexcept {
    if (n<1 || n>NB_NIVEAUX || n>DernierDebloque()) return false;
    const int32 score=Note(s,true);
    if (score<=mNotes[n-1]) return false;
    mNotes[n-1]=(uint8)score; return true;
}
void NkSongooAventure::Encoder(char *out, uint32 gen) const noexcept {
    if (!out) return;
    out[0]='S';out[1]='G';out[2]='A';out[3]='1'; Hex(gen,out+4);
    for(int32 i=0;i<NB_NIVEAUX;++i) out[12+i]=(char)('0'+mNotes[i]);
    Hex(Somme(out,112),out+112); out[120]=0;
}
bool NkSongooAventure::Decoder(const char *s, uint32 &gen) noexcept {
    if (!s) return false;
    // Verifier la longueur AVANT toute lecture a position fixe.
    int32 n=0; while(n<TAILLE_SAUVE && s[n]) ++n;
    if(n!=120 || s[0]!='S'||s[1]!='G'||s[2]!='A'||s[3]!='1') return false;
    uint32 numero=0, somme=0;
    if(!LireHex(s+4,numero)||!LireHex(s+112,somme)||somme!=Somme(s,112)) return false;
    bool trou=false;
    for(int32 i=0;i<NB_NIVEAUX;++i) {
        if(s[12+i]<'0'||s[12+i]>'3') return false;
        if(s[12+i]=='0') trou=true; else if(trou) return false;
    }
    for(int32 i=0;i<NB_NIVEAUX;++i) mNotes[i]=(uint8)(s[12+i]-'0');
    gen=numero; return true;
}
}}}
