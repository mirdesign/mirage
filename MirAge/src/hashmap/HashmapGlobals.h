#pragma once
#ifndef HASHMAPGLOBALS_H
#define HASHMAPGLOBALS_H
#include "Hashmap.h"

// Globals shared by Hashmap.cpp, HashmapLoad.cpp and HashmapSave.cpp.
// The definitions stay in Hashmap.cpp.
extern vector<future<void>> _future_Fill_refHashMap_Lazy;
extern vector<Hashmap::HashPosIDGroup>* vHashmap;

#endif
