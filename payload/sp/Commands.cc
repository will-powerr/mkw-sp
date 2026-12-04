#include "sp/SaveStateManager.hh"
#include "game/system/RaceConfig.hh"
#include "game/system/GhostFile.h"
#include "game/system/GhostFile.hh"
#include <game/system/SaveManager.hh>
#include <game/ui/SectionManager.hh>
#include "game/ui/GhostManagerPage.hh"
#include "sp/storage/Sdi.h"
#include <game/ui/ControlGroup.hh>
#include <game/ui/UIControl.hh>
#include <sp/IOSDolphin.hh>

extern "C" {
#include <sp/Commands.h>
}

#include <cstring>


void toWideString(const char *src, wchar_t *dst, u32 capacity) {
    u32 i = 0;

    while (src[i] != '\0' && i + 1 < capacity) {
        dst[i] = static_cast<unsigned char>(src[i]);
        ++i;
    }

    dst[i] = L'\0';
}

sp_define_command("/watch_replay", "Watch a specified ghost replay.", const char *tmp) {

    OSReport("%s\n", tmp);

    char path[256];
    if (!sscanf(tmp, "/watch_replay %s", &path)) {
        OSReport("&aUsage /watch_replay <path>\n");
        return;
    }

    OSReport("Path: %s\n", path);

    auto *sectionManager = UI::SectionManager::Instance();
    auto *saveManager = System::SaveManager::Instance();
    auto *raceConfig = System::RaceConfig::Instance();
    auto *context = sectionManager->globalContext();
    auto &menuScenario = raceConfig->menuScenario();

    saveManager->selectSPLicense(0);
    saveManager->selectLicense(0);

    // wait for ghosts to load
    saveManager->loadGhostHeadersAsync(0, nullptr);
    while (saveManager->isBusy()) {
        OSSleepMilliseconds(1);
    }
    if (saveManager->ghostCount() == 0) {
        OSReport("&aNo ghosts found\n");
        return;
    }

    wchar_t widePath[256];
    toWideString(path, widePath, 255);
    widePath[255] = L'\0';

    auto info = SP::Storage::Stat(widePath);

    if (!info) {
        OSReport("Ghost not found at %s\n", path);
        return;
    }

    // identifier for the specific ghost we are looking for
    SP::Storage::NodeId nodeId = info->id;
    u32 ghostIndex = saveManager->ghostIndex(nodeId);

     // TODO: pick by filename or course instead
    auto *header = saveManager->rawGhostHeader(ghostIndex);
    // set up a time attack with the right course
    context->m_timeAttackGhostType = GHOST_TYPE_PERSONAL_BEST;
    context->m_timeAttackCourseId = header->courseId;
    context->m_timeAttackLicenseId = -1;
    context->m_timeAttackGhostCount = 1;
    context->m_timeAttackGhostIndices[0] = ghostIndex;

    saveManager->loadGhostAsync(0, 0, 0, 0);
    while (saveManager->isBusy()) {
        OSSleepMilliseconds(1);
    }

    OSReport("menu camera=%u race camera=%u\n",
         System::RaceConfig::Instance()->menuScenario().cameraMode,
         System::RaceConfig::Instance()->raceScenario().cameraMode);

    UI::GhostManagerPage::setupTimeAttack(false, false);
    OSReport("menu camera=%u race camera=%u\n",
         System::RaceConfig::Instance()->menuScenario().cameraMode,

         System::RaceConfig::Instance()->raceScenario().cameraMode);

    menuScenario.cameraMode = 0;

    // dont want to see nintendo flag
    System::GhostFile* preview_hdr = UI::GhostManagerPage::SetPreviewGhost((*menuScenario.ghostBuffer)[0]);
    preview_hdr->setType(GHOST_TYPE_PERSONAL_BEST);

    if (SP::IOSDolphin::Open()) {
            SP::IOSDolphin::SetSpeedLimit(100);
            SP::IOSDolphin::Close();
    }

    auto &pads = UI::SectionManager::Instance()->registeredPadManager();
    pads.setFlags(0, 0x112); // first wii remote and nunchuck
    pads._8061B5A4();

    // sectionManager->setNextSection(UI::SectionId::WatchReplay, UI::Page::Anim::Next);
    //sectionManager->startChangeSection(1, 0xff);

}

static void printControlGroup(UI::ControlGroup *group, int depth) {
    if (group == nullptr || group->m_data == nullptr) {
        return;
    }
    for (s32 i = 0; i < group->m_size; i++) {
        UI::UIControl *control = group->m_data[i];
        if (control == nullptr) {
            continue;
        }
        OSReport("%*s%s visible=%d\n", depth * 2, "",
                 control->getTypeName(), control->getVisible());
        printControlGroup(&control->m_children, depth + 1);
    }
}

sp_define_command("/controls", "List the active UI controls on the current screen", const char *) {
    auto *section = UI::SectionManager::Instance()->currentSection();
    if (section == nullptr) {
        OSReport("controls: no section\n");
        return;
    }
    for (u32 id = 0; id < static_cast<u32>(UI::PageId::Max); id++) {
        auto *page = section->page(static_cast<UI::PageId>(id));
        if (page == nullptr) {
            continue;
        }
        OSReport("page 0x%X\n", id);
        printControlGroup(&page->controlGroup(), 1);
    }
}

sp_define_command("/resname", "Log the current section's archive name", const char *) {
    auto *section = UI::SectionManager::Instance()->currentSection();
    if (section == nullptr) {
        OSReport("resname: no section\n");
        return;
    }
    OSReport("section=0x%X resource=%s\n",
             static_cast<u32>(section->id()),
             UI::Section::GetResourceName(section->id()));
}

sp_define_command("/dumpscene", "Log the replay setup", const char *) {
    auto &ms = System::RaceConfig::Instance()->menuScenario();
    auto *ctx = UI::SectionManager::Instance()->globalContext();

    OSReport("camera=%u gameMode=%u engine=%u playerCount=%u screenCount=%u localPlayers=%u\n",
             ms.cameraMode, ms.gameMode, ms.engineClass,
             ms.playerCount, ms.screenCount, ms.localPlayerCount);
    OSReport("p0 type=%u controller=%u character=%u vehicle=%u\n",
             ms.players[0].type, ms.players[0].controllerId,
             ms.players[0].characterId, ms.players[0].vehicleId);
    OSReport("ctx ghostType=%u license=%d course=%u ghostCount=%u\n",
             ctx->m_timeAttackGhostType, ctx->m_timeAttackLicenseId,
             ctx->m_timeAttackCourseId, ctx->m_timeAttackGhostCount);
    OSReport("section=0x%X\n", UI::SectionManager::Instance()->currentSection()->id());
}

sp_define_command("/pad", "Set the menu pad flags", const char *tmp) {
    u32 value = 0;
    if (sscanf(tmp, "/pad %x", &value) != 1) {
        OSReport("Usage: /pad <hex>\n");
        return;
    }
    UI::SectionManager::Instance()->registeredPadManager().setFlags(0, value);
    OSReport("setFlags(0, 0x%X)\n", value);
}

sp_define_command("/example_command", "Example command", const char *tmp) {
    (void)tmp;
}

sp_define_command("/ui_info", "Dump information about the UI state to the console",
        const char *tmp) {
    (void)tmp;

    auto *sectionManager = UI::SectionManager::Instance();
    auto *section = sectionManager->currentSection();
    section->logDebuggingInfo(!strcmp(tmp, "/ui_info v"));
}

sp_define_command("/padinit", "Run pad init, then set flags", const char *tmp) {
    u32 value = 0x001;
    sscanf(tmp, "/padinit %x", &value);
    auto &pads = UI::SectionManager::Instance()->registeredPadManager();
    pads._8061B5A4();
    pads.setFlags(0, value);
    OSReport("padinit: _8061B5A4 then setFlags(0, 0x%X)\n", value);
}

sp_define_command("/store", "", const char *tmp) {
    (void)tmp;

    if (auto *saveStateManager = SP::SaveStateManager::Instance()) {
        saveStateManager->save();
    } else {
        OSReport("SaveStateManager not initialized\n");
    }
}

sp_define_command("/reload", "", const char *tmp) {
    (void)tmp;

    if (auto *saveStateManager = SP::SaveStateManager::Instance()) {
        saveStateManager->reload();
    } else {
        OSReport("SaveStateManager not initialized\n");
    }
}

sp_define_command("/cam", "Set the menu camera mode (test)", const char *tmp) {
    u32 value = 0;
    if (sscanf(tmp, "/cam %x", &value) != 1) {
        OSReport("Usage: /cam <hex>\n");
        return;
    }

    auto *raceConfig = System::RaceConfig::Instance();
    if (raceConfig == nullptr) {
        OSReport("/cam: RaceConfig unavailable\n");
        return;
    }

    raceConfig->menuScenario().cameraMode = value;
    OSReport("cameraMode = %u (0x%X)\n", value, value);
}

sp_define_command("/section", "Transition to a certain game section", const char *tmp) {
    auto *sectionManager = UI::SectionManager::Instance();
    if (sectionManager == nullptr) {
        OSReport("&aError: Section manager unavailable\n");
        return;
    }

    int nextSectionId = 0;
    if (!sscanf(tmp, "/section %i", &nextSectionId)) {
        OSReport("&aUsage /section <id>\n");
        return;
    }

    OSReport("&aSwitching to section %d\n", nextSectionId);

    auto *saveManager = System::SaveManager::Instance();
    if (saveManager == nullptr) {
        OSReport("&aError: Save manager unavailable\n");
        return;
    }

    // Default to license 0
    saveManager->selectSPLicense(0);
    // TODO create base license
    saveManager->selectLicense(0);

    auto sectionId = static_cast<UI::SectionId>(abs(nextSectionId));
    auto anim = nextSectionId < 0 ? UI::Page::Anim::Prev : UI::Page::Anim::Next;

    sectionManager->setNextSection(sectionId, anim);
    sectionManager->startChangeSection(5, 0xff);

}

sp_define_command("/list_pages", "lists all pages", const char *) {
    auto *sectionManager = UI::SectionManager::Instance();
    if (sectionManager == nullptr) {
        OSReport("&aError: Section manager unavailable\n");
        return;
    }
    auto *section = sectionManager->currentSection();
    if (section == nullptr) {
        OSReport("&aError: No current section\n");
        return;
    }

    for (u32 id = 0; id < static_cast<u32>(UI::PageId::Max); id++) {
        if (section->page(static_cast<UI::PageId>(id)) != nullptr) {
            OSReport("page 0x%X present\n", id);
        }
    }
}

sp_define_command("/set", "Sets a .ini setting key-value", const char *tmp) {
    auto *saveManager = System::SaveManager::Instance();
    if (saveManager == nullptr) {
        OSReport("set: Failed to load Save Manager\n");
        return;
    }

    char setting[64];
    char value[64];
    if (2 != sscanf(tmp, "/set %63s %63s", setting, value)) {
        OSReport("&a/set: Invalid arguments\n");
        return;
    }

    if (!saveManager->spCurrentLicense().has_value()) {
        OSReport("&a/set: No license active\n");
        return;
    }

    saveManager->setSetting(setting, value);
}

sp_define_command("/instant_menu", "Toggle instant menu transitions", const char *tmp) {
    (void)tmp;

    auto *saveManager = System::SaveManager::Instance();
    if (saveManager == nullptr) {
        OSReport("instant_menu: Failed to load Save Manager\n");
        return;
    }

    auto oldValue = saveManager->getSetting<SP::ClientSettings::Setting::PageTransitions>();
    auto newValue = oldValue == SP::ClientSettings::PageTransitions::Enable ?
            SP::ClientSettings::PageTransitions::Disable :
            SP::ClientSettings::PageTransitions::Enable;

    saveManager->setSetting<SP::ClientSettings::Setting::PageTransitions>(newValue);
    if (newValue == SP::ClientSettings::PageTransitions::Enable) {
        OSReport("instant_menu: Menu transition animations: Enabled\n");
    } else {
        OSReport("instant_menu: Menu transition animations: Disabled\n");
    }
}
