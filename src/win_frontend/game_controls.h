#pragma once
#include "space_invaders/io.h"
namespace Desktop {
struct GameControls {
    bool left, right, fire, coin, onePlayer, twoPlayers;
};
inline void applyControls(const GameControls& keys) {
    const uint8_t movement =
        (keys.left ? 0x20 : 0) | (keys.right ? 0x40 : 0) | (keys.fire ? 0x10 : 0);
    // Both players share physical controls; preserve DIP and fixed bits.
    i8080::clearInputPort(1, 0x77);
    i8080::clearInputPort(2, 0x70);
    i8080::writeInputPort(1, movement | (keys.coin ? 0x01 : 0) | (keys.onePlayer ? 0x04 : 0) |
                                 (keys.twoPlayers ? 0x02 : 0));
    i8080::writeInputPort(2, movement);
}
} // namespace Desktop
