#include "etiktokspawner.h"

#include <SDL2/SDL_keyboard.h>
#include <SDL2/SDL_mixer.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "egamedir.h"
#include "erand.h"
#include "eiteratesquare.h"
#include "emessages.h"
#include "einvasionhandler.h"
#include "engine/egameboard.h"
#include "engine/eboardcity.h"
#include "engine/eworldboard.h"
#include "engine/eworldcity.h"
#include "engine/eevent.h"
#include "engine/eeventdata.h"
#include "engine/etile.h"
#include "buildings/ebuilding.h"
#include "buildings/esmallhouse.h"
#include "characters/gods/egod.h"
#include "characters/monsters/emonster.h"
#include "characters/actions/egodattackaction.h"
#include "characters/actions/emonsteraction.h"
#include "audio/emusic.h"

namespace {

// ------------------------------------------------------------------ config

struct eTikTokConfig {
    bool fLoaded = false;
    bool fEnabled = true;

    SDL_Scancode fMonsterKey = SDL_SCANCODE_F5;
    SDL_Scancode fGodKey = SDL_SCANCODE_F6;
    SDL_Scancode fSoldiersKey = SDL_SCANCODE_F7;
    SDL_Scancode fRandomKey = SDL_SCANCODE_F8;
    SDL_Scancode fBanditsKey = SDL_SCANCODE_F12;
    int fBanditsCount = 5;

    SDL_Scancode fVolumeDownKey = SDL_SCANCODE_F9;
    SDL_Scancode fVolumeUpKey = SDL_SCANCODE_F10;
    SDL_Scancode fMuteKey = SDL_SCANCODE_F11;
    int fVolume = 100; // en pourcent

    int fSoldiersCount = 16;

    std::vector<eMonsterType> fMonsters;
    std::vector<eGodType> fGods;
};

eTikTokConfig gConfig;

const std::vector<std::pair<std::string, eGodType>>& godNames() {
    static const std::vector<std::pair<std::string, eGodType>> names = {
        {"aphrodite", eGodType::aphrodite},
        {"apollon", eGodType::apollo},
        {"ares", eGodType::ares},
        {"artemis", eGodType::artemis},
        {"athena", eGodType::athena},
        {"atlas", eGodType::atlas},
        {"demeter", eGodType::demeter},
        {"dionysos", eGodType::dionysus},
        {"hades", eGodType::hades},
        {"hephaistos", eGodType::hephaestus},
        {"hera", eGodType::hera},
        {"hermes", eGodType::hermes},
        {"poseidon", eGodType::poseidon},
        {"zeus", eGodType::zeus}
    };
    return names;
}

// Seulement les monstres terrestres : Kraken et Scylla ont besoin d'eau,
// les satyres sont des suivants de Dionysos.
const std::vector<std::pair<std::string, eMonsterType>>& monsterNames() {
    static const std::vector<std::pair<std::string, eMonsterType>> names = {
        {"sanglier", eMonsterType::calydonianBoar},
        {"cerbere", eMonsterType::cerberus},
        {"chimere", eMonsterType::chimera},
        {"cyclope", eMonsterType::cyclops},
        {"dragon", eMonsterType::dragon},
        {"echidna", eMonsterType::echidna},
        {"harpies", eMonsterType::harpies},
        {"hector", eMonsterType::hector},
        {"hydre", eMonsterType::hydra},
        {"menades", eMonsterType::maenads},
        {"meduse", eMonsterType::medusa},
        {"minotaure", eMonsterType::minotaur},
        {"sphinx", eMonsterType::sphinx},
        {"talos", eMonsterType::talos}
    };
    return names;
}

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n\"");
    if(b == std::string::npos) return "";
    const auto e = s.find_last_not_of(" \t\r\n\"");
    return s.substr(b, e - b + 1);
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::vector<std::string> splitList(const std::string& s) {
    std::vector<std::string> result;
    std::stringstream ss(s);
    std::string item;
    while(std::getline(ss, item, ',')) {
        item = lower(trim(item));
        if(!item.empty()) result.push_back(item);
    }
    return result;
}

SDL_Scancode parseKey(const std::string& value, const SDL_Scancode def) {
    const auto v = trim(value);
    if(v.empty()) return def;
    if(lower(v) == "aucune" || lower(v) == "none") {
        return SDL_SCANCODE_UNKNOWN;
    }
    const auto sc = SDL_GetScancodeFromName(v.c_str());
    if(sc == SDL_SCANCODE_UNKNOWN) {
        printf("[TikTok mod] Touche inconnue : %s\n", v.c_str());
        return def;
    }
    return sc;
}

void writeDefaultConfig(const std::string& path) {
    std::ofstream f(path);
    if(!f.good()) return;
    f << "# ============================================================\n"
         "#  Mod TikTok Live pour eZeus\n"
         "#  Chaque touche fait apparaitre quelque chose dans la ville\n"
         "#  affichee. Associe ces touches a tes cadeaux dans TikFinity\n"
         "#  (ou Tik360) avec l'action \"appuyer sur une touche\".\n"
         "#\n"
         "#  Noms de touches possibles : F5 ... F12, A ... Z, 0 ... 9,\n"
         "#  \"Keypad 1\" ... \"Keypad 9\", Insert, Home, End, \"Page Up\",\n"
         "#  ou \"aucune\" pour desactiver une action.\n"
         "#  Evite F1-F4, P, R, les fleches, +, - et Echap : le jeu\n"
         "#  les utilise deja.\n"
         "# ============================================================\n"
         "\n"
         "actif = oui\n"
         "\n"
         "touche_monstre = F5\n"
         "touche_dieu = F6\n"
         "touche_soldats = F7\n"
         "touche_aleatoire = F8\n"
         "touche_bandits = F12\n"
         "\n"
         "# Volume du jeu (musique + bruitages)\n"
         "touche_son_moins = F9\n"
         "touche_son_plus = F10\n"
         "touche_son_couper = F11\n"
         "# Volume au demarrage, de 0 a 100\n"
         "volume = 100\n"
         "\n"
         "# Nombre de soldats ennemis a chaque cadeau\n"
         "nombre_soldats = 16\n"
         "\n"
         "# Nombre de bandits (citoyens mecontents) a chaque cadeau\n"
         "nombre_bandits = 5\n"
         "\n"
         "# Monstres possibles (enleve ceux que tu ne veux pas) :\n"
         "monstres = sanglier, cerbere, chimere, cyclope, dragon, echidna, "
         "harpies, hector, hydre, menades, meduse, minotaure, sphinx, talos\n"
         "\n"
         "# Dieux possibles (enleve ceux que tu ne veux pas) :\n"
         "dieux = aphrodite, apollon, ares, artemis, athena, atlas, demeter, "
         "dionysos, hades, hephaistos, hera, hermes, poseidon, zeus\n";
}

void fillDefaults() {
    if(gConfig.fMonsters.empty()) {
        for(const auto& m : monsterNames()) {
            gConfig.fMonsters.push_back(m.second);
        }
    }
    if(gConfig.fGods.empty()) {
        for(const auto& g : godNames()) {
            gConfig.fGods.push_back(g.second);
        }
    }
}

// ----------------------------------------------------------------- helpers

bool tileUsable(eTile* const t, const eCityId cid) {
    if(!t) return false;
    if(t->cityId() != cid) return false;
    if(t->hasWater()) return false;
    return t->walkableTerrain();
}

// Case au hasard, sur la terre ferme, dans la ville.
eTile* randomTileInCity(eGameBoard& board, const eCityId cid) {
    const auto r = board.boardCityTileBRect(cid);
    if(r.w <= 0 || r.h <= 0) return nullptr;
    for(int i = 0; i < 500; i++) {
        const int x = r.x + eRand::rand() % r.w;
        const int y = r.y + eRand::rand() % r.h;
        const auto t = board.dtile(x, y);
        if(tileUsable(t, cid)) return t;
    }
    return nullptr;
}

eTile* randomBannerTile(eGameBoard& board, const eCityId cid,
                        const bool monster) {
    std::vector<eTile*> tiles;
    for(int id = 0; id < 16; id++) {
        const auto t = monster ? board.monsterTile(cid, id) :
                                 board.landInvasionTile(cid, id);
        if(t && t->cityId() == cid) tiles.push_back(t);
    }
    if(tiles.empty()) return nullptr;
    return tiles[eRand::rand() % tiles.size()];
}

} // namespace

// -------------------------------------------------------------------- API

void eTikTokSpawner::loadConfig() {
    if(gConfig.fLoaded) return;
    gConfig.fLoaded = true;

    const auto path = eGameDir::exeDir() + "../tiktok_mod.txt";
    std::ifstream f(path);
    if(!f.good()) {
        writeDefaultConfig(path);
        fillDefaults();
        printf("[TikTok mod] Configuration par defaut creee : %s\n",
               path.c_str());
        return;
    }

    std::map<std::string, std::string> values;
    std::string line;
    while(std::getline(f, line)) {
        const auto t = trim(line);
        if(t.empty() || t.front() == '#' || t.front() == ';') continue;
        const auto eq = t.find('=');
        if(eq == std::string::npos) continue;
        const auto key = lower(trim(t.substr(0, eq)));
        const auto value = trim(t.substr(eq + 1));
        values[key] = value;
    }

    const auto actif = lower(values["actif"]);
    gConfig.fEnabled = !(actif == "non" || actif == "no" ||
                         actif == "false" || actif == "0");

    gConfig.fMonsterKey = parseKey(values["touche_monstre"],
                                   gConfig.fMonsterKey);
    gConfig.fGodKey = parseKey(values["touche_dieu"],
                               gConfig.fGodKey);
    gConfig.fSoldiersKey = parseKey(values["touche_soldats"],
                                    gConfig.fSoldiersKey);
    gConfig.fRandomKey = parseKey(values["touche_aleatoire"],
                                  gConfig.fRandomKey);

    gConfig.fBanditsKey = parseKey(values["touche_bandits"],
                                   gConfig.fBanditsKey);
    const auto nb = trim(values["nombre_bandits"]);
    if(!nb.empty()) {
        try {
            gConfig.fBanditsCount = std::clamp(std::stoi(nb), 1, 50);
        } catch(...) {}
    }

    gConfig.fVolumeDownKey = parseKey(values["touche_son_moins"],
                                      gConfig.fVolumeDownKey);
    gConfig.fVolumeUpKey = parseKey(values["touche_son_plus"],
                                    gConfig.fVolumeUpKey);
    gConfig.fMuteKey = parseKey(values["touche_son_couper"],
                                gConfig.fMuteKey);
    const auto v = trim(values["volume"]);
    if(!v.empty()) {
        try {
            gConfig.fVolume = std::clamp(std::stoi(v), 0, 100);
        } catch(...) {}
    }

    const auto n = trim(values["nombre_soldats"]);
    if(!n.empty()) {
        try {
            gConfig.fSoldiersCount = std::clamp(std::stoi(n), 1, 200);
        } catch(...) {}
    }

    for(const auto& name : splitList(values["monstres"])) {
        for(const auto& m : monsterNames()) {
            if(m.first == name) gConfig.fMonsters.push_back(m.second);
        }
    }
    for(const auto& name : splitList(values["dieux"])) {
        for(const auto& g : godNames()) {
            if(g.first == name) gConfig.fGods.push_back(g.second);
        }
    }
    fillDefaults();
}

namespace {
bool gMuted = false;
bool gVolumeApplied = false;

void applyVolume() {
    const int v = gMuted ? 0 : gConfig.fVolume;
    const int mix = v*MIX_MAX_VOLUME/100;
    Mix_MasterVolume(mix);
    Mix_VolumeMusic(mix);
}
}

bool eTikTokSpawner::handleVolumeKey(const SDL_Scancode key) {
    loadConfig();
    if(!gVolumeApplied) {
        gVolumeApplied = true;
        applyVolume();
    }
    if(key == SDL_SCANCODE_UNKNOWN) return false;
    if(key == gConfig.fVolumeDownKey) {
        gMuted = false;
        gConfig.fVolume = std::max(0, gConfig.fVolume - 10);
    } else if(key == gConfig.fVolumeUpKey) {
        gMuted = false;
        gConfig.fVolume = std::min(100, gConfig.fVolume + 10);
    } else if(key == gConfig.fMuteKey) {
        gMuted = !gMuted;
    } else {
        return false;
    }
    applyVolume();
    printf("[TikTok mod] Volume : %d%%%s\n", gConfig.fVolume,
           gMuted ? " (coupe)" : "");
    return true;
}

bool eTikTokSpawner::handleKey(const SDL_Scancode key,
                               eGameBoard& board,
                               const eCityId cid) {
    loadConfig();
    if(!gConfig.fEnabled) return false;
    if(key == SDL_SCANCODE_UNKNOWN) return false;

    if(!board.boardCityWithId(cid)) return false;

    if(key == gConfig.fMonsterKey) {
        board.waitUntilFinished();
        spawnMonster(board, cid);
        return true;
    } else if(key == gConfig.fGodKey) {
        board.waitUntilFinished();
        spawnGod(board, cid);
        return true;
    } else if(key == gConfig.fSoldiersKey) {
        board.waitUntilFinished();
        spawnSoldiers(board, cid);
        return true;
    } else if(key == gConfig.fBanditsKey) {
        board.waitUntilFinished();
        spawnBandits(board, cid);
        return true;
    } else if(key == gConfig.fRandomKey) {
        board.waitUntilFinished();
        switch(eRand::rand() % 4) {
        case 0: spawnMonster(board, cid); break;
        case 1: spawnGod(board, cid); break;
        case 2: spawnBandits(board, cid); break;
        default: spawnSoldiers(board, cid); break;
        }
        return true;
    }
    return false;
}

bool eTikTokSpawner::spawnMonster(eGameBoard& board, const eCityId cid) {
    loadConfig();
    if(gConfig.fMonsters.empty()) return false;
    const auto type = gConfig.fMonsters[eRand::rand() %
                                        gConfig.fMonsters.size()];

    eTile* tile = randomBannerTile(board, cid, true);
    if(!tile) tile = randomTileInCity(board, cid);
    if(!tile) return false;

    const auto monster = eMonster::sCreateMonster(type, board);
    board.registerMonster(cid, monster.get());
    monster->setOnCityId(cid);
    monster->setCityId(eCityId::neutralAggresive);

    const auto a = e::make_shared<eMonsterAction>(monster.get());
    a->setAggressivness(eMonsterAggressivness::aggressive);
    monster->setAction(a);

    // Meme placement que les vraies invasions de monstres : on cherche
    // une case libre autour du point choisi.
    const int tx = tile->x();
    const int ty = tile->y();
    const auto place = [&board, &monster, tx, ty, cid](
                       const int dx, const int dy) {
        const auto t = board.tile(tx + dx, ty + dy);
        if(!t) return false;
        if(t->cityId() != cid) return false;
        if(t->hasWater()) return false;
        if(const auto ub = t->underBuilding()) {
            const auto bt = ub->type();
            if(!eBuilding::sWalkableBuilding(bt)) {
                if(eBuilding::sAttackable(bt)) {
                    ub->collapse();
                } else {
                    return false;
                }
            }
        }
        monster->changeTile(t);
        return true;
    };
    for(int k = 0; k < 30 && !monster->tile(); k++) {
        eIterateSquare::iterateSquare(k, place);
    }
    if(!monster->tile()) {
        board.unregisterMonster(cid, monster.get());
        monster->kill();
        return false;
    }
    a->increment(1);

    // Message "un monstre attaque" + autorisation de construire le
    // pavillon du heros capable de le tuer.
    eEventData ed(cid);
    ed.fChar = monster.get();
    ed.fTile = monster->tile();
    ed.fMonster = type;
    board.event(eEvent::monsterInvasion, ed);

    const auto& inst = eMessages::instance;
    if(const auto gm = inst.monsterMessages(type)) {
        const auto heroType = eMonster::sSlayer(type);
        board.allowHero(cid, heroType, gm->fToSlainReason);
    }
    return true;
}

bool eTikTokSpawner::spawnGod(eGameBoard& board, const eCityId cid) {
    loadConfig();
    if(gConfig.fGods.empty()) return false;
    const auto type = gConfig.fGods[eRand::rand() % gConfig.fGods.size()];

    eGod::sLoadTextures(type);
    const auto god = eGod::sCreateGod(type, board);
    if(!god) return false;
    god->setOnCityId(cid);
    god->setCityId(eCityId::neutralAggresive);

    // L'action d'attaque place elle-meme le dieu au hasard sur la carte.
    const auto a = e::make_shared<eGodAttackAction>(god.get());
    god->setAttitude(eGodAttitude::hostile);
    god->setAction(a);
    a->increment(1);
    if(!god->tile()) return false;

    eEventData ed(cid);
    ed.fChar = god.get();
    ed.fTile = god->tile();
    ed.fGod = type;
    board.registerAttackingGod(cid, god.get());
    board.event(eEvent::godInvasion, ed);
    return true;
}

bool eTikTokSpawner::spawnSoldiers(eGameBoard& board, const eCityId cid) {
    loadConfig();

    // On cherche une cite ennemie dans le monde pour "envoyer" l'armee.
    const auto& cities = board.world().cities();
    const auto myTid = board.cityIdToTeamId(cid);
    std::vector<stdsptr<eWorldCity>> enemies;
    std::vector<stdsptr<eWorldCity>> others;
    for(const auto& c : cities) {
        if(!c) continue;
        const auto ccid = c->cityId();
        if(ccid == cid) continue;
        if(board.boardCityWithId(ccid)) continue; // cite sur la carte
        const auto nat = c->nationality();
        if(nat == eNationality::centaur ||
           nat == eNationality::phoenician) {
            others.push_back(c);
            continue;
        }
        const auto ctid = board.cityIdToTeamId(ccid);
        if(eTeamIdHelpers::isEnemy(myTid, ctid)) {
            enemies.push_back(c);
        } else {
            others.push_back(c);
        }
    }
    const auto& pool = enemies.empty() ? others : enemies;
    if(pool.empty()) {
        printf("[TikTok mod] Aucune cite etrangere pour envoyer des soldats\n");
        return false;
    }
    const auto city = pool[eRand::rand() % pool.size()];

    eTile* tile = randomBannerTile(board, cid, false);
    if(!tile) tile = randomTileInCity(board, cid);
    if(!tile) return false;

    const int total = gConfig.fSoldiersCount;
    int cavalry = total/4;
    int archers = total/4;
    int infantry = total - cavalry - archers;

    // Ces peuples n'ont pas d'infanterie : on la remplace.
    const auto nat = city->nationality();
    if(nat == eNationality::centaur || nat == eNationality::phoenician) {
        cavalry += infantry/2;
        archers += infantry - infantry/2;
        infantry = 0;
    }

    // Le gestionnaire d'invasion se supprime tout seul quand l'armee
    // est vaincue ou repart.
    const auto h = new eInvasionHandler(board, cid, city, nullptr);
    h->initializeLandInvasion(tile, infantry, cavalry, archers);
    eMusic::playRandomBattleMusic();
    return true;
}

bool eTikTokSpawner::spawnBandits(eGameBoard& board, const eCityId cid) {
    loadConfig();
    const auto bs = board.buildings(cid, eBuildingType::commonHouse);
    std::vector<eSmallHouse*> houses;
    for(const auto b : bs) {
        const auto h = dynamic_cast<eSmallHouse*>(b);
        if(!h) continue;
        if(h->people() <= 0) continue;
        houses.push_back(h);
    }
    if(houses.empty()) {
        printf("[TikTok mod] Aucune maison habitee pour les bandits\n");
        return false;
    }
    eRand::randomShuffle(houses);
    const int n = std::min<int>(gConfig.fBanditsCount, houses.size());
    for(int i = 0; i < n; i++) {
        houses[i]->spawnBandit();
    }
    return true;
}

int eTikTokSpawner::volume() {
    loadConfig();
    return gConfig.fVolume;
}

bool eTikTokSpawner::muted() {
    return gMuted;
}

void eTikTokSpawner::setVolume(const int v) {
    loadConfig();
    gConfig.fVolume = std::clamp(v, 0, 100);
    gMuted = false;
    applyVolume();
}

void eTikTokSpawner::setMuted(const bool m) {
    gMuted = m;
    applyVolume();
}
