// Two Element setters that pass a string by value.
#include <string>
#include <game/ui.h>

// The setters that take the string by value; inlined construction.
void Element::SetText(const char* pcText) {
    SetTextString(pcText);
}

void Element::SetIcon(const char* pcPath) {
    SetFilename(pcPath);
}
