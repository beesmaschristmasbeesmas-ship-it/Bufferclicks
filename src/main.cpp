#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>

using namespace geode::prelude;

// Buffer de clics: si tocas ANTES de tiempo (en el aire) y sueltas rapido,
// el mod mantiene el boton presionado un momento. Asi el juego usa tu clic
// al aterrizar o al tocar un orbe. Solo cubo, bola y arana.

struct Pending {
    bool early = false;    // el toque empezo en el aire
    bool holding = false;  // estamos retrasando el soltar
    bool landed = false;   // el jugador ya aterrizo
    int ticks = 0;         // pasos de fisica que quedan
};

static bool supportedMode(PlayerObject* p) {
    return p && !p->m_isShip && !p->m_isBird && !p->m_isDart
        && !p->m_isRobot && !p->m_isSwing;
}

class $modify(BufferLayer, GJBaseGameLayer) {
    struct Fields {
        Pending p1;
        Pending p2;
    };

    Pending& stateFor(bool isPlayer1) {
        return isPlayer1 ? m_fields->p1 : m_fields->p2;
    }

    PlayerObject* playerFor(bool isPlayer1) {
        return isPlayer1 ? m_player1 : m_player2;
    }

    void releaseNow(bool isPlayer1) {
        auto& s = stateFor(isPlayer1);
        if (!s.holding) return;
        s.holding = false;
        s.landed = false;
        GJBaseGameLayer::handleButton(false, 1, isPlayer1);
    }

    void clearBuffer() {
        releaseNow(true);
        releaseNow(false);
        m_fields->p1 = Pending{};
        m_fields->p2 = Pending{};
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        // 1 = boton de salto
        if (button != 1) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        auto& s = stateFor(isPlayer1);
        auto player = playerFor(isPlayer1);
        int ms = static_cast<int>(Mod::get()->getSettingValue
