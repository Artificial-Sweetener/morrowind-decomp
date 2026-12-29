// The record tags of the types that are not placed as references; the others
// are in object_type.h. They have a file of their own because more names there
// change the code of functions that never use them (BodyPart::CreateNode).
#ifndef GAME_RECORD_TYPE_H
#define GAME_RECORD_TYPE_H

enum RecordType {
    OBJECT_TYPE_CELL = 0x4C4C4543,                      // CELL
    OBJECT_TYPE_CLASS = 0x53414C43,                     // CLAS
    OBJECT_TYPE_GLOBAL = 0x424F4C47,                    // GLOB
    OBJECT_TYPE_REGION = 0x4E474552                     // REGN
};

#endif // GAME_RECORD_TYPE_H
