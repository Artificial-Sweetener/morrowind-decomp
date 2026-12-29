// TES3::NonDynamicData: the TestModels console command.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/object.h>
#include <game/object_type_index.h>
#include <game/reference.h>
#include <game/string_buffer.h>

int ResolveAssetPath(const char* pcPath, char* pcOut);   // 0x0047a960

// Objects whose model is there are fine. Otherwise the "x" version of the model
// (the one with animations) has to be there, without embedded textures.
void NonDynamicData::TestModels() {
    char acDrive[_MAX_DRIVE];
    char acDirectory[_MAX_PATH];
    char acExtension[_MAX_EXT];
    char acName[512];
    for (Object* pObject = m_pObjects->GetHead(); pObject; pObject = pObject->GetNextInList()) {
        if (pObject->GetDeleted()) continue;
        int iType = pObject->m_kObjectType.Get();
        int iIndex;
        for (iIndex = 0; iIndex < OBJECT_TYPE_COUNT; iIndex++) {
            if (g_aiObjectTypeTags[iIndex] == iType) break;
        }
        if (iIndex < OBJECT_TYPE_COUNT) {
            if (strlen(pObject->GetModelPath())) {
                char* pcPath = g_kThreadSafeStringBuffer.Get();
                sprintf(pcPath, "Meshes\\%s", pObject->GetModelPath());
                if (!ResolveAssetPath(pcPath, 0)) {
                    _splitpath(pObject->GetModelPath(), acDrive, acDirectory, acName, acExtension);
                    sprintf(pcPath, "x%s", acName);
                    strcpy(acName, pcPath);
                    sprintf(pcPath, "Meshes\\%s", acDirectory);
                    strcpy(acDirectory, pcPath);
                    _makepath(pcPath, acDrive, acDirectory, acName, acExtension);
                    if (!ResolveAssetPath(pcPath, 0)) {
                        ReportWarning("Model \"%s\" not found for %s \"%s\".\r\n", pObject->GetModelPath(),
                            g_apcObjectTypeNames[iIndex], pObject->GetObjectID());
                    } else {
                        CheckEmbeddedTextures(pcPath);
                    }
                }
            }
        } else {
            ReportWarning("Object \"%s\" invalid type.\r\n", pObject->GetObjectID());
        }
    }
}
