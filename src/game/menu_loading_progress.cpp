// UI_UpdateLoadingMenu: the progress bar, and a new splash screen every
// five seconds.
#include <game/loading_bar.h>

bool UI_UpdateLoadingMenu(float fPercent) {
    return MoveLoadingBar(fPercent);
}
