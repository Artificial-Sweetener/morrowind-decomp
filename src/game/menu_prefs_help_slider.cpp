// Preferences menu: the help-delay slider.
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuPrefs_HelpSlider;          // 0x007d517c
extern UI_ID g_idPartScrollBar_current;         // 0x007d8078

// Passing the property by value gives VC6 separate stack slots for the property
// result and the integer conversion.
static inline float HelpDelayFromSlider(PropertyValue kSliderValue) {
    float fDelay = (float)(kSliderValue.m_iInteger) * 0.01f;
    return fDelay + fDelay;
}

bool UI_PrefsHelpSlider(Element* pElement) {   // 0x00595f30
    Element* pMenu = pElement->GetTopLevelParent();
    Element* pSlider = pMenu->FindChild(g_idMenuPrefs_HelpSlider);
    PropertyKey kKey;
    kKey.m_id = g_idPartScrollBar_current;
    g_pWorldController->m_pMenuController->m_fHelpDelay = HelpDelayFromSlider(pSlider->GetProperty(kKey, 1, 0, 0));
    g_pWorldController->m_fHelpDelay = g_pWorldController->m_pMenuController->m_fHelpDelay;
    return true;
}
