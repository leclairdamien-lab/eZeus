#ifndef ETIKTOKSPAWNER_H
#define ETIKTOKSPAWNER_H

// ---------------------------------------------------------------------------
// Mod "TikTok Live" pour eZeus
//
// Quand une touche configuree est pressee (par exemple envoyee par
// TikFinity / Tik360 quand un spectateur offre un cadeau), le jeu fait
// apparaitre dans la ville affichee :
//   - un monstre aleatoire,
//   - un dieu hostile aleatoire,
//   - une armee ennemie,
//   - ou l'un des trois au hasard.
//
// Les touches se reglent dans le fichier "tiktok_mod.txt", place a cote de
// settings.txt (cree automatiquement au premier lancement).
// ---------------------------------------------------------------------------

#include <SDL2/SDL_scancode.h>

class eGameBoard;
enum class eCityId;

namespace eTikTokSpawner {
    // Lit (ou cree) le fichier de configuration. Appele une seule fois.
    void loadConfig();

    // Renvoie true si la touche correspond a une action du mod
    // (l'action est alors executee).
    bool handleKey(const SDL_Scancode key,
                   eGameBoard& board,
                   const eCityId cid);

    // Touches de volume (son du jeu) : renvoie true si gerée.
    bool handleVolumeKey(const SDL_Scancode key);

    bool spawnMonster(eGameBoard& board, const eCityId cid);
    bool spawnGod(eGameBoard& board, const eCityId cid);
    bool spawnSoldiers(eGameBoard& board, const eCityId cid);
    bool spawnBandits(eGameBoard& board, const eCityId cid);

    // Volume (0-100) et coupure du son, pour le menu du jeu
    int volume();
    bool muted();
    void setVolume(const int v);
    void setMuted(const bool m);
}

#endif // ETIKTOKSPAWNER_H
