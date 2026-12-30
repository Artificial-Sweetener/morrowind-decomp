// TES3::AIPlanner: removing and replacing packages.
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/mobile.h>

// The active package, if its slot is filled. The slot is read twice, to test it and to
// return it, which decides the registers of RemovePackage.
static inline AIPackage* FindActivePackage(AIPlanner* pPlanner) {
    if (pPlanner->m_iNextOpenPackageIndex && pPlanner->m_iCurrentPackageIndex != -1 && pPlanner->m_apPackages[pPlanner->m_iCurrentPackageIndex]) {
        return pPlanner->m_apPackages[pPlanner->m_iCurrentPackageIndex];
    }
    return 0;
}

static inline void FinishPackage(AIPackage* pPackage) {
    pPackage->SetDone(true);
    pPackage->Finalize();
}

void AIPlanner::RemovePackages(bool bAll) {   // 0x00564b30
    if (!bAll && m_iNextOpenPackageIndex == 1 && m_pMobileActor && m_pMobileActor->GetBaseAIPackageConfig()) return;
    AIPackage* pPackage = FindActivePackage(this);
    if (pPackage) {
        if (!m_pMobileActor) pPackage->SetOwningActor(0);
        FinishPackage(pPackage);
    }
    for (int i = 0; i < m_iNextOpenPackageIndex; i++) {
        delete m_apPackages[i];
        m_apPackages[i] = 0;
    }
    m_iNextOpenPackageIndex = 0;
}

void AIPlanner::RemovePackage(int iIndex) {   // 0x00564bd0
    AIPackage* pPackage = FindActivePackage(this);
    if (pPackage && m_apPackages[iIndex] == pPackage) FinishPackage(pPackage);
    for (int i = 0; i < m_iNextOpenPackageIndex; i++) {
        if (i == iIndex) {
            delete m_apPackages[i];
            m_apPackages[i] = 0;
            break;
        }
    }
    CompactPackages();
}

void AIPlanner::RemoveCurrentPackage() {
    if (m_iCurrentPackageIndex > -1) {
        AIPackage* pPackage = FindActivePackage(this);
        if (pPackage) FinishPackage(pPackage);
        delete m_apPackages[m_iCurrentPackageIndex];
        m_apPackages[m_iCurrentPackageIndex] = 0;
        CompactPackages();
    }
}

void AIPlanner::AddPackage(AIPackage* pPackage) {
    AIPackage* pCurrent = FindActivePackage(this);
    if (pCurrent) FinishPackage(pCurrent);
    m_pMobileActor->m_sGreetDuration = 0;
    if (m_iNextOpenPackageIndex < 32) {
        m_apPackages[m_iNextOpenPackageIndex] = pPackage;
        m_iNextOpenPackageIndex++;
    }
    if (m_iCurrentPackageIndex > m_iNextOpenPackageIndex - 1) m_iCurrentPackageIndex = m_iNextOpenPackageIndex - 1;
    if (m_iCurrentPackageIndex < 0) m_iCurrentPackageIndex = 0;
    m_iCurrentPackageIndex = (short)(m_iNextOpenPackageIndex - 1);
}
