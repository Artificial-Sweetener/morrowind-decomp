// Small helpers that forward to named callees, on classes that are not identified yet; class and
// member names are working names.
#include <game/iterated_list.h>
#include <game/load_screen_manager.h>
#include <game/object.h>
#include <game/ni_matrix.h>

struct LoadScreenOwner {
    char m_pad00[0x108];
    LoadScreenManager* m_pLoadScreen;           // +0x108
    void ClearMovie();                          // 0x00419650
};

void LoadScreenOwner::ClearMovie() {
    if (m_pLoadScreen) m_pLoadScreen->ClearMovieState(1);
}

struct MatrixHolder2C {
    char m_pad00[0x2C];
    NiMatrix3 m_kMatrix;                        // +0x2C
    void SetMatrix(const NiMatrix3& rMatrix);   // 0x0050e020
};

void MatrixHolder2C::SetMatrix(const NiMatrix3& rMatrix) {
    m_kMatrix.Assign(rMatrix);
}
