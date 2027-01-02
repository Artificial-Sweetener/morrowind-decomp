// Game: one frame of the main loop.
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <windows.h>
#include <mmsystem.h>
#include <game/animation_data.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/data_loader.h>
#include <game/font.h>
#include <game/game.h>
#include <game/global_variable.h>
#include <game/input_controller.h>
#include <game/item_data.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/mouse_controller.h>
#include <game/ni_matrix.h>
#include <game/node_children.h>
#include <game/node_rotation.h>
#include <game/node_transform.h>
#include <game/reference.h>
#include <game/render_target.h>
#include <game/screen_polygon.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>
#include <ni/NiRenderer.h>

extern UI_ID g_idMenuConsole;                   // 0x007d2ecc
extern UI_ID g_idMenuConsole_current_ref;       // 0x007d2f7c: property with the selected object
extern UI_ID g_idMenuInputSave;                 // 0x007d381c
extern UI_ID g_idMenuJournal;                   // 0x007d3dc0
extern UI_ID g_idMenuRaceSex;                   // 0x007d57c8

bool UI_ToggleConsole();                        // 0x005b2d90
void UI_RequestClearHelpMenu();                 // 0x00595e20
void UI_ShowRestMenu(bool bResting);            // 0x00610170
void UI_CloseQuickMenu();                       // 0x006074f0
void UI_OpenQuickMenu();                        // 0x00607490
void UI_CloseInventorySelect();                 // 0x005d3800
void UI_CloseMagicSelectMenu();                 // 0x005e75e0
void UI_ShowJournal();                          // 0x005d62b0
bool UI_CloseJournal(Element* pElement, int iEvent, int iA, int iB, Element* pSource);   // 0x005d6a10
void UI_ToggleOptionsMenu();                    // 0x00597f20: working name
void UI_ToggleMenuMode(bool bKeyboard);         // 0x00594c10
bool UI_UpdateMenuMode();                       // 0x00594d80: whether the menu mode is on
int UI_GetStatSkillsFlag();                     // 0x00627350
void UI_ExtendHelpLifespan();                   // 0x0063fc50
void UI_UpdateMagicCharge();                    // 0x005f7100: working name
void SetCollisionBoxesShown(bool bShow);        // 0x0041c780

// The renderer's figures about its textures, by their letters in the text. The game's own
// renderer gives none: the functions return false or 0. Working names.
class TextureRenderer : public NiRenderer {
public:
    virtual void Slot6C();
    virtual void Slot70();
    virtual void Slot74();
    virtual void Slot78();
    virtual void Slot7C();
    virtual void Slot80();
    virtual void Slot84();
    virtual bool GetTextureMemory(unsigned int* puiTotal, unsigned int* puiUsed);   // 0x88
    virtual void Slot8C();
    virtual unsigned int GetTextureMode();   // 0x90
    virtual void Slot94();
    virtual void Slot98();
    virtual void Slot9C();
    virtual void SlotA0();
    virtual void SlotA4();
    virtual void SlotA8();
    virtual void SlotAC();
    virtual void SlotB0();
    virtual void SlotB4();
    virtual void SlotB8();
    virtual void SlotBC();
    virtual void SlotC0();
    virtual void SlotC4();
    virtual void SlotC8();
    virtual void SlotCC();
    virtual void SlotD0();
    virtual void SlotD4();
    virtual void SlotD8();
    virtual void SlotDC();
    virtual void SlotE0();
    virtual void SlotE4();
    virtual void SlotE8();
    virtual void SlotEC();
    virtual void SlotF0();
    virtual void SlotF4();
    virtual void SlotF8();
    virtual void SlotFC();
    virtual void Slot100();
    virtual void Slot104();
    virtual void Slot108();
    virtual void Slot10C();
    virtual bool GetTextureCounts(int* piL, int* piU, int* piC, int* piN, int* piR);   // 0x110
};

// The weather function of the world controller, named as in menu_time_pass_hour.cpp.
struct HourWorld {
    void UpdateEnvironmentLightingWeather();    // 0x004100d0 (MWSE)
};

// Members that data_handler.h does not have. Working names.
class FrameDataHandler : public DataHandler {
public:
    void RunScripts();                          // 0x0048ac30: of the player and the cells
    void UpdateWaterSounds();                   // 0x0048a560
    void DrawGrid(NiNode* pRoot);               // 0x00487bb0: what ToggleGrid shows
    void DrawCollisionGrid(NiNode* pRoot);      // 0x00488590: what ToggleCollisionGrid shows
    bool TakeGridStringFlag();                  // 0x00490340: m_bUpdateGridString, which it clears
    void* GetBackgroundThread() { return m_hBackgroundThread; }
    int GetThreadSleepTime() { return m_iThreadSleepTime; }
    int GetCellChangeTime() { return m_iCellChangeTime; }
    float GetDistanceToCellChangeX() { return m_fDistanceToCellChangeX; }
    float GetDistanceToCellChangeY() { return m_fDistanceToCellChangeY; }
    bool IsBackgroundThreadRunning();           // 0x0048f5e0: m_bBackgroundThreadRunning
};
#define DATA_HANDLER ((FrameDataHandler*)g_pDataHandler)

// A text in the menus, as Game::SetDebugText. Working name.
void SetMenuDebugText(NiNode*& pText, int iFont, float fX, float fY, const char* pcText, int iAlignment,
                      const PackedColor& kColor);   // 0x00416870
extern NiNode* g_pFrameRateText;                // 0x007c6c58: working name
extern unsigned int g_uiStartTime;              // 0x007c6dfc: working name

#define CAMERA_POSITION NODE_TRANSFORM((NiNode*)g_pWorldController->m_kWorldCamera.m_spCameraRoot)->m_kLocalPosition

static inline Reference* GetCollidingReference(MobilePlayer* pMobile) { return pMobile->m_pCollidingReference; }

// Zero for a node that has none.
static inline const NiPoint3& GetWorldVelocity(NiNode* pNode) {
    return pNode->m_pkVelocities ? ((const NiPoint3*)pNode->m_pkVelocities)[1] : NiPoint3::ZERO;
}
static inline float GetTiming(AnimationData* pAnimation, int iBodyPart) { return pAnimation->m_afTiming[iBodyPart]; }
static inline float GetFontSize(Font* pFont) { return pFont->m_pData->m_fFontSize; }

struct LengthVector : public NiPoint3 {   // working name
    float GetLength() const {
        float fSquare = x * x + y * y + z * z;
        return (float)sqrt(fSquare);
    }
};

// In menu mode the keys do nothing while it is held.
static inline int IsLeftMouseButtonDown() {
    return g_pWorldController->m_pInputController->TestMouseButton(0, KEY_IS_DOWN);
}

void Game::UpdateFrame() {   // 0x0041aaf0
    static bool s_bMoviePlaying = true;
    if (m_pLoadScreenManager && m_pLoadScreenManager->IsMoviePlaying() && !g_pWorldController->m_bFlagMenuMode
        && g_pWorldController->m_pGvarCharGenState->m_fValue == 0.0f) {
        s_bMoviePlaying = true;
        return;
    }
    if (s_bMoviePlaying == true) s_bMoviePlaying = false;

    char* pcText = g_kThreadSafeStringBuffer.Get();
    if (GetActiveWindow() == g_pWorldController->m_hWndParent || g_pDataHandler->m_bCellTestRunning) {
        g_pWorldController->EnterFrame();
        if (!g_pWorldController->m_pNodeCursor->GetAppCulled()
            && (!g_pWorldController->GetMobilePlayer() || g_pWorldController->GetMobilePlayer()->Is3rdPerson()
                || g_pWorldController->m_bCursorOff)) {
            g_pWorldController->m_pNodeCursor->SetAppCulled(true);
        }

        if (g_pWorldController->m_pInputController->KeybindTest(ACTION_CONSOLE, KEY_DOWN_THIS_FRAME)
            && (!g_pWorldController->m_bFlagMenuMode || !IsLeftMouseButtonDown())) {
            UI_ToggleConsole();
        }

        if (g_pWorldController->GetMobilePlayer() && !g_pWorldController->GetMobilePlayer()->m_bControlsDisabled
            && !g_pWorldController->m_bFlagMenuMode
            && g_pWorldController->m_pInputController->KeybindTest(ACTION_REST, KEY_DOWN_THIS_FRAME)) {
            bool bDenied = false;
            UI_RequestClearHelpMenu();
            bool bLava = false;
            Reference* pGround = GetCollidingReference(g_pWorldController->GetMobilePlayer());
            if (pGround) {
                ItemData* pItemData = pGround->GetAttachedItemData();
                if (pItemData && pItemData->m_pScript
                    && !_stricmp(((Script*)pItemData->m_pScript)->m_kHeader.m_szName, "lava")) {
                    bLava = true;
                }
            }
            if (g_pWorldController->GetMobilePlayer()->GetBasePositionIsUnderwater()
                || g_pWorldController->GetMobilePlayer()->GetMovementBit(MOVEMENT_BIT_FLYING)
                || g_pWorldController->GetMobilePlayer()->GetMovementBit(MOVEMENT_BIT_JUMPING) || bLava) {
                UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage1), 0, true);
                bDenied = true;
            }
            if (!g_pWorldController->m_pMobManager->m_pProcessManager->CheckIfCanRest()) {
                UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage2), 0, true);
                bDenied = true;
            }
            if ((g_pDataHandler->GetCurrentCell()->m_uiCellFlags & CELL_FLAG_NO_SLEEP && !bDenied)
                || (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf() && !bDenied)) {
                UI_ShowRestMenu(false);
            } else if (!bDenied) {
                UI_ShowRestMenu(true);
            }
            g_pWorldController->GetMobilePlayer()->m_iInactivityTime = 0;
        }

        if (g_pWorldController->m_pInputController->KeybindTest(ACTION_QUICK_MENU, KEY_DOWN_THIS_FRAME)
            && g_pWorldController->m_pGvarCharGenState->m_fValue == -1.0f) {
            if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) {
                sprintf(pcText, "%s", (const char*)g_pWorldController->GetGameSettingValue(GMST_sWerewolfRefusal));
                UI_ShowMessageBox(pcText, 0, true);
            } else if (UI_FindMenu(g_idMenuQuick)) {
                UI_CloseQuickMenu();
                UI_CloseInventorySelect();
                UI_CloseMagicSelectMenu();
            } else {
                UI_OpenQuickMenu();
            }
        }

        if (g_pWorldController->GetMobilePlayer() && !g_pWorldController->GetMobilePlayer()->m_bControlsDisabled
            && g_pWorldController->m_pGvarCharGenState->m_fValue != 0.0f
            && g_pWorldController->m_pInputController->KeybindTest(ACTION_JOURNAL, KEY_DOWN_THIS_FRAME)
            && !IsLeftMouseButtonDown()) {
            if (!UI_FindMenu(g_idMenuJournal)) {
                if (!g_pWorldController->m_bFlagMenuMode
                    || ((g_pWorldController->m_pMenuController->m_idMenuModeRequest == (UI_ID)UI_PROPERTY_NULL
                         || g_pWorldController->m_pMenuController->m_idMenuModeRequest == g_idMenuDialog)
                        && (!g_pWorldController->m_pMenuController->m_pMenuInputController->m_pTextInputFocus
                            || !g_pWorldController->m_pMenuController->m_pMenuInputController
                                    ->m_pTextInputFocus->m_bVisibleAtLastUpdate
                            || UI_GetMenuOnTop()
                                != g_pWorldController->m_pMenuController->m_pMenuInputController
                                    ->m_pTextInputFocus->GetTopLevelParent()))) {
                    UI_ShowJournal();
                    UI_RequestClearHelpMenu();
                }
            } else if (UI_IsMenuOnTop(g_idMenuJournal)) {
                UI_CloseJournal(0, 0, 0, 0, 0);
            }
            g_pWorldController->GetMobilePlayer()->m_iInactivityTime = 0;
        }

        if (g_pWorldController->m_pInputController->KeybindTest(ACTION_ESCAPE, KEY_IS_DOWN)
            && (!g_pWorldController->m_bFlagMenuMode || !IsLeftMouseButtonDown())
            && !UI_FindMenu(g_idMenuRaceSex)
            && ((g_pWorldController && g_pWorldController->GetMobilePlayer()
                 && !g_pWorldController->GetMobilePlayer()->IsDyingOrDeadAnim())
                || !UI_FindMenu(g_idMenuOptions))
            && !UI_FindMenu(g_idMenuMessage) && !UI_FindMenu(g_idMenuInputSave)) {
            IsLeftMouseButtonDown();   // the result is not used
            UI_ToggleOptionsMenu();
            g_pWorldController->GetMobilePlayer()->m_iInactivityTime = 0;
        }

        if (g_pWorldController->m_pInputController->KeybindTest(ACTION_SCREENSHOT, KEY_DOWN_THIS_FRAME)) {
            ((WorldControllerRenderTarget*)g_pWorldController->m_aCharacterRenderTarget)->TakeScreenshot();
        }

        if (!g_pWorldController->m_bFlagMenuMode) {
            static bool s_bQuickSavePending;   // the game is saved in the frame after the key
            static bool s_bQuickSaveNameRead;
            static char s_acQuickSaveName[100];
            if (s_bQuickSavePending) {
                if (!s_bQuickSaveNameRead) {
                    GetPrivateProfileStringA("SaveNames", "quiksave", "Quicksave", s_acQuickSaveName,
                        sizeof(s_acQuickSaveName), ".\\Morrowind.ini");
                    s_bQuickSaveNameRead = true;
                }
                if (!g_pDataHandler->m_pNonDynamicData->SaveGame("quiksave", s_acQuickSaveName)
                    && !UI_FindMenu(g_idMenuMessage)) {
                    UI_ShowQuestionBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sSaveGameFailed),
                        (const char*)g_pWorldController->GetGameSettingValue(GMST_sOK), 0);
                }
                s_bQuickSavePending = false;
                m_pTooltipTarget = 0;
            } else if ((int)g_pWorldController->m_pGvarCharGenState->m_fValue == -1
                       && g_pWorldController->m_pInputController->KeybindTest(ACTION_QUICK_SAVE, KEY_DOWN_THIS_FRAME)
                       && (!g_pWorldController->m_bFlagMenuMode || !IsLeftMouseButtonDown())) {
                s_bQuickSavePending = true;
            // Before the character is ready. The game asks for the same key twice.
            } else if ((g_pWorldController->m_pInputController->KeybindTest(ACTION_QUICK_SAVE, KEY_DOWN_THIS_FRAME)
                        && (!g_pWorldController->m_bFlagMenuMode || !IsLeftMouseButtonDown()))
                       || (g_pWorldController->m_pInputController->KeybindTest(ACTION_QUICK_SAVE, KEY_DOWN_THIS_FRAME)
                           && (!g_pWorldController->m_bFlagMenuMode || !IsLeftMouseButtonDown()))) {
                UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sSaveGameDenied), 0, true);
            }

            if (g_pWorldController->m_pInputController->KeybindTest(ACTION_QUICK_LOAD, KEY_DOWN_THIS_FRAME)
                && (!g_pWorldController->m_bFlagMenuMode || !IsLeftMouseButtonDown())) {
                ((DataLoader*)g_pDataHandler->m_pNonDynamicData)->LoadGameInGame(0);
                return;
            }
        }

        int iMouseX = g_pWorldController->m_pInputController->GetMouseMovement(1);
        int iMouseY = g_pWorldController->m_pInputController->GetMouseMovement(2);
        if (iMouseX || iMouseY) g_pWorldController->m_pMouseController->Move(iMouseX, -iMouseY);

        if ((!g_pWorldController->m_bFlagMenuMode || !IsLeftMouseButtonDown())
            && g_pWorldController->m_pInputController->KeybindTest(ACTION_MENU_MODE, KEY_DOWN_THIS_FRAME)
            && g_pWorldController->m_pMenuController->IsHudVisible()) {
            UI_ToggleMenuMode(true);
        }

        bool bLeavingMenuMode = g_pWorldController->m_bFlagEventMenuModeOff;
        if (!UI_UpdateMenuMode()) {
            m_pPlayerTarget = 0;
            if (g_pWorldController->m_bFlagUnknownD7) {
                g_pWorldController->m_bFlagUnknownD7 = false;
                return;
            }
        }
        g_pWorldController->m_pMenuController->m_pMenuInputController->Update(false);

        if (g_pWorldController->m_bFlagMenuMode && g_pWorldController->m_abFlagUnknownDC[2]) {
            ChangeResolution(g_pWorldController->m_iViewWidth, g_pWorldController->m_iViewHeight,
                g_pWorldController->m_iBitDepth);
            g_pWorldController->m_abFlagUnknownDC[2] = false;
        }
        if (UI_GetStatSkillsFlag()) {
            UI_UpdateStatsPane();
            UI_FlagSkillUpdated(0);
        }
        DATA_HANDLER->RunScripts();

        if (!g_pWorldController->m_bFlagMenuMode && !bLeavingMenuMode) {
            g_pWorldController->m_pMobManager->ProcessMobs(g_pWorldController->GetDeltaTime());
            CheckPlayerActivationTarget();
            UI_ExtendHelpLifespan();

            // The compass heading and the other texts below show while the console's debug text is on.
            NiMatrix3 kCamera(*((NodeRotationView*)(NiNode*)g_pWorldController->m_kWorldCamera.m_spCameraRoot)->m_pLocalRotation);
            int iHeading = (int)(kCamera.m_pEntry[1][0] * -90.0f);
            if (kCamera.m_pEntry[0][0] < 0.0f) iHeading = 180 - iHeading;
            while (iHeading >= 360) iHeading -= 360;
            while (iHeading < 0) iHeading += 360;
            if (iHeading != m_iCompassHeading) {
                m_iCompassHeading = iHeading;
                sprintf(pcText, "Compass Heading %d", iHeading);
                SetDebugText(m_pCompassString, 1, 398.0f, -290.0f, pcText, 3, PackedColor::BLACK);
            }

            if (m_pDebugRoot && !m_pDebugRoot->GetAppCulled()) {
                AnimationData* pAnimation = g_pWorldController->GetMobilePlayer()->GetAnimationAttachment();
                float fY = 0.0f;
                Element* pConsole = UI_FindMenu(g_idMenuConsole);
                if (pConsole) {
                    PropertyKey kKey;
                    kKey.m_id = g_idMenuConsole_current_ref;
                    Reference* pSelected = (Reference*)pConsole->GetProperty(kKey, 8, 0, 0).m_pPointer;
                    if (pSelected && pSelected->GetAttachedAnimationData()) {
                        pAnimation = pSelected->GetAttachedAnimationData();
                    }
                }
                for (int i = 0; i < ANIM_PART_COUNT; i++) {
                    if (pAnimation->GetCurrentGroup(i) != 0xFF) {
                        if (i == 0) {
                            NiPoint3 kDelta;
                            pAnimation->GetMovementDelta(&kDelta, false, false);
                            sprintf(pcText,
                                "(%d/%.1f) move %.2f attack %.2f delta %.2f velocity %.2f\nsection %d \"%s\" time: %.4f",
                                pAnimation->m_asApproxRootTravelDistances[pAnimation->GetCurrentGroup(0)],
                                pAnimation->m_asApproxRootTravelDistances[pAnimation->GetCurrentGroup(0)]
                                    * pAnimation->m_fMovementSpeed,
                                pAnimation->m_fMovementSpeed, pAnimation->m_fWeaponSpeed,
                                ((const LengthVector&)kDelta).GetLength(),
                                ((const LengthVector&)GetWorldVelocity(
                                    g_pWorldController->GetMobilePlayer()->GetReference()->GetSceneGraphNode())).GetLength(),
                                i, g_apcAnimationGroupNames[pAnimation->GetCurrentGroup(0)], GetTiming(pAnimation, 0));
                        } else {
                            sprintf(pcText, "section %d \"%s\" time: %.4f", i,
                                g_apcAnimationGroupNames[pAnimation->GetCurrentGroup(i)], GetTiming(pAnimation, i));
                        }
                        SetDebugText(m_apAnimationStrings[i], 1, -398.0f, fY + 290.0f, pcText, 1,
                                     PackedColor(1.0f, 1.0f, 1.0f, 1.0f));
                    }
                    fY -= GetFontSize((Font*)g_pWorldController->m_apFonts[1]);
                    if (i == 0) fY -= GetFontSize((Font*)g_pWorldController->m_apFonts[1]);
                }
            }

            if (m_pCollideString && !m_pCollideString->GetAppCulled()) {
                WorldController::DetachAllChildren(m_pCollideString);
                DATA_HANDLER->DrawCollisionGrid(m_pCollideString);
            }

            if (g_pDataHandler->UpdateCellThreadLoader(
                    (const float*)&NODE_TRANSFORM(
                        g_pWorldController->GetMobilePlayer()->GetReference()->GetSceneGraphNode())->m_kLocalPosition)
                || DATA_HANDLER->TakeGridStringFlag()) {
                if (m_pGridString && !m_pGridString->GetAppCulled()) {
                    for (unsigned int i = 0; i < NODE_CHILDREN(m_pGridString)->GetSize(); i++) {
                        NiAVObject* pChild = NODE_CHILDREN(m_pGridString)->GetAt(i);
                        if (pChild) m_pGridString->DetachChild(pChild);
                    }
                    DATA_HANDLER->DrawGrid(m_pGridString);
                }
                if (g_pWorldController->m_bShowActorCollisionBoxes) {
                    SetCollisionBoxesShown(g_pWorldController->m_bShowActorCollisionBoxes);
                }
            }

            g_pDataHandler->UpdateAllIdles();
            DATA_HANDLER->UpdateWaterSounds();
            g_pDataHandler->UpdateEnvironmentalSounds();
            g_pWorldController->TickClock();
            ((HourWorld*)g_pWorldController)->UpdateEnvironmentLightingWeather();
            g_pWorldController->AnimateEnchantedItemEffect();
            g_pWorldController->m_pVFXManager->UpdateEffects(g_pWorldController->GetDeltaTime());
        }
        g_pWorldController->UpdateScreenFaders();
        g_pDataHandler->UpdateSounds();

        Element* pMenu = UI_FindMenu(g_idMenuConsole);
        if (pMenu && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(true);
        pMenu = UI_FindMenu(g_idMenuMulti);
        UI_UpdateMagicCharge();
        if (pMenu && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(true);
        pMenu = UI_FindMenu(g_idMenuMagic);
        if (pMenu && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(true);

        if (m_pTextureString && !m_pTextureString->GetAppCulled()) {
            TextureRenderer* pRenderer = (TextureRenderer*)g_pWorldController->m_pRenderer;
            unsigned int uiTotal = 0, uiUsed = 0;
            pRenderer->GetTextureMemory(&uiTotal, &uiUsed);
            int iL = 0, iU = 0, iC = 0, iN = 0, iR = 0;
            pRenderer->GetTextureCounts(&iL, &iU, &iC, &iN, &iR);
            sprintf(pcText, "TX (%0.1f/%0.1f) L:%d U:%d C:%d N:%d R:%d M:0x%X", (uiUsed >> 10) * 0.001f,
                (uiTotal >> 10) * 0.001f, iL, iU, iC, iN, iR, pRenderer->GetTextureMode());
            SetDebugText(m_pTextureString, 1, -398.0f, -260.0f, pcText, 1, PackedColor::BLACK);
        }

        if (g_pWorldController->m_bCollisionEnabled) {
            if (g_pWorldController->GetMobilePlayer()
                && g_pWorldController->GetMobilePlayer()->GetMovementBit(MOVEMENT_BIT_FALLING)) {
                sprintf(pcText, "COLLISION FALLING Pos (%.0f, %.0f, %.0f)",
                        CAMERA_POSITION.x, CAMERA_POSITION.y, CAMERA_POSITION.z);
            } else {
                sprintf(pcText, "COLLISION Pos (%.0f, %.0f, %.0f)",
                        CAMERA_POSITION.x, CAMERA_POSITION.y, CAMERA_POSITION.z);
            }
        } else {
            sprintf(pcText, "Pos (%.0f, %.0f, %.0f)",
                        CAMERA_POSITION.x, CAMERA_POSITION.y, CAMERA_POSITION.z);
        }
        SetDebugText(m_pPositionString, 1, -398.0f, -290.0f, pcText, 1, PackedColor::BLACK);

        sprintf(pcText, "%.1f (%.1f, %.1f)\n%.2f, %.2f", 1.0f / g_pWorldController->GetDeltaTime(),
            g_pWorldController->m_fFramesPerSecond, g_pWorldController->GetLightFlickerSimTicks(),
            g_pWorldController->m_pGvarGameHour->GetFloatValue(),
            g_pWorldController->m_pGvarTimescale->GetFloatValue());
        PackedColor kColor(1.0f, 0.0f, 0.0f, 1.0f);
        SetDebugText(m_pTimeString, 1, 398.0f, 290.0f, pcText, 3, kColor);

        if (!g_pWorldController->m_bFlagMenuMode || g_pFrameRateText) {
            sprintf(pcText, "%.0f", g_pWorldController->m_fFramesPerSecond);
            kColor = PackedColor(1.0f, 1.0f, 1.0f, 1.0f);
            SetMenuDebugText(g_pFrameRateText, 1, g_pWorldController->m_iViewWidth * 0.5f,
                -g_pWorldController->m_iViewHeight * 0.5f, pcText, 3, kColor);
        }

        if (!m_pGridString->GetAppCulled()) {
            char acLoading[8] = "";
            if (g_pDataHandler->m_acUnknownB524[0]) strcpy(acLoading, "(*)");
            int iSeconds = (timeGetTime() - g_uiStartTime) / 1000;
            int iMinutes = iSeconds / 60;
            sprintf(pcText, "TP: %d %d   SLEEP: %d   CC: %d ms%s  X: %.2f Y: %.2f  %d:%d:%d",
                GetThreadPriority(GetCurrentThread()), GetThreadPriority(DATA_HANDLER->GetBackgroundThread()),
                DATA_HANDLER->GetThreadSleepTime(),
                DATA_HANDLER->GetCellChangeTime(), acLoading, DATA_HANDLER->GetDistanceToCellChangeX(),
                DATA_HANDLER->GetDistanceToCellChangeY(), iMinutes / 60, iMinutes % 60, iSeconds % 60);
            SetDebugText(m_pThreadString, 1, -275.0f, -80.0f, pcText, 1, PackedColor(1.0f, 1.0f, 1.0f, 1.0f));
        }

        g_pWorldController->m_kArmCamera.m_spRoot->Update(0.0f, false, true);
        g_pWorldController->m_kWorldCamera.m_spCameraRoot->Update(0.0f, false, true);
        g_pWorldController->m_kArmCamera.m_spCameraRoot->Update(0.0f, false, true);
        RenderNextFrame(1);
        if (DATA_HANDLER->IsBackgroundThreadRunning() && g_pDataHandler->m_iThreadSleepTime > -1) {
            Sleep(g_pDataHandler->m_iThreadSleepTime);
        }
    }
}
