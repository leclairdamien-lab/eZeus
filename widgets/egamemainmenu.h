#ifndef EGAMEMAINMENU_H
#define EGAMEMAINMENU_H

#include "eframedwidget.h"

class eGameBoard;

class eGameMainMenu : public eFramedWidget {
public:
    using eFramedWidget::eFramedWidget;

    using eAction = std::function<void()>;
    void initialize(const eAction& resumeAct,
                    const eAction& saveAct,
                    const eAction& loadAct,
                    const eAction& exitAct);

    // Mod : boutons "Vitesse" et "Son" dans le menu du jeu
    using eGetter = std::function<int()>;
    using eSetter = std::function<void(int)>;
    void addSpeedAndVolume(const eGetter& getSpeed, const eSetter& setSpeed,
                           const int maxSpeed);
};

#endif // EGAMEMAINMENU_H
