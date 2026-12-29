// TES3::NonDynamicData: loading the animations that people share.
#include <stdio.h>
#include <string.h>
#include <game/anim_group.h>
#include <game/animation_group.h>
#include <game/body_part_nodes.h>
#include <game/data_loader.h>
#include <game/debug.h>
#include <game/keyframe_sequence.h>
#include <game/mesh_data.h>
#include <game/node_properties.h>
#include <game/string_buffer.h>
#include <ni/NiNode.h>

bool HasKeyframeFile(const char* pcModelPath);   // 0x0047d640
void GetSplitModelPath(const char* pcModelPath, const char* pcExtension, char* pcResult, bool bWithDataFiles);   // 0x0047d870

extern const char* g_apcSexNames[2];   // 0x00792674

// Which groups a base animation must have (1) and must not have (-1), for the
// third person and the first person.
extern const signed char g_aacBaseAnimationGroupRules[ANIM_GROUP_COUNT][2];   // 0x007a6008: working name

inline const char* NonDynamicData::GetBaseAnimationFile(int iSex, int iFirstPerson) {
    switch (iSex) {
    case 0:
        return iFirstPerson == 1 ? "base_anim.1st.nif" : "base_anim.nif";
    case 1:
        if (iFirstPerson == 1) return "base_anim_female.1st.nif";
        return "base_anim_female.nif";
    }
    return 0;
}

static inline const char* GetBaseBeastAnimationFile(int iIndex) {
    switch (iIndex) {
    case 0: return "base_animKnA.nif";
    case 1: return "base_animKnA.1st.nif";
    case 2: return "argonian_swimKnA.nif";
    }
    return 0;
}

static inline void TraceClearing(NonDynamicData* pData, int iSex, int iFirstPerson) {
    DebugTrace("Clearing 3D for baseanim '%s'.", pData->GetBaseAnimationFile(iSex, iFirstPerson));
}
static inline void ReleaseBaseSkeleton(NonDynamicData* pData, int iSex, int iFirstPerson) {
    TraceClearing(pData, iSex, iFirstPerson);
    pData->m_pMeshData->ReleaseMesh(pData->m_aspBaseSkeletons[iSex * 2 + iFirstPerson]);
    pData->m_aspBaseSkeletons[iSex * 2 + iFirstPerson] = 0;
}

static inline void ReleaseBaseBeastSkeleton(NonDynamicData* pData, int iIndex) {
    DebugTrace("Clearing 3D for baseanim '%s'.", GetBaseBeastAnimationFile(iIndex));
    pData->m_pMeshData->ReleaseMesh(pData->m_aspBaseBeastSkeletons[iIndex]);
    pData->m_aspBaseBeastSkeletons[iIndex] = 0;
}

void DataLoader::LoadBaseAnimations() {
    char* pcName = g_kThreadSafeStringBuffer.Get();
    char* pcPath = g_kThreadSafeStringBuffer.GetSecondary();
    int i;
    for (int iSex = 0; iSex < 2; iSex++) {
        for (int iFirstPerson = 0; iFirstPerson < 2; iFirstPerson++) {
            // The skeleton goes twice; the keyframes are never given back.
            if (m_apBaseAnimations[iSex * 2 + iFirstPerson]) ReleaseBaseSkeleton(this, iSex, iFirstPerson);
            memset(m_apBaseAnimationGroups[iSex * 2 + iFirstPerson], 0, sizeof(m_apBaseAnimationGroups[0]));
            if (m_aspBaseSkeletons[iSex * 2 + iFirstPerson]) ReleaseBaseSkeleton(this, iSex, iFirstPerson);

            if (HasKeyframeFile(GetBaseAnimationFile(iSex, iFirstPerson))) {
                sprintf(pcName, "%s Base Anim", g_apcSexNames[iSex]);
                m_apBaseAnimations[iSex * 2 + iFirstPerson] = m_pMeshData->LoadKeyframes(GetBaseAnimationFile(iSex, iFirstPerson), pcName);
                if (m_apBaseAnimations[iSex * 2 + iFirstPerson]) {
                    for (AnimationGroup* pGroup = m_apBaseAnimations[iSex * 2 + iFirstPerson]->m_pAnimationGroups; pGroup; pGroup = pGroup->m_pNextGroup) {
                        m_apBaseAnimationGroups[iSex * 2 + iFirstPerson][pGroup->m_ucGroup] = pGroup;
                    }
                }
                GetSplitModelPath(GetBaseAnimationFile(iSex, iFirstPerson), "NIF", pcPath, false);
                m_aspBaseSkeletons[iSex * 2 + iFirstPerson] = m_pMeshData->LoadMesh(pcPath);
                if (m_aspBaseSkeletons[iSex * 2 + iFirstPerson]) {
                    NODE_PROPERTIES(m_aspBaseSkeletons[iSex * 2 + iFirstPerson])->SetName(GetBaseAnimationFile(iSex, iFirstPerson));
                    DetachBoundingBox(m_aspBaseSkeletons[iSex * 2 + iFirstPerson], true);
                    m_aspBaseSkeletons[iSex * 2 + iFirstPerson]->Update(0.0f, false, true);
                }
            }
            if (iSex == 0) {
                for (i = 0; i < ANIM_GROUP_COUNT; i++) {
                    if (g_aacBaseAnimationGroupRules[i][iFirstPerson] == 1 && !m_apBaseAnimationGroups[iSex * 2 + iFirstPerson][i]) {
                        ReportWarning("Missing required anim group (%s) in \"%s\".\r\n", g_apcAnimationGroupNames[i], GetBaseAnimationFile(iSex, iFirstPerson));
                    } else if (g_aacBaseAnimationGroupRules[i][iFirstPerson] == -1 && m_apBaseAnimationGroups[iSex * 2 + iFirstPerson][i]) {
                        ReportWarning("Please remove anim group (%s) in \"%s\".\r\n", g_apcAnimationGroupNames[i], GetBaseAnimationFile(iSex, iFirstPerson));
                    }
                }
            }
        }
    }

    for (int iBeast = 0; iBeast < 3; iBeast++) {
        if (m_apBaseBeastAnimations[iBeast]) ReleaseBaseBeastSkeleton(this, iBeast);
        memset(m_apBaseBeastAnimationGroups[iBeast], 0, sizeof(m_apBaseBeastAnimationGroups[0]));
        if (m_aspBaseBeastSkeletons[iBeast]) ReleaseBaseBeastSkeleton(this, iBeast);

        if (HasKeyframeFile(GetBaseBeastAnimationFile(iBeast))) {
            m_apBaseBeastAnimations[iBeast] = m_pMeshData->LoadKeyframes(GetBaseBeastAnimationFile(iBeast), GetBaseBeastAnimationFile(iBeast));
            if (m_apBaseBeastAnimations[iBeast]) {
                for (AnimationGroup* pGroup = m_apBaseBeastAnimations[iBeast]->m_pAnimationGroups; pGroup; pGroup = pGroup->m_pNextGroup) {
                    m_apBaseBeastAnimationGroups[iBeast][pGroup->m_ucGroup] = pGroup;
                }
            }
            GetSplitModelPath(GetBaseBeastAnimationFile(iBeast), "NIF", pcPath, false);
            m_aspBaseBeastSkeletons[iBeast] = m_pMeshData->LoadMesh(pcPath);
            if (m_aspBaseBeastSkeletons[iBeast]) {
                NODE_PROPERTIES(m_aspBaseBeastSkeletons[iBeast])->SetName(GetBaseBeastAnimationFile(iBeast));
                DetachBoundingBox(m_aspBaseBeastSkeletons[iBeast], true);
                m_aspBaseBeastSkeletons[iBeast]->Update(0.0f, false, true);
            }
        }
        // Checks the first of the three each time, by the third-person rules.
        for (i = 0; i < ANIM_GROUP_COUNT; i++) {
            if (g_aacBaseAnimationGroupRules[i][0] == 1 && !m_apBaseBeastAnimationGroups[0][i]) {
                ReportWarning("Missing required anim group (%s) in \"%s\".\r\n", g_apcAnimationGroupNames[i], GetBaseBeastAnimationFile(0));
            } else if (g_aacBaseAnimationGroupRules[i][0] == -1 && m_apBaseBeastAnimationGroups[0][i]) {
                ReportWarning("Please remove anim group (%s) in \"%s\".\r\n", g_apcAnimationGroupNames[i], GetBaseBeastAnimationFile(0));
            }
        }
    }
}
