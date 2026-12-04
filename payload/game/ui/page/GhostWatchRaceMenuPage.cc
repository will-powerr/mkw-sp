#include "GhostWatchRaceMenuPage.hh"

namespace UI {
static const RaceMenuPage::ButtonId ghostWatchPauseButtons[] = {
    RaceMenuPage::ButtonId::ContinueReplay,
    RaceMenuPage::ButtonId::Restart3,
    RaceMenuPage::ButtonId::Settings,
    RaceMenuPage::ButtonId::QuitReplay,
};

s32 GhostWatchRaceMenuPage::getButtonCount() {
    return std::size(ghostWatchPauseButtons);
}

const RaceMenuPage::ButtonId *GhostWatchRaceMenuPage::getButtons(void) {
    return ghostWatchPauseButtons;
}

bool GhostWatchRaceMenuPage::getOptionClosable() {
    // Allow closing with option
    return true;
}

} // namespace UI
