// std::map and std::multimap as the game was built with them. Its <xtree> was a
// later version than the one that came with Visual C++ 6: a tree takes the library's
// lock only when it is made or destroyed, not in every find and every step of an
// iterator. Leaving the lock out here gives the code of that version. Include this
// in place of <map>, before anything that includes <map>.
#ifndef GAME_TREE_MAP_H
#define GAME_TREE_MAP_H

#include <functional>
#include <utility>
#include <xmemory>
#include <yvals.h>

#define _Lockit typedef int   // "_Lockit _Lk;" then declares an unused name
#include <xtree>
#undef _Lockit
#include <map>

#endif // GAME_TREE_MAP_H
