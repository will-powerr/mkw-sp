#include <game/ui/SectionManager.hh>
#include <game/ui/PreviewBack.hh>
#include "game/ui/Button.hh"
// void UndefinedFunction_80645110(int *param_1)

// {
//   SectionID SVar1;
  
//   SVar1 = UI::SectionManager::sInstance->currentSection->id;
//   if (SVar1 == CHALLENGE_GHOST_FROM_WII_MENU_CHANNEL) {
//                     /* WARNING: Could not recover jumptable at 0x80645150. Too many branches */
//                     /* WARNING: Treating indirect jump as call */
//     (**(code **)(*param_1 + 0x1c))(0,param_1,0x7d,1);
//     return;
//   }
//   if (SVar1 != WATCH_REPLAY_FROM_WII_MENU_CHANNEL) {
//     return;
//   }
//                     /* WARNING: Could not recover jumptable at 0x80645170. Too many branches */
//                     /* WARNING: Treating indirect jump as call */
//   (**(code **)(*param_1 + 0x1c))(0,param_1,0x82,1);
//   return;
// }
namespace UI {
// 80645110
void PreviewBack(int* page) {

    (void)page;

    OSReport("preview Back pressed\n");
    auto *sectionManager = UI::SectionManager::Instance();

    sectionManager->setNextSection(UI::SectionId::PowerOffWii, UI::Page::Anim::Prev);
    sectionManager->startChangeSection(1, 0xff);
    
}

void PreviewCornerBack(int *page, PushButton *button) {
    (void)button;
    PreviewBack(page);
}

}