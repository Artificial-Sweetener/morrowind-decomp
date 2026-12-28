// Two Element setters that pass a string by value.
#include <string>
#include <game/ui.h>

// The setters that take the string by value; inlined construction.
struct ElementStringSink {
    void SetTextValue(std::string strText);     // 0x00580d20
    void SetIconValue(std::string strPath);     // 0x0058af10
};

void Element::SetText(const char* pcText) {
    ((ElementStringSink*)this)->SetTextValue(pcText);
}

void Element::SetIcon(const char* pcPath) {
    ((ElementStringSink*)this)->SetIconValue(pcPath);
}
