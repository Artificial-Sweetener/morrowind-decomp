// Brewing a potion in the alchemy menu.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <game/alchemy.h>
#include <game/audio_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/ingredient.h>
#include <game/inventory_data.h>
#include <game/iterated_list.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/ui_element_layout.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuAlchemy_mortar_slot;           // 0x007d221c
extern UI_ID g_idMenuAlchemy_alembic_slot;          // 0x007d2270
extern UI_ID g_idMenuAlchemy_calcinator_slot;       // 0x007d2298
extern UI_ID g_idMenuAlchemy_retort_slot;           // 0x007d2314
extern UI_ID g_idMenuAlchemy_ingredient_one;        // 0x007d22f0
extern UI_ID g_idMenuAlchemy_ingredient_two;        // 0x007d22f2
extern UI_ID g_idMenuAlchemy_ingredient_three;      // 0x007d22c0
extern UI_ID g_idMenuAlchemy_ingredient_four;       // 0x007d2292
extern UI_ID g_idMenuAlchemy_potion_name;           // 0x007d22b6
extern UI_ID g_idMenuAlchemy_count;                 // 0x007d22b4
extern UI_ID g_idMenuAlchemy_object;                // 0x007d2344
extern UI_ID g_idMenuAlchemy_thing;                 // 0x007d2354: the ingredient's inventory tile
extern UI_ID g_idMenuAlchemy_number_icons;          // 0x007d232c
extern char g_szEmptyString[];                      // 0x007c6180

bool AttemptPotionBrew();                           // 0x0059c030
float TES3_alchemySkillRoll();                      // 0x0059d610
void UI_RefreshAlchemyMenu();                       // 0x0059e120
std::string UI_GetTextWithoutCursor(Element* pInput);   // 0x0064aac0

enum {
    GMST_sNotifyMessage6a = 0x202,
    GMST_sNotifyMessage8 = 0x204,
    GMST_sNotifyMessage37 = 0x222,
    GMST_sNotifyMessage45 = 0x22A,
    GMST_sPotionSuccess = 0x2FF,
    GMST_fPotionT1MagMult = 0x413,
    GMST_fPotionT1DurMult = 0x414,
    GMST_iAlchemyMod = 0x47A
};

#define SETTING_TEXT(iSetting) ((const char*)g_pWorldController->GetGameSettingValue(iSetting))

static inline void* GetStored(Element* pElement, const UI_ID& id) {
    PropertyKey kKey = *(PropertyKey*)&id;
    return pElement->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

static inline int GetStoredInt(Element* pElement, const UI_ID& id) {
    PropertyKey kKey = *(PropertyKey*)&id;
    return pElement->GetProperty(kKey, 1, 0, 0).m_iInteger;
}

static inline int EffectsVolume() {
    AudioController* pAudio = g_pWorldController->m_pAudioController;
    return pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250;
}

static inline bool UsesSkill(int iEffect) { return (g_auiEffectFlags[iEffect] & EFFECT_FLAG_TARGET_SKILL) != 0; }

static inline unsigned int GetFlags(short iEffect) { return g_auiEffectFlags[iEffect]; }

static inline bool HasMagnitude(short iEffect) { return !((g_auiEffectFlags[iEffect] >> 3) & 1); }

static inline bool HasDuration(short iEffect) {
    unsigned int uiNoDuration = g_auiEffectFlags[iEffect] >> 2;
    unsigned char ucHasDuration = ~uiNoDuration;
    return (ucHasDuration & 1) != 0;
}

static inline bool HasNoEffect(int iMagnitude, int iDuration) { return !iMagnitude || !iDuration; }

static inline int Round(float fValue) { return (int)floor(fValue + 0.5f); }

static inline float GetSetting(WorldController* pWorld, int iSetting) { return pWorld->GetFloatGameSetting(iSetting); }

static inline void SetEffectID(Effect* pEffect, short sEffectID) { pEffect->m_sEffectID = sEffectID; }
static inline void SetSkill(Effect* pEffect, char cSkill) { pEffect->m_cSkillID = cSkill; }
static inline void SetAttribute(Effect* pEffect, char cAttribute) { pEffect->m_cAttributeID = cAttribute; }
static inline void SetRange(Effect* pEffect, char cRange) { pEffect->m_cRangeType = cRange; }
static inline void SetRadius(Effect* pEffect, int iRadius) { pEffect->m_iRadius = iRadius; }
static inline void SetDuration(Effect* pEffect, int iDuration) { pEffect->m_iDuration = iDuration; }
static inline void SetMagnitudeMin(Effect* pEffect, int iMagnitude) { pEffect->m_iMagnitudeMin = iMagnitude; }
static inline void SetMagnitudeMax(Effect* pEffect, int iMagnitude) { pEffect->m_iMagnitudeMax = iMagnitude; }

static inline void SetText(Element* pElement, const char* pcText) { pElement->SetTextString(pcText); }

bool UI_EndInvisibilityFromMenu() {   // 0x0059c010
    AttemptPotionBrew();
    UI_RefreshAlchemyMenu();
    ((MobileActor*)g_pWorldController->GetMobilePlayer())->RemoveInvisibility();
    return true;
}

bool AttemptPotionBrew() {   // 0x0059c030
    Element* pMenu = UI_FindMenu((unsigned short)g_idMenuAlchemy);
    if (pMenu) {
        if (!GetStored(pMenu->Get58((unsigned short)g_idMenuAlchemy_mortar_slot), g_idMenuAlchemy_object)) {
            UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage45), 0, true);
            return false;
        }
        Element* pNameInput = pMenu->Get58((unsigned short)g_idMenuAlchemy_potion_name);
        const char* pcName = UI_GetTextWithoutCursor(pNameInput).c_str();
        if (!strcmp(pcName, g_szEmptyString)) {
            UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage37), 0, true);
            return false;
        }

        IteratedList* pIngredients = new IteratedList;
        Element* pSlotOne = pMenu->Get58((unsigned short)g_idMenuAlchemy_ingredient_one);
        Element* pSlotTwo = pMenu->Get58((unsigned short)g_idMenuAlchemy_ingredient_two);
        Element* pSlotThree = pMenu->Get58((unsigned short)g_idMenuAlchemy_ingredient_three);
        Element* pSlotFour = pMenu->Get58((unsigned short)g_idMenuAlchemy_ingredient_four);
        void* pOne = GetStored(pSlotOne, g_idMenuAlchemy_object);
        void* pTwo = GetStored(pSlotTwo, g_idMenuAlchemy_object);
        void* pThree = GetStored(pSlotThree, g_idMenuAlchemy_object);
        void* pFour = GetStored(pSlotFour, g_idMenuAlchemy_object);
        if (pOne && !pTwo && !pThree && !pFour) {
            UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage6a), 0, true);
            return false;
        }
        if (pTwo && !pOne && !pThree && !pFour) {
            UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage6a), 0, true);
            return false;
        }
        if (pThree && !pTwo && !pOne && !pFour) {
            UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage6a), 0, true);
            return false;
        }
        if (pFour && !pOne && !pTwo && !pThree) {
            UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage6a), 0, true);
            return false;
        }

        BaseObject* pObject;
        pObject = (BaseObject*)GetStored(pSlotOne, g_idMenuAlchemy_object);
        if (pObject) {
            Element* pAlchemyMenu = UI_FindMenu((unsigned short)g_idMenuAlchemy);
            if (!pAlchemyMenu || !pAlchemyMenu->Get58((unsigned short)g_idMenuAlchemy_mortar_slot)) return false;
            pIngredients->AddTail(pObject);
            InventoryTile* pTile = (InventoryTile*)GetStored(pSlotOne, g_idMenuAlchemy_thing);
            Element* pElement = pTile->GetElement();
            if (pElement) {
                if (pTile->GetCount() < 2) {
                    pSlotOne->SetProperty((Property)(unsigned short)g_idMenuAlchemy_object, IntegerValue(0), 1);
                    pSlotOne->SetProperty((Property)(unsigned short)g_idMenuAlchemy_thing, IntegerValue(0), 1);
                    g_pWorldController->m_pInventoryData->RemoveTile(pTile, true);
                    pSlotOne->DestroyChildren();
                } else {
                    pMenu->TimingUpdate();
                    Element* pCount = pElement->Get58((unsigned short)g_idMenuAlchemy_count);
                    if (pCount) {
                        char* pcText = g_kThreadSafeStringBuffer.Get();
                        int iCount = pTile->m_iCount - 1;
                        pTile->m_iCount = iCount;
                        sprintf(pcText, "%d", iCount);
                        SetText(pCount, pcText);
                    }
                    pMenu->PerformLayout(1);
                }
            }
        }

        pObject = (BaseObject*)GetStored(pSlotTwo, g_idMenuAlchemy_object);
        if (pObject) {
            Element* pAlchemyMenu = UI_FindMenu((unsigned short)g_idMenuAlchemy);
            if (!pAlchemyMenu || !pAlchemyMenu->Get58((unsigned short)g_idMenuAlchemy_mortar_slot)) return false;
            pIngredients->AddTail(pObject);
            InventoryTile* pTile = (InventoryTile*)GetStored(pSlotTwo, g_idMenuAlchemy_thing);
            Element* pElement = pTile->GetElement();
            if (pElement) {
                if (pTile->GetCount() < 2) {
                    pSlotTwo->SetProperty((Property)(unsigned short)g_idMenuAlchemy_object, IntegerValue(0), 1);
                    pSlotTwo->SetProperty((Property)(unsigned short)g_idMenuAlchemy_thing, IntegerValue(0), 1);
                    g_pWorldController->m_pInventoryData->RemoveTile(pTile, true);
                    pSlotTwo->DestroyChildren();
                } else {
                    pMenu->TimingUpdate();
                    Element* pCount = pElement->Get58((unsigned short)g_idMenuAlchemy_count);
                    if (pCount) {
                        char* pcText = g_kThreadSafeStringBuffer.Get();
                        int iCount = pTile->m_iCount - 1;
                        pTile->m_iCount = iCount;
                        sprintf(pcText, "%d", iCount);
                        SetText(pCount, pcText);
                    }
                    pMenu->PerformLayout(1);
                }
            }
        }

        pObject = (BaseObject*)GetStored(pSlotThree, g_idMenuAlchemy_object);
        if (pObject) {
            Element* pAlchemyMenu = UI_FindMenu((unsigned short)g_idMenuAlchemy);
            if (!pAlchemyMenu || !pAlchemyMenu->Get58((unsigned short)g_idMenuAlchemy_mortar_slot)) return false;
            pIngredients->AddTail(pObject);
            InventoryTile* pTile = (InventoryTile*)GetStored(pSlotThree, g_idMenuAlchemy_thing);
            Element* pElement = pTile->GetElement();
            if (pElement) {
                if (pTile->GetCount() < 2) {
                    pSlotThree->SetProperty((Property)(unsigned short)g_idMenuAlchemy_object, IntegerValue(0), 1);
                    pSlotThree->SetProperty((Property)(unsigned short)g_idMenuAlchemy_thing, IntegerValue(0), 1);
                    g_pWorldController->m_pInventoryData->RemoveTile(pTile, true);
                    pSlotThree->DestroyChildren();
                } else {
                    pMenu->TimingUpdate();
                    Element* pCount = pElement->Get58((unsigned short)g_idMenuAlchemy_count);
                    if (pCount) {
                        char* pcText = g_kThreadSafeStringBuffer.Get();
                        int iCount = pTile->m_iCount - 1;
                        pTile->m_iCount = iCount;
                        sprintf(pcText, "%d", iCount);
                        SetText(pCount, pcText);
                    }
                    pMenu->PerformLayout(1);
                }
            }
        }

        pObject = (BaseObject*)GetStored(pSlotFour, g_idMenuAlchemy_object);
        if (pObject) {
            Element* pAlchemyMenu = UI_FindMenu((unsigned short)g_idMenuAlchemy);
            if (!pAlchemyMenu || !pAlchemyMenu->Get58((unsigned short)g_idMenuAlchemy_mortar_slot)) return false;
            pIngredients->AddTail(pObject);
            InventoryTile* pTile = (InventoryTile*)GetStored(pSlotFour, g_idMenuAlchemy_thing);
            Element* pElement = pTile->GetElement();
            if (pElement) {
                if (pTile->GetCount() < 2) {
                    pSlotFour->SetProperty((Property)(unsigned short)g_idMenuAlchemy_object, IntegerValue(0), 1);
                    pSlotFour->SetProperty((Property)(unsigned short)g_idMenuAlchemy_thing, IntegerValue(0), 1);
                    g_pWorldController->m_pInventoryData->RemoveTile(pTile, true);
                    pSlotFour->DestroyChildren();
                } else {
                    pMenu->TimingUpdate();
                    Element* pCount = pElement->Get58((unsigned short)g_idMenuAlchemy_count);
                    if (pCount) {
                        char* pcText = g_kThreadSafeStringBuffer.Get();
                        int iCount = pTile->m_iCount - 1;
                        pTile->m_iCount = iCount;
                        sprintf(pcText, "%d", iCount);
                        SetText(pCount, pcText);
                    }
                    pMenu->PerformLayout(1);
                }
            }
        }

        IteratedList kEffects;
        Alchemy* pPotion = new Alchemy;
        Element* pMortarSlot = pMenu->Get58((unsigned short)g_idMenuAlchemy_mortar_slot);
        float fMortar = 0.0f;   // read, and never used
        float fAlembic = 0.0f;
        float fRetort = 0.0f;
        float fCalcinator = 0.0f;
        pObject = (BaseObject*)GetStored(pMortarSlot, g_idMenuAlchemy_object);
        if (pObject) fMortar = ((Object*)pObject)->GetQuality();
        pObject = (BaseObject*)GetStored(pMenu->Get58((unsigned short)g_idMenuAlchemy_alembic_slot), g_idMenuAlchemy_object);
        if (pObject) fAlembic = ((Object*)pObject)->GetQuality();
        pObject = (BaseObject*)GetStored(pMenu->Get58((unsigned short)g_idMenuAlchemy_calcinator_slot), g_idMenuAlchemy_object);
        if (pObject) fCalcinator = ((Object*)pObject)->GetQuality();
        pObject = (BaseObject*)GetStored(pMenu->Get58((unsigned short)g_idMenuAlchemy_retort_slot), g_idMenuAlchemy_object);
        if (pObject) fRetort = ((Object*)pObject)->GetQuality();

        // The effects that two of the ingredients share.
        int aiSkills[4];
        int aiAttributes[4];
        float fWeight = 0.0f;
        for (IteratedList::Node* p = pIngredients->GetFirst(); p; p = pIngredients->GetNext()) {
            int iSkill = -1;
            int iAttribute = -1;
            Ingredient* pFirst = (Ingredient*)p->GetData();
            fWeight += pFirst->m_fWeight;
            IteratedList::Node* pNext = p->m_pNext;
            while (pNext) {
                if (!pNext) break;
                Ingredient* pSecond = (Ingredient*)pNext->GetData();
                for (int i = 0; i < 4; i++) {
                    int iEffect = pFirst->m_aiEffects[i];
                    if (iEffect != -1) {
                        MagicEffect* pMagic = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iEffect);
                        if (UsesSkill(pMagic->m_iID)) iSkill = pFirst->m_aiEffectSkillIDs[i];
                        if (g_auiEffectFlags[pMagic->m_iID] & EFFECT_FLAG_TARGET_ATTRIBUTE) iAttribute = pFirst->m_aiEffectAttributeIDs[i];
                        for (int j = 0; j < 4; j++) {
                            int iOther = pSecond->m_aiEffects[j];
                            if (iOther != -1) {
                                MagicEffect* pShared = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iOther);
                                if (iOther == iEffect) {
                                    if (UsesSkill(pShared->m_iID)) {
                                        if (iSkill == pSecond->m_aiEffectSkillIDs[j] && !kEffects.Contains(pShared)) {
                                            kEffects.AddTail(pShared);
                                            aiSkills[kEffects.GetCount() - 1] = iSkill;
                                        }
                                    } else if (g_auiEffectFlags[pShared->m_iID] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                                        if (iAttribute == pSecond->m_aiEffectAttributeIDs[j] && !kEffects.Contains(pShared)) {
                                            kEffects.AddTail(pShared);
                                            aiAttributes[kEffects.GetCount() - 1] = iAttribute;
                                        }
                                    } else if (!kEffects.Contains(pShared)) {
                                        kEffects.AddTail(pShared);
                                    }
                                }
                            }
                        }
                    }
                }
                pNext = pNext->m_pNext;
            }
        }

        float fStrength = TES3_alchemySkillRoll();
        int iEffects = 0;
        int iSlot = 0;   // always the same as iEffects
        if (fStrength != -1.0f) {
            if (kEffects.GetCount() > 0) {
                for (unsigned int i = 0; i < kEffects.GetCount(); i++) {
                    float fBaseCost = ((MagicEffect*)kEffects.GetAt(i)->GetData())->m_fBaseMagickaCost;
                    int iEffect = ((MagicEffect*)kEffects.GetAt(i)->GetData())->m_iID;
                    int iDuration;
                    int iMagnitudeMin;
                    int iMagnitudeMax;
                    if (HasMagnitude(iEffect)) {
                        if (HasDuration(iEffect)) {
                            float fMagnitude = fStrength / GetSetting(g_pWorldController, GMST_fPotionT1MagMult) / fBaseCost;
                            float fDuration = fStrength / GetSetting(g_pWorldController, GMST_fPotionT1DurMult) / fBaseCost;
                            if (GetFlags(iEffect) & EFFECT_FLAG_HARMFUL) {
                                if (fAlembic != 0.0f) {
                                    if (fCalcinator != 0.0f) {
                                        float fFactor = fAlembic * 2.0f + fCalcinator * 3.0f;
                                        fMagnitude /= fFactor;
                                        fDuration /= fFactor;
                                    } else {
                                        float fFactor = fAlembic + 1.0f;
                                        fMagnitude /= fFactor;
                                        fDuration /= fFactor;
                                    }
                                } else if (fCalcinator != 0.0f) {
                                    fMagnitude += fCalcinator;
                                    fDuration += fCalcinator;
                                }
                            } else {
                                if (fRetort != 0.0f) {
                                    if (fCalcinator != 0.0f) {
                                        float fBonus = fRetort * 2.0f + fCalcinator;
                                        fMagnitude += fBonus;
                                        fDuration += fBonus;
                                    } else {
                                        fMagnitude += fRetort;
                                        fDuration += fRetort;
                                    }
                                } else if (fCalcinator != 0.0f) {
                                    fMagnitude += fCalcinator;
                                    fDuration += fCalcinator;
                                }
                            }
                            iMagnitudeMax = Round(fMagnitude);
                            iMagnitudeMin = Round(fMagnitude);
                            iDuration = Round(fDuration);
                            if (HasNoEffect(iMagnitudeMax, iDuration)) continue;
                        } else {
                            float fMagnitude = fStrength / GetSetting(g_pWorldController, GMST_fPotionT1MagMult) / fBaseCost;
                            if (GetFlags(iEffect) & EFFECT_FLAG_HARMFUL) {
                                if (fAlembic != 0.0f) {
                                    if (fCalcinator != 0.0f) fMagnitude /= fAlembic * 2.0f + fCalcinator * 3.0f;
                                    else fMagnitude /= fAlembic + 1.0f;
                                } else if (fCalcinator != 0.0f) {
                                    fMagnitude *= fCalcinator + 0.5f;
                                }
                            } else {
                                if (fRetort != 0.0f) {
                                    if (fCalcinator != 0.0f)
                                        fMagnitude = fMagnitude + ((fCalcinator + fRetort) * 0.66666669f + 0.5f);
                                    else fMagnitude *= fRetort + 0.5f;
                                } else if (fCalcinator != 0.0f) {
                                    fMagnitude *= fCalcinator + 0.5f;
                                }
                            }
                            iMagnitudeMax = Round(fMagnitude);
                            iMagnitudeMin = Round(fMagnitude);
                            iDuration = 1;
                            if (HasNoEffect(iMagnitudeMax, iDuration)) continue;
                        }
                    } else if (HasDuration(iEffect)) {
                        float fDuration = fStrength / GetSetting(g_pWorldController, GMST_fPotionT1DurMult) / fBaseCost;
                        if (g_auiEffectFlags[(short)iEffect] & EFFECT_FLAG_HARMFUL) {
                            if (fAlembic != 0.0f) {
                                if (fCalcinator != 0.0f) fDuration /= fAlembic * 2.0f + fCalcinator * 3.0f;
                                else fDuration /= fAlembic + 1.0f;
                            } else if (fCalcinator != 0.0f) {
                                fDuration *= fCalcinator + 0.5f;
                            }
                        } else {
                            if (fRetort != 0.0f) {
                                if (fCalcinator != 0.0f)
                                    fDuration = fDuration + ((fCalcinator + fRetort) * 0.66666669f + 0.5f);
                                else fDuration *= fRetort + 0.5f;
                            } else if (fCalcinator != 0.0f) {
                                fDuration *= fCalcinator + 0.5f;
                            }
                        }
                        iMagnitudeMax = 1;
                        iMagnitudeMin = 1;
                        iDuration = Round(fDuration);
                        if (HasNoEffect(iMagnitudeMax, iDuration)) continue;
                    } else {
                        iMagnitudeMax = 1;
                        iMagnitudeMin = 1;
                        iDuration = 1;
                    }
                    Effect& kEffect = pPotion->m_akEffects[iSlot];
                    SetEffectID(&pPotion->m_akEffects[iSlot], iEffect);
                    SetSkill(&pPotion->m_akEffects[iSlot], aiSkills[i]);
                    SetMagnitudeMin(&kEffect, iMagnitudeMin);
                    SetAttribute(&kEffect, aiAttributes[i]);
                    SetDuration(&kEffect, iDuration);
                    SetRange(&kEffect, 0);
                    SetRadius(&kEffect, 0);
                    SetMagnitudeMax(&kEffect, iMagnitudeMax);
                    iSlot++;
                    iEffects++;
                }

                if (!iEffects) {
                    UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage8), 0, true);
                    delete pIngredients;
                    delete pPotion;
                    return true;
                }

                pPotion->SetName(UI_GetTextWithoutCursor(pNameInput).c_str());
                pPotion->m_usValue = (unsigned short)(g_pWorldController->GetGameSettingValue(GMST_iAlchemyMod) * fStrength);
                pPotion->m_fWeight = fWeight / GetStoredInt(pMenu, g_idMenuAlchemy_number_icons);
                switch (TES3_Rand(0) % 6) {
                case 1:
                    pPotion->SetModelPath("m\\Misc_Potion_Bargain_01.nif");
                    pPotion->SetIcon("m\\Tx_potion_bargain_01.tga");
                    break;
                case 2:
                    pPotion->SetModelPath("m\\Misc_Potion_Cheap_01.nif");
                    pPotion->SetIcon("m\\Tx_potion_cheap_01.tga");
                    break;
                case 3:
                    pPotion->SetModelPath("m\\Misc_Potion_Exclusive_01.nif");
                    pPotion->SetIcon("m\\Tx_potion_exclusive_01.tga");
                    break;
                case 4:
                    pPotion->SetModelPath("m\\Misc_Potion_Fresh_01.nif");
                    pPotion->SetIcon("m\\Tx_potion_fresh_01.tga");
                    break;
                case 5:
                    pPotion->SetModelPath("m\\Misc_Potion_Quality_01.nif");
                    pPotion->SetIcon("m\\Tx_potion_quality_01.tga");
                    break;
                default:
                    pPotion->SetModelPath("m\\Misc_Potion_Standard_01.nif");
                    pPotion->SetIcon("m\\Tx_potion_standard_01.tga");
                    break;
                }

                float fProgress = g_pDataHandler->GetNonDynamicData()->GetSkill(SKILL_ALCHEMY)->m_afProgressActions[0];
                g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_ALCHEMY, fProgress);

                // A potion that is the same as a known one only gives that one its name.
                ReferenceList* pObjects = g_pDataHandler->GetNonDynamicData()->m_pObjects;
                Alchemy* pOther = (Alchemy*)pObjects->GetHead();
                bool bKnown = false;
                for (; pOther; pOther = (Alchemy*)pObjects->GetNext((Reference*)pOther)) {
                    if (pOther->m_kObjectType.Get() == OBJECT_TYPE_ALCHEMY && pOther->IsSamePotion(pPotion)) {
                        bKnown = true;
                        pOther->SetName(pPotion->GetName());
                        break;
                    }
                }

                InventoryTile* pTile = new InventoryTile;
                if (!bKnown) {
                    g_pDataHandler->GetNonDynamicData()->AddNewObject(pPotion);
                    g_pWorldController->GetMobilePlayer()->GetNPCInstance()->GetInventory()->AddItemCount(
                        g_pWorldController->GetMobilePlayer(), pPotion, 1, false);
                    pTile->SetFromStack(pPotion, 0, TILE_TYPE_INVENTORY, 0, 1, 0);
                } else {
                    delete pPotion;
                    g_pWorldController->GetMobilePlayer()->GetNPCInstance()->GetInventory()->AddItemCount(
                        g_pWorldController->GetMobilePlayer(), pOther, 1, false);
                    pTile->SetFromStack(pOther, 0, TILE_TYPE_INVENTORY, 0, 1, 0);
                }
                pTile->SetFlags(1);
                pTile->m_iCount = 1;
                InventoryTileSource* pSource = (InventoryTileSource*)pTile->m_pUnknown08->GetFirst()->GetData();
                pSource->m_iCount = 1;
                pSource->m_iTotal = 1;
                g_pWorldController->m_pInventoryData->m_vecTiles.push_back(pTile);
                UI_ShowMessageBox(SETTING_TEXT(GMST_sPotionSuccess), 0, true);
                delete pIngredients;
                g_pDataHandler->AddSoundById("potion success", 0, 0, EffectsVolume(), 1.0f, 0);
            } else {
                return false;
            }
        } else {
            UI_ShowMessageBox(SETTING_TEXT(GMST_sNotifyMessage8), 0, true);
            g_pDataHandler->AddSoundById("potion fail", 0, 0, EffectsVolume(), 1.0f, 0);
            delete pIngredients;
            delete pPotion;
        }
        return true;
    }
    return false;
}
