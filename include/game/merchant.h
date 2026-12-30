// What a merchant thinks of a price.
#ifndef GAME_MERCHANT_H
#define GAME_MERCHANT_H

// The merchant's side of a trade; the functions are methods of MobileActor. They
// are declared here because another declaration in mobile.h changes the code of
// SpellEffectOpen. Working names.
class UI_Merchant {
public:
    int GetBuyPrice(int iValue, int iBuying);   // 0x0052aa50
    // Whether the merchant takes an offer that is iPercent short of the price:
    // the roll must not exceed a limit set by both sides' skills.
    bool AcceptsBarterOffer(int iRoll, int iPercent, bool bBuying);   // 0x0052ad30
};

#endif // GAME_MERCHANT_H
