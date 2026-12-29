// Methods that loading and leaving a game call on classes from other headers.
//
// They have structs of their own because more names in those headers change the
// code of functions that never use them (see data_loader.h). Cast to these.
// Working names.
#ifndef GAME_LOADED_RECORDS_H
#define GAME_LOADED_RECORDS_H

#include <game/actor.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>

class NonDynamicData;

struct LoadedInventory : public Inventory {
    // Replaces the ids in the stacks by the items, and drops those that do not
    // exist.
    void ResolveItems(NonDynamicData* pData, Object* pOwner);   // 0x00499bd0
};

struct LoadedActor : public Actor {
    // Replaces the inventory positions in the equipment by the stacks there.
    void ResolveEquipment(NonDynamicData* pData);   // 0x00495110
};

struct ResetWeather : public WeatherController {
    void ReleaseWeathers();                 // 0x004408e0
};

struct ResetWorld : public WorldController {
    // Sets the date, the time and the other globals of the game to those of a
    // new game.
    void ResetGlobals();                    // 0x0040e8a0
    void DeleteGlobalScripts();             // 0x0040f9f0
};

#endif // GAME_LOADED_RECORDS_H
