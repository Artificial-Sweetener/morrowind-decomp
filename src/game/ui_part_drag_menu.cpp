// Builds the border, title, and resize hit areas for a draggable menu.
#include <game/ui_parts.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idPartDragMenu;   // Draggable frame part ID.
extern UI_ID g_idPartDragMenu_bottom_center_grow;
extern UI_ID g_idPartDragMenu_bottom_frame;
extern UI_ID g_idPartDragMenu_bottom_left_grow;
extern UI_ID g_idPartDragMenu_bottom_right_grow;
extern UI_ID g_idPartDragMenu_center_frame;
extern UI_ID g_idPartDragMenu_curr_x;
extern UI_ID g_idPartDragMenu_curr_y;
extern UI_ID g_idPartDragMenu_drag_frame;
extern UI_ID g_idPartDragMenu_last_click;
extern UI_ID g_idPartDragMenu_left_grow;
extern UI_ID g_idPartDragMenu_left_title_block;
extern UI_ID g_idPartDragMenu_main;
extern UI_ID g_idPartDragMenu_on_end_drag;
extern UI_ID g_idPartDragMenu_on_end_resize;
extern UI_ID g_idPartDragMenu_right_grow;
extern UI_ID g_idPartDragMenu_right_title_block;
extern UI_ID g_idPartDragMenu_thick_border;
extern UI_ID g_idPartDragMenu_title;
extern UI_ID g_idPartDragMenu_title_tint;
extern UI_ID g_idPartDragMenu_top_center_grow;
extern UI_ID g_idPartDragMenu_top_frame;
extern UI_ID g_idPartDragMenu_top_left_grow;
extern UI_ID g_idPartDragMenu_top_right_grow;
extern bool g_bUnknown7B2CB4;
extern bool g_bUnknown7B2CB5;

extern "C" bool __cdecl R_0063cc50();
extern "C" bool __cdecl R_0063cc60(int, int, int, int, int);
bool UI_DragMenuStartResize(Element*, int, int, int, int);
bool UI_DragMenuEndResize(Element*);
bool UI_DragMenuResize(Element*, int, int, int, Element*);   // 0x0063cd90
bool UI_DragMenuStartDrag(Element*, int, int, int, int);
bool UI_DragWindow(Element*, int, int, int);
bool UI_DragMenuClick(Element*, int, int, int, int);
bool UI_SaveMenuGeometry(Element*, int, int, int, Element*);
bool UI_MoveMenuHome(Element*);   // 0x0063d830
bool UI_KeepMenuPosition(Element*);
bool UI_RaiseAndSelect(Element*, int, int, int, int);
bool UI_DragMenuTitleProperty(Element*, UI_ID, PropertyValue, unsigned char);

// The property wrapper for pre-set callbacks.
class F0063e3e0 {
public:
    void Run(int a0, int a1);
};

static inline void SetFrameInt(Element* pElement, Property eProperty, int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    pElement->SetProperty(eProperty, kValue, 1);
}

static inline void SetFrameProperty(Element* pElement, Property eProperty, Property eValue) {
    PropertyValue kValue;
    kValue.m_iInteger = eValue;
    pElement->SetProperty(eProperty, kValue, 0x10);
}

static inline void SetFrameFloat(Element* pElement, Property eProperty, float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    pElement->SetProperty(eProperty, kValue, 2);
}

static inline void SetFrameHandler(Element* pElement, Property eProperty, void* pfnHandler) {
    pElement->SetProperty(eProperty, (int)pfnHandler, 0x20);
}

static inline void SetGrowEvents(Element* pElement) {
    SetFrameHandler(pElement, UI_PROPERTY_IDLE, (void*)R_0063cc50);
    SetFrameHandler(pElement, UI_PROPERTY_OVER, (void*)R_0063cc60);
    SetFrameHandler(pElement, UI_PROPERTY_PRESSED, (void*)UI_DragMenuStartResize);
    SetFrameHandler(pElement, UI_PROPERTY_RELEASE, (void*)UI_DragMenuEndResize);
    SetFrameHandler(pElement, UI_PROPERTY_CLICK, (void*)UI_DragMenuEndResize);
    SetFrameHandler(pElement, UI_PROPERTY_STILL_PRESSED, (void*)UI_DragMenuResize);
}

void UI_CreatePartDragMenu(Element* pElement) {   // 0x0063b5e0
    Element* pParent = pElement->m_pParent;
    pElement->ReleaseContents(1);
    pElement->Reinitialize();
    pElement->ReattachToParent(pParent);

    bool bSavedFlag = g_bUnknown7B2CB4;
    bool bSavedPropertyMark = g_bUnknown7B2CB5;
    g_bUnknown7B2CB4 = false;
    g_bUnknown7B2CB5 = false;
    pElement->TimingUpdate();
    pElement->CreateRect(g_idPartDragMenu, true, false);

    g_bUnknown7B2CB5 = true;
    PropertyValue kPart;
    kPart.m_eProperty = g_idPartDragMenu;
    pElement->SetProperty(UI_PROPERTY_IS_PART, kPart, 0x10);
    g_bUnknown7B2CB5 = false;
    SetFrameInt(pElement, UI_PROPERTY_MIN_WIDTH, 50);
    SetFrameInt(pElement, UI_PROPERTY_MIN_HEIGHT, 50);
    SetFrameInt(pElement, UI_PROPERTY_MAX_WIDTH, g_pWorldController->m_iViewWidth);
    SetFrameInt(pElement, UI_PROPERTY_MAX_HEIGHT, g_pWorldController->m_iViewHeight);
    SetFrameInt(pElement, UI_PROPERTY_X_LOC, -50);
    SetFrameInt(pElement, UI_PROPERTY_Y_LOC, 50);
    SetFrameProperty(pElement, UI_PROPERTY_DRAGABLE, UI_PROPERTY_TRUE);
    SetFrameProperty(pElement, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM);
    pElement->SetPaletteColour(UI_PROPERTY_BACKGROUND_COLOR);
    SetFrameProperty(pElement, UI_PROPERTY_USE_GLOBAL_ALPHA, UI_PROPERTY_TRUE);
    SetFrameHandler(pElement, UI_PROPERTY_MOVE_HOME, (void*)UI_MoveMenuHome);
    SetFrameHandler(pElement, UI_PROPERTY_MOVE_ABROAD, (void*)UI_KeepMenuPosition);
    SetFrameHandler(pElement, UI_PROPERTY_FOCUS, (void*)UI_RaiseAndSelect);
    SetFrameHandler(pElement, UI_PROPERTY_BECOME_FRONT, (void*)ReturnTrueHandler);
    SetFrameHandler(pElement, UI_PROPERTY_LEAVE_FRONT, (void*)ReturnTrueHandler);

    Element* pTopLevel = pElement->GetTopLevelParent();
    SetFrameHandler(pTopLevel, g_idPartDragMenu_on_end_drag, (void*)UI_SaveMenuGeometry);
    SetFrameHandler(pTopLevel, g_idPartDragMenu_on_end_resize, (void*)UI_SaveMenuGeometry);

    Element* pOuterBorder = pElement->CreateNif(g_idPartDragMenu_thick_border, "menu_thick_border.NIF", false);
    pOuterBorder->m_fWidthProportional = 1.0f;
    pOuterBorder->m_fHeightProportional = 1.0f;
    SetFrameProperty(pOuterBorder, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM);

    Element* pTopFrame = pOuterBorder->CreateBlock(g_idPartDragMenu_top_frame, false);
    pTopFrame->m_fWidthProportional = 1.0f;
    pTopFrame->SetAutoHeight(true);

    Element* pTopLeft = pTopFrame->CreateBlock(g_idPartDragMenu_top_left_grow, false);
    SetFrameInt(pTopLeft, UI_PROPERTY_WIDTH, 16);
    SetFrameInt(pTopLeft, UI_PROPERTY_HEIGHT, 4);
    SetGrowEvents(pTopLeft);

    Element* pTopEdge = pTopFrame->CreateBlock(g_idPartDragMenu_top_center_grow, false);
    pTopEdge->m_fWidthProportional = 1.0f;
    SetFrameInt(pTopEdge, UI_PROPERTY_HEIGHT, 4);
    SetFrameFloat(pTopEdge, UI_PROPERTY_ALIGN_X, -1.0f);
    SetGrowEvents(pTopEdge);

    Element* pTopRight = pTopFrame->CreateBlock(g_idPartDragMenu_top_right_grow, false);
    SetFrameInt(pTopRight, UI_PROPERTY_WIDTH, 16);
    SetFrameInt(pTopRight, UI_PROPERTY_HEIGHT, 4);
    SetGrowEvents(pTopRight);

    Element* pCenterFrame = pOuterBorder->CreateBlock(g_idPartDragMenu_center_frame, false);
    pCenterFrame->m_fWidthProportional = 1.0f;
    pCenterFrame->m_fHeightProportional = 1.0f;

    Element* pLeftEdge = pCenterFrame->CreateBlock(g_idPartDragMenu_left_grow, false);
    SetFrameInt(pLeftEdge, UI_PROPERTY_WIDTH, 4);
    pLeftEdge->m_fHeightProportional = 1.0f;
    SetFrameProperty(pLeftEdge, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM);
    SetFrameFloat(pLeftEdge, UI_PROPERTY_ALIGN_Y, -1.0f);
    SetGrowEvents(pLeftEdge);

    Element* pLeftUpperCorner = pLeftEdge->CreateBlock(g_idPartDragMenu_top_left_grow, false);
    SetFrameInt(pLeftUpperCorner, UI_PROPERTY_WIDTH, 4);
    SetFrameInt(pLeftUpperCorner, UI_PROPERTY_HEIGHT, 12);
    SetGrowEvents(pLeftUpperCorner);

    Element* pLeftLowerCorner = pLeftEdge->CreateBlock(g_idPartDragMenu_bottom_left_grow, false);
    SetFrameInt(pLeftLowerCorner, UI_PROPERTY_WIDTH, 4);
    SetFrameInt(pLeftLowerCorner, UI_PROPERTY_HEIGHT, 12);
    SetGrowEvents(pLeftLowerCorner);

    Element* pDragFrame = pCenterFrame->CreateBlock(g_idPartDragMenu_drag_frame, false);
    pDragFrame->m_fWidthProportional = 1.0f;
    pDragFrame->m_fHeightProportional = 1.0f;
    SetFrameProperty(pDragFrame, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM);

    Element* pTitleTint = pDragFrame->CreateRect(g_idPartDragMenu_title_tint, false, false);
    pTitleTint->m_fWidthProportional = 1.0f;
    pTitleTint->SetAutoHeight(true);
    SetFrameFloat(pTitleTint, UI_PROPERTY_RED, 0.0f);
    SetFrameFloat(pTitleTint, UI_PROPERTY_GREEN, 0.0f);
    SetFrameFloat(pTitleTint, UI_PROPERTY_BLUE, 0.0f);
    SetFrameFloat(pTitleTint, UI_PROPERTY_ALPHA, 0.0f);
    SetFrameFloat(pTitleTint, UI_PROPERTY_ALIGN_Y, 0.5f);
    SetFrameHandler(pTitleTint, UI_PROPERTY_PRESSED, (void*)UI_DragMenuStartDrag);
    SetFrameHandler(pTitleTint, UI_PROPERTY_STILL_PRESSED, (void*)UI_DragWindow);
    SetFrameHandler(pTitleTint, UI_PROPERTY_CLICK, (void*)UI_DragMenuClick);
    SetFrameHandler(pTitleTint, UI_PROPERTY_RELEASE, (void*)UI_DragMenuClick);
    SetFrameFloat(pTitleTint, g_idPartDragMenu_last_click, 0.0f);

    Element* pLeftTitleBlock = pTitleTint->CreateNif(g_idPartDragMenu_left_title_block, "menu_head_block.NIF", false);
    pLeftTitleBlock->m_fWidthProportional = 1.0f;
    pLeftTitleBlock->m_fHeightProportional = 1.0f;
    SetFrameProperty(pLeftTitleBlock, UI_PROPERTY_PRESSED, UI_PROPERTY_INHERIT);
    SetFrameProperty(pLeftTitleBlock, UI_PROPERTY_STILL_PRESSED, UI_PROPERTY_INHERIT);
    SetFrameProperty(pLeftTitleBlock, UI_PROPERTY_CLICK, UI_PROPERTY_INHERIT);
    SetFrameProperty(pLeftTitleBlock, UI_PROPERTY_RELEASE, UI_PROPERTY_INHERIT);

    Element* pTitle = pTitleTint->CreateLabel(g_idPartDragMenu_title, g_szEmptyString, false, false);
    SetFrameProperty(pTitle, UI_PROPERTY_TEXT_INHERIT, UI_PROPERTY_TRUE);
    SetFrameInt(pTitle, UI_PROPERTY_BORDER_LEFT, 10);
    SetFrameInt(pTitle, UI_PROPERTY_BORDER_RIGHT, 10);
    SetFrameInt(pTitle, UI_PROPERTY_BORDER_BOTTOM, 3);
    SetFrameProperty(pTitle, UI_PROPERTY_PRESSED, UI_PROPERTY_INHERIT);
    SetFrameProperty(pTitle, UI_PROPERTY_STILL_PRESSED, UI_PROPERTY_INHERIT);
    SetFrameProperty(pTitle, UI_PROPERTY_CLICK, UI_PROPERTY_INHERIT);
    SetFrameProperty(pTitle, UI_PROPERTY_RELEASE, UI_PROPERTY_INHERIT);

    Element* pRightTitleBlock = pTitleTint->CreateNif(g_idPartDragMenu_right_title_block, "menu_head_block.NIF", false);
    pRightTitleBlock->m_fWidthProportional = 1.0f;
    pRightTitleBlock->m_fHeightProportional = 1.0f;
    SetFrameProperty(pRightTitleBlock, UI_PROPERTY_PRESSED, UI_PROPERTY_INHERIT);
    SetFrameProperty(pRightTitleBlock, UI_PROPERTY_STILL_PRESSED, UI_PROPERTY_INHERIT);
    SetFrameProperty(pRightTitleBlock, UI_PROPERTY_CLICK, UI_PROPERTY_INHERIT);
    SetFrameProperty(pRightTitleBlock, UI_PROPERTY_RELEASE, UI_PROPERTY_INHERIT);

    Element* pInnerBorder = pDragFrame->CreateNif(UI_PROPERTY_NULL, "menu_thick_border.NIF", false);
    pInnerBorder->m_fWidthProportional = 1.0f;
    pInnerBorder->m_fHeightProportional = 1.0f;
    SetFrameProperty(pInnerBorder, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM);

    Element* pContentRow = pInnerBorder->CreateBlock(UI_PROPERTY_NULL, false);
    pContentRow->m_fWidthProportional = 1.0f;
    pContentRow->m_fHeightProportional = 1.0f;

    Element* pInnerLeftEdge = pContentRow->CreateBlock(g_idPartDragMenu_left_grow, false);
    SetFrameInt(pInnerLeftEdge, UI_PROPERTY_WIDTH, 4);
    pInnerLeftEdge->m_fHeightProportional = 1.0f;
    SetFrameFloat(pInnerLeftEdge, UI_PROPERTY_ALIGN_Y, 1.0f);
    SetGrowEvents(pInnerLeftEdge);

    Element* pInnerLeftCorner = pInnerLeftEdge->CreateBlock(g_idPartDragMenu_bottom_left_grow, false);
    SetFrameInt(pInnerLeftCorner, UI_PROPERTY_WIDTH, 4);
    SetFrameInt(pInnerLeftCorner, UI_PROPERTY_HEIGHT, 12);
    SetGrowEvents(pInnerLeftCorner);

    Element* pFocus = pContentRow->CreateRect(UI_PROPERTY_FOCUSABLE, false, false);
    pFocus->m_fAbsolutePositionAlignX = 0.0f;
    pFocus->m_fAbsolutePositionAlignY = 0.0f;
    pFocus->SetWidth(0);
    pFocus->SetHeight(0);
    pFocus->SetPaletteColour(UI_PROPERTY_FOCUS_COLOR);
    pFocus->m_fAbsolutePositionAlignX = -32668.0f;
    pFocus->m_fAbsolutePositionAlignY = -32668.0f;

    Element* pContent = pContentRow->CreateBlock(g_idPartDragMenu_main, false);
    pContent->m_fWidthProportional = 1.0f;
    pContent->m_fHeightProportional = 1.0f;
    SetFrameInt(pContent, UI_PROPERTY_PADDING, 4);
    SetFrameInt(pContent, UI_PROPERTY_PADDING_TOP, 8);
    SetFrameProperty(pContent, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM);

    Element* pInnerRightEdge = pContentRow->CreateBlock(g_idPartDragMenu_right_grow, false);
    SetFrameInt(pInnerRightEdge, UI_PROPERTY_WIDTH, 4);
    pInnerRightEdge->m_fHeightProportional = 1.0f;
    SetFrameFloat(pInnerRightEdge, UI_PROPERTY_ALIGN_X, 1.0f);
    SetGrowEvents(pInnerRightEdge);

    Element* pInnerRightCorner = pInnerRightEdge->CreateBlock(g_idPartDragMenu_bottom_right_grow, false);
    SetFrameInt(pInnerRightCorner, UI_PROPERTY_WIDTH, 4);
    SetFrameInt(pInnerRightCorner, UI_PROPERTY_HEIGHT, 12);
    SetGrowEvents(pInnerRightCorner);

    Element* pInnerBottomFrame = pInnerBorder->CreateBlock(UI_PROPERTY_NULL, false);
    pInnerBottomFrame->m_fWidthProportional = 1.0f;
    pInnerBottomFrame->SetAutoHeight(true);

    Element* pInnerBottomLeft = pInnerBottomFrame->CreateBlock(g_idPartDragMenu_bottom_left_grow, false);
    SetFrameInt(pInnerBottomLeft, UI_PROPERTY_WIDTH, 12);
    SetFrameInt(pInnerBottomLeft, UI_PROPERTY_HEIGHT, 4);
    SetGrowEvents(pInnerBottomLeft);

    Element* pInnerBottomEdge = pInnerBottomFrame->CreateBlock(g_idPartDragMenu_bottom_center_grow, false);
    pInnerBottomEdge->m_fWidthProportional = 1.0f;
    SetFrameInt(pInnerBottomEdge, UI_PROPERTY_HEIGHT, 4);
    SetGrowEvents(pInnerBottomEdge);

    Element* pInnerBottomRight = pInnerBottomFrame->CreateBlock(g_idPartDragMenu_bottom_right_grow, false);
    SetFrameInt(pInnerBottomRight, UI_PROPERTY_WIDTH, 12);
    SetFrameInt(pInnerBottomRight, UI_PROPERTY_HEIGHT, 4);
    SetGrowEvents(pInnerBottomRight);

    Element* pRightEdge = pCenterFrame->CreateBlock(g_idPartDragMenu_right_grow, false);
    SetFrameInt(pRightEdge, UI_PROPERTY_WIDTH, 4);
    pRightEdge->m_fHeightProportional = 1.0f;
    SetFrameFloat(pRightEdge, UI_PROPERTY_ALIGN_Y, -1.0f);
    SetFrameFloat(pRightEdge, UI_PROPERTY_ALIGN_X, -1.0f);
    SetFrameProperty(pRightEdge, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM);
    SetGrowEvents(pRightEdge);

    Element* pRightUpperCorner = pRightEdge->CreateBlock(g_idPartDragMenu_top_right_grow, false);
    SetFrameInt(pRightUpperCorner, UI_PROPERTY_WIDTH, 4);
    SetFrameInt(pRightUpperCorner, UI_PROPERTY_HEIGHT, 12);
    SetFrameHandler(pRightUpperCorner, UI_PROPERTY_IDLE, (void*)R_0063cc50);
    SetFrameHandler(pRightUpperCorner, UI_PROPERTY_OVER, (void*)R_0063cc60);
    SetFrameHandler(pRightUpperCorner, UI_PROPERTY_PRESSED, (void*)UI_DragMenuStartResize);
    SetFrameHandler(pRightUpperCorner, UI_PROPERTY_RELEASE, (void*)UI_DragMenuEndResize);
    // VC6 starts calling the out-of-line property setters here.
    pRightUpperCorner->SetEventHandler(UI_PROPERTY_CLICK, (void*)UI_DragMenuEndResize);
    pRightUpperCorner->SetEventHandler(UI_PROPERTY_STILL_PRESSED, (void*)UI_DragMenuResize);

    Element* pRightLowerCorner = pRightEdge->CreateBlock(g_idPartDragMenu_bottom_right_grow, false);
    pRightLowerCorner->SetPropertyInt(UI_PROPERTY_WIDTH, 4);
    pRightLowerCorner->SetPropertyInt(UI_PROPERTY_HEIGHT, 12);
    pRightLowerCorner->SetEventHandler(UI_PROPERTY_IDLE, (void*)R_0063cc50);
    pRightLowerCorner->SetEventHandler(UI_PROPERTY_OVER, (void*)R_0063cc60);
    pRightLowerCorner->SetEventHandler(UI_PROPERTY_PRESSED, (void*)UI_DragMenuStartResize);
    pRightLowerCorner->SetEventHandler(UI_PROPERTY_RELEASE, (void*)UI_DragMenuEndResize);
    pRightLowerCorner->SetEventHandler(UI_PROPERTY_CLICK, (void*)UI_DragMenuEndResize);
    pRightLowerCorner->SetEventHandler(UI_PROPERTY_STILL_PRESSED, (void*)UI_DragMenuResize);

    Element* pBottomFrame = pOuterBorder->CreateBlock(g_idPartDragMenu_bottom_frame, false);
    pBottomFrame->m_fWidthProportional = 1.0f;
    pBottomFrame->SetAutoHeight(true);

    Element* pBottomLeft = pBottomFrame->CreateBlock(g_idPartDragMenu_bottom_left_grow, false);
    pBottomLeft->SetPropertyInt(UI_PROPERTY_WIDTH, 16);
    pBottomLeft->SetPropertyInt(UI_PROPERTY_HEIGHT, 4);
    pBottomLeft->SetEventHandler(UI_PROPERTY_IDLE, (void*)R_0063cc50);
    pBottomLeft->SetEventHandler(UI_PROPERTY_OVER, (void*)R_0063cc60);
    pBottomLeft->SetEventHandler(UI_PROPERTY_PRESSED, (void*)UI_DragMenuStartResize);
    pBottomLeft->SetEventHandler(UI_PROPERTY_RELEASE, (void*)UI_DragMenuEndResize);
    pBottomLeft->SetEventHandler(UI_PROPERTY_CLICK, (void*)UI_DragMenuEndResize);
    pBottomLeft->SetEventHandler(UI_PROPERTY_STILL_PRESSED, (void*)UI_DragMenuResize);

    Element* pBottomEdge = pBottomFrame->CreateBlock(g_idPartDragMenu_bottom_center_grow, false);
    pBottomEdge->m_fWidthProportional = 1.0f;
    pBottomEdge->SetPropertyInt(UI_PROPERTY_HEIGHT, 4);
    pBottomEdge->SetPropertyFloat(UI_PROPERTY_ALIGN_X, -1.0f);
    pBottomEdge->SetEventHandler(UI_PROPERTY_IDLE, (void*)R_0063cc50);
    pBottomEdge->SetEventHandler(UI_PROPERTY_OVER, (void*)R_0063cc60);
    pBottomEdge->SetEventHandler(UI_PROPERTY_PRESSED, (void*)UI_DragMenuStartResize);
    pBottomEdge->SetEventHandler(UI_PROPERTY_RELEASE, (void*)UI_DragMenuEndResize);
    pBottomEdge->SetEventHandler(UI_PROPERTY_CLICK, (void*)UI_DragMenuEndResize);
    pBottomEdge->SetEventHandler(UI_PROPERTY_STILL_PRESSED, (void*)UI_DragMenuResize);

    Element* pBottomRight = pBottomFrame->CreateBlock(g_idPartDragMenu_bottom_right_grow, false);
    pBottomRight->SetPropertyInt(UI_PROPERTY_WIDTH, 16);
    pBottomRight->SetPropertyInt(UI_PROPERTY_HEIGHT, 4);
    pBottomRight->SetEventHandler(UI_PROPERTY_IDLE, (void*)R_0063cc50);
    pBottomRight->SetEventHandler(UI_PROPERTY_OVER, (void*)R_0063cc60);
    pBottomRight->SetEventHandler(UI_PROPERTY_PRESSED, (void*)UI_DragMenuStartResize);
    pBottomRight->SetEventHandler(UI_PROPERTY_RELEASE, (void*)UI_DragMenuEndResize);
    pBottomRight->SetEventHandler(UI_PROPERTY_CLICK, (void*)UI_DragMenuEndResize);
    pBottomRight->SetEventHandler(UI_PROPERTY_STILL_PRESSED, (void*)UI_DragMenuResize);

    pElement->SetPropertyProperty(UI_PROPERTY_SHUNT_CHILDREN, g_idPartDragMenu_main);
    ((F0063e3e0*)pElement)->Run(UI_PROPERTY_PRE_PROCESS_SET, (int)UI_DragMenuTitleProperty);
    pElement->SetPropertyInt(g_idPartDragMenu_curr_x, 0);
    pElement->SetPropertyInt(g_idPartDragMenu_curr_y, 0);
    pElement->SetVisible(true);
    g_bUnknown7B2CB4 = bSavedFlag;
    g_bUnknown7B2CB5 = bSavedPropertyMark;
}
