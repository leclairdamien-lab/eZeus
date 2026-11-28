#include "egamemainmenu.h"

#include "eframedbutton.h"

#include "elanguage.h"

#include "engine/egameboard.h"
#include "fileIO/ewritestream.h"
#include "etiktokspawner.h"

#include <string>
#include <memory>

void eGameMainMenu::initialize(const eAction& resumeAct,
                               const eAction& saveAct,
                               const eAction& loadAct,
                               const eAction& exitAct) {
    setType(eFrameType::message);

    const auto resButt = new eFramedButton(window());
    resButt->setUnderline(false);
    resButt->setText(eLanguage::text("resume_game"));
    resButt->fitContent();
    resButt->setPressAction(resumeAct);
    addWidget(resButt);
    resButt->align(eAlignment::hcenter);

    const auto saveButt = new eFramedButton(window());
    saveButt->setUnderline(false);
    saveButt->setText(eLanguage::zeusText(1, 4));
    saveButt->fitContent();
    saveButt->setPressAction(saveAct);
    addWidget(saveButt);
    saveButt->align(eAlignment::hcenter);

    const auto loadButt = new eFramedButton(window());
    loadButt->setUnderline(false);
    loadButt->setText(eLanguage::zeusText(1, 3));
    loadButt->fitContent();
    loadButt->setPressAction(loadAct);
    addWidget(loadButt);
    loadButt->align(eAlignment::hcenter);

    const auto exitButt = new eFramedButton(window());
    exitButt->setUnderline(false);
    exitButt->setText(eLanguage::zeusText(1, 5));
    exitButt->fitContent();
    exitButt->setPressAction(exitAct);
    addWidget(exitButt);
    exitButt->align(eAlignment::hcenter);

    layoutVertically();
}

namespace {
std::string speedText(const int id) {
    static const char* names[] = {"tres lente", "normale", "rapide",
                                  "tres rapide", "ultra", "maximum"};
    const int n = sizeof(names)/sizeof(names[0]);
    const char* name = (id >= 0 && id < n) ? names[id] : "?";
    return std::string("Vitesse : ") + name;
}

std::string volumeText() {
    if(eTikTokSpawner::muted()) return "Son : coupe";
    return "Son : " + std::to_string(eTikTokSpawner::volume()) + "%";
}
}

void eGameMainMenu::addSpeedAndVolume(const eGetter& getSpeed,
                                      const eSetter& setSpeed,
                                      const int maxSpeed) {
    const auto speedButt = new eFramedButton(window());
    speedButt->setUnderline(false);
    speedButt->setText(speedText(5));
    speedButt->fitContent();
    speedButt->setText(speedText(getSpeed()));
    speedButt->setPressAction([speedButt, getSpeed, setSpeed, maxSpeed]() {
        int id = getSpeed() + 1;
        if(id > maxSpeed) id = 0;
        setSpeed(id);
        speedButt->setText(speedText(getSpeed()));
    });
    addWidget(speedButt);
    speedButt->align(eAlignment::hcenter);

    const auto volButt = new eFramedButton(window());
    volButt->setUnderline(false);
    volButt->setText("Son : 100%");
    volButt->fitContent();
    volButt->setText(volumeText());
    volButt->setPressAction([volButt]() {
        // 100 -> 75 -> 50 -> 25 -> coupe -> 100
        if(eTikTokSpawner::muted()) {
            eTikTokSpawner::setVolume(100);
        } else {
            const int v = eTikTokSpawner::volume();
            if(v <= 25) {
                eTikTokSpawner::setMuted(true);
            } else {
                eTikTokSpawner::setVolume(((v - 1)/25)*25);
            }
        }
        volButt->setText(volumeText());
    });
    addWidget(volButt);
    volButt->align(eAlignment::hcenter);

    layoutVertically();
}
