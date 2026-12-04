#include "ArgumentParser.hh"
#include "game/host_system/Scene.hh"
#include "game/host_system/SystemManager.hh"
#include "game/system/SaveManager.hh"
#include "game/system/GhostFile.h"
#include "game/ui/SectionManager.hh"
#include <sp/IOSDolphin.hh>

#include <sp/settings/GlobalSettings.hh>
extern "C" {
    #include <sp/Commands.h>
}
#include <sp/storage/Storage.hh>

static bool s_launchPending = false;


namespace UI {

SectionId ArgumentParser::parse() {

    //OSReport("[parse] call");
    constexpr wchar_t triggerPath[] = L"/mkw-sp/launch.txt";

    auto info = SP::Storage::Stat(triggerPath);
    if (info && info->type == SP::Storage::NodeType::File) {
        s_launchPending = true;
        SectionManager::Instance()->registeredPadManager().setFlags(0, 0x124);
        // char buffer[256] = {};
        // auto size = SP::Storage::ReadFile(triggerPath, buffer, sizeof(buffer) - 1);
        // SP::Storage::Remove(triggerPath, true);   // one-shot

        // if (size && *size > 0) {
        //     buffer[*size] = '\0';
        //     // Keep only the first line (replaces strcspn)
        //     for (u32 i = 0; i < *size; i++) {
        //         if (buffer[i] == '\r' || buffer[i] == '\n') {
        //             buffer[i] = '\0';
        //             break;
        //         }
        //     }
        //     if (buffer[0] != '\0') {
        //         auto *saveManager = System::SaveManager::Instance();
        //         auto *context = UI::SectionManager::Instance()->globalContext();
        //         saveManager->selectSPLicense(0);
        //         saveManager->selectLicense(0);
        //         saveManager->loadGhostHeadersAsync(0, nullptr);
        //         while (saveManager->isBusy()) {
        //             OSSleepMilliseconds(1);
        //         }
        //         if (saveManager->ghostCount() == 0) {
        //             OSReport("[launch] no ghosts found\n");
        //         } else {
        //             context->m_timeAttackGhostType = GHOST_TYPE_PERSONAL_BEST;
        //             context->m_timeAttackLicenseId = 0;
        //             context->m_timeAttackCourseId = saveManager->rawGhostHeader(0)->courseId;
        //             context->m_timeAttackGhostCount = 1;
        //             context->m_timeAttackGhostIndices[0] = 0;
        //             saveManager->loadGhostAsync(0, 0, 0, 0);
        //             while (saveManager->isBusy()) {
        //                 OSSleepMilliseconds(1);
        //             }
        //             // in parse(), inside the trigger branch
        //             char commandText[300];
        //             snprintf(commandText, sizeof(commandText), "/watch_replay %s", buffer);
        //             const Command *command = Commands_match(commandText);
        //             if (command && command->onBegin) {
        //                 command->onBegin(commandText);
        //             }                  
        //             return SectionId::WatchReplay;
        //         }
        //     }
        // }
    }
    // Original behavior
    u32 sectionId = SP::GlobalSettings::Get<SP::GlobalSettings::Setting::BootSection>();
    if (sectionId >= static_cast<u32>(SectionId::Max)) {
        return SectionId::TitleFromBoot;
    }
    SectionManager::Instance()->registeredPadManager().setFlags(0, 0x124);
    return static_cast<SectionId>(sectionId);
}

} // namespace UI

extern "C" bool launchRequested() {
    return s_launchPending;   // peek only, do not clear
}

extern "C" bool consumeLaunchRequest() {
    bool was = s_launchPending;
    s_launchPending = false;
    return was;
}

extern "C" void handleLaunchRequest() {
    if (SP::IOSDolphin::Open()) {
            SP::IOSDolphin::SetSpeedLimit(1000);   // max in the documented range
            SP::IOSDolphin::Close();
    }
    constexpr wchar_t triggerPath[] = L"/mkw-sp/launch.txt";
    auto info = SP::Storage::Stat(triggerPath);

    if (!info || info->type != SP::Storage::NodeType::File) {
        return;
    }

    char buffer[256] = {};
    auto size = SP::Storage::ReadFile(triggerPath, buffer, sizeof(buffer) - 1);
    SP::Storage::Remove(triggerPath, true);

    if (!size) { // file was empty
        return;
    }

    buffer[*size] = '\0';
    for (u32 i = 0; i < *size; i++) {
        if (buffer[i] == '\r' || buffer[i] == '\n') {
            buffer[i] = '\0';
            break;
        }
    } //strcspn

    if (buffer[0] == '\0') { // file contained no real characters
        return; 
    }

    char commandText[300];
    snprintf(commandText, sizeof(commandText), "/watch_replay %s", buffer);

    const Command *command = Commands_match(commandText);
    if (command && command->onBegin) {
        command->onBegin(commandText);
    }

}