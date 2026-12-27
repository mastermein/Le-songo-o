#include "Songoo/SongooDecouverteLocale.h"
#include "Songoo/SongooTransportLocal.h"
#include "Songoo/SongooSessionLocal.h"
#include <chrono>
#include <thread>
#include <iostream>
#include <cstring>
using namespace nkentseu; using namespace nkentseu::jeux::songoo;
int attendre(NkSongooTransportLocal &t, uint8 *buf) {
 auto limite=std::chrono::steady_clock::now()+std::chrono::seconds(8); int n;
 while((n=t.Recevoir(buf,39))==0 && std::chrono::steady_clock::now()<limite) std::this_thread::sleep_for(std::chrono::milliseconds(5));
 return n;
}
int main(){
 NkSongooDecouverteLocale recherche, annonce;
 if (!recherche.DemarrerRecherche() || !annonce.DemarrerAnnonce() || !annonce.Annoncer()) return 10;
 char ip[16] = {}; int detection = 0;
 for (int i = 0; i < 300 && detection == 0; ++i) { detection = recherche.Recevoir(ip, sizeof ip); if (!detection) std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
 if (detection != 1) { std::cerr << "decouverte echouee\n"; return 11; }
 std::cout << "Decouverte reussie " << ip << "\n";
 recherche.Arreter(); annonce.Arreter();
 NkSongooTransportLocal serveur,client;
 if(!serveur.Heberger(28371) || !client.Rejoindre(ip,28371)){std::cerr<<"initialisation impossible\n";return 1;}
 char adresse[64] = {};
 if (serveur.AdresseLocale(adresse, sizeof adresse)) std::cout << "Adresse hote detectee : " << adresse << "\n";
 else std::cout << "Adresse hote non detectee sur cet environnement\n";
 auto limite=std::chrono::steady_clock::now()+std::chrono::seconds(12);
 while((serveur.Etat()!=NkEtatTransportLocal::Connecte || client.Etat()!=NkEtatTransportLocal::Connecte) && std::chrono::steady_clock::now()<limite) std::this_thread::sleep_for(std::chrono::milliseconds(10));
 if(serveur.Etat()!=NkEtatTransportLocal::Connecte || client.Etat()!=NkEtatTransportLocal::Connecte){std::cerr<<"connexion timeout\n"; return 2;}
 NkSongooSessionLocal a(NkSongooJoueur::NK_J1),b(NkSongooJoueur::NK_J2); uint8 msg[39],buf[39],ack[9]; uint32 graine=19;
 for (int tour=0; tour<1000 && !a.Partie().EstFinie(); ++tour) {
  bool j1=a.Partie().Trait()==NkSongooJoueur::NK_J1;
  auto &joueur=j1?a:b; auto &autre=j1?b:a; auto &dep=j1?serveur:client; auto &arr=j1?client:serveur;
  int coups[14],n=0;for(int i=0;i<14;++i) if(joueur.Partie().CoupLegal(i)) coups[n++]=i;
  if(!n) return 3; graine=graine*1664525u+1013904223u; int trou=coups[(graine>>16)%n];
  if(!joueur.Preparer(trou,msg,39) || !dep.Envoyer(msg,39)) return 4;
  int taille=attendre(arr,buf);
  if(taille!=39 || !autre.Recevoir(buf,taille,ack,9) || !arr.Envoyer(ack,9)){std::cerr<<"coup echoue au tour "<<tour<<" taille "<<taille<<"\n";return 5;}
  taille=attendre(dep,buf);
  if(taille!=9 || !joueur.Confirmer(buf,taille)){std::cerr<<"confirmation echouee au tour "<<tour<<" taille "<<taille<<"\n";return 6;}
  uint8 x[27],y[27]; NkSongooEncoderEtat(a.Partie(),x,27); NkSongooEncoderEtat(b.Partie(),y,27);
  if(std::memcmp(x,y,27)){std::cerr<<"divergence au tour "<<tour<<"\n";return 7;}
 }
 if(!a.Partie().EstFinie() || !b.Partie().EstFinie()) return 8;
 std::cout<<"Test UDP loopback : partie complete, confirmations et etats identiques : "<<a.Numero()<<" coups OK\n";
}
