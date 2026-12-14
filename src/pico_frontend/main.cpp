#include "emulator.h"
#include "framebuffer.h"
#include "video.h"
#include "runtime_stats.h"
#include "invaders_rom.h"
#include "space_invaders/io.h"
#include "pico/stdlib.h"
#include <algorithm>
#include <array>
#include <cstdio>

namespace {
constexpr std::array<uint, 3> buttons{31, 32, 39}; // left, fire, right; active low
uint8_t rawButtons = 0, stableButtons = 0, candidateButtons = 0;
uint64_t candidateSince = 0, coinUntil = 0, startUntil = 0;
uint64_t serialLeftUntil = 0, serialRightUntil = 0, serialFireUntil = 0;

void setInput(uint8_t mask, bool pressed) {
    if (pressed)
        i8080::writeInputPort(1, mask);
    else
        i8080::clearInputPort(1, mask);
}
void updateInput(uint64_t now) {
    uint8_t raw = 0;
    for (unsigned i = 0; i < buttons.size(); ++i)
        if (!gpio_get(buttons[i]))
            raw |= uint8_t(1u << i);
    rawButtons = raw;
    const auto previousButtons = stableButtons;
    if (raw != candidateButtons) {
        candidateButtons = raw;
        candidateSince = now;
    }
    if (now - candidateSince >= 20000 && stableButtons != candidateButtons) {
        stableButtons = candidateButtons;
        if (stableButtons == 0x5)
            coinUntil = now + 150000; // left + right
        if (stableButtons == 0x7)
            startUntil = now + 150000; // all three
    }
    // Optional USB serial controls, useful before wiring additional buttons.
    for (int i = 0; i < 16; ++i) {
        const int ch = getchar_timeout_us(0);
        if (ch == PICO_ERROR_TIMEOUT)
            break;
        switch (ch) {
        case 'c':
            coinUntil = now + 150000;
            break;
        case '1':
            startUntil = now + 150000;
            break;
        case 'a':
            serialLeftUntil = now + 150000;
            break;
        case 'd':
            serialRightUntil = now + 150000;
            break;
        case ' ':
            serialFireUntil = now + 150000;
            break;
        }
    }
    const bool chord = (stableButtons & 0x5) == 0x5;
    setInput(0x01, now < coinUntil);
    setInput(0x04, now < startUntil);
    setInput(0x10, (!chord && (stableButtons & 0x2)) || now < serialFireUntil);
    setInput(0x20, (!chord && (stableButtons & 0x1)) || now < serialLeftUntil);
    setInput(0x40, (!chord && (stableButtons & 0x4)) || now < serialRightUntil);
    static uint8_t previousPort = 0;
    const auto port = i8080::readInputPort(1);
    if (previousButtons != stableButtons || port != previousPort) {
        std::printf("[Invaders input] raw/stable=%u/%u port1=%02x coin=%u start=%u left=%u fire=%u "
                    "right=%u\n",
                    unsigned(rawButtons), unsigned(stableButtons), unsigned(port),
                    unsigned(bool(port & 0x01)), unsigned(bool(port & 0x04)),
                    unsigned(bool(port & 0x20)), unsigned(bool(port & 0x10)),
                    unsigned(bool(port & 0x40)));
        previousPort = port;
    }
}
} // namespace

int main() {
    stdio_init_all(); // USB diagnostics and automatic picotool reboot support.
    std::printf("Space Invaders RP2350 starting\n");
    for (uint pin : buttons) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }
    PicoFrontend::initialize(invaders_rom);
    auto pixels = PicoFrontend::videoFramebuffer();
    std::fill(pixels.begin(), pixels.end(), uint8_t{0});
    PicoFrontend::startVideo(); // HSTX DMA interrupts run on core 1.
    uint64_t origin = time_us_64();
    PicoFrontend::RuntimeStats stats;
    uint64_t workUs = 0;
    uint64_t tick = 0;
    uint32_t overruns = 0;
    while (true) {
        const auto workStart = time_us_64();
        updateInput(workStart);
        const uint32_t vector = (tick & 1) ? 2 : 1;
        if (!PicoFrontend::runHalfFrame(vector)) {
            std::printf("Emulator fault; video and USB remain active. Reflash to restart.\n");
            while (true)
                sleep_ms(100);
        }
        if (vector == 2) {
            PicoFrontend::render(PicoFrontend::framebuffer(), pixels);
            workUs += time_us_64() - workStart;
            stats.frame(time_us_64(), workUs);
            workUs = 0;
        } else
            workUs += time_us_64() - workStart;
        const uint64_t deadline = origin + (++tick * 1000000ull) / 120;
        const uint64_t now = time_us_64();
        if (now < deadline)
            sleep_us(deadline - now);
        else if (now - deadline > 8333) {
            ++overruns;
            // Avoid an unbounded catch-up loop on overloaded hardware.
            origin = now - (tick * 1000000ull) / 120;
        }
        const auto reportNow = time_us_64();
        if (stats.due(reportNow)) {
            stats.report("Invaders", reportNow);
            PicoFrontend::reportInternalMemory();
            std::printf("[breakdown bytes] scanout framebuffer=%u (in .bss); emulated address "
                        "space=%u (in heap, includes ROM/video RAM); ROM flash=%u (in firmware); "
                        "PSRAM unused; overruns=%lu\n",
                        unsigned(pixels.size_bytes()),
                        unsigned(PicoFrontend::state().memory.size()),
                        unsigned(sizeof(invaders_rom)), static_cast<unsigned long>(overruns));
            std::printf("[Invaders buttons] raw/stable=%u/%u (GPIO31=1 GPIO32=2 GPIO39=4); coin: "
                        "outer pair then release; start: all three then release\n",
                        unsigned(rawButtons), unsigned(stableButtons));
            overruns = 0;
        }
    }
}
