#pragma once
#ifndef ANALYSERGLOBALS_H
#define ANALYSERGLOBALS_H
#include "Analyser.h"

// Settings and globals shared by Analyser.cpp, AnalyserHighestScore.cpp and AnalyserPrepareGPU.cpp.
// The definitions stay in Analyser.cpp.
//#define show_timings
#define show_cuda_crash

extern bool ddebug;
extern bool UseTrashCan;
extern size_t combiPosition_Size_Highest;

extern atomic<float> debug_timing_1;
extern atomic<float> debug_timing_2a;
extern atomic<float> debug_timing_2;
extern atomic<float> debug_timing_3;
extern atomic<float> debug_timing_4;
extern atomic<float> debug_timing_5;
extern atomic<float> debug_timing_6;
extern atomic<float> debug_timing_7;
extern atomic<float> debug_timing_8;
extern atomic<float> debug_timing_9;
extern atomic<float> debug_timing_10;
extern atomic<float> debug_timing_11;

extern mutex mTrashCan;
extern mutex mTrashCan_Analysis_Arguments;
extern vector<vector<pair<pair<SEQ_ID_t, Enum::Position>*, pair<SEQ_ID_t, Enum::Position>*>>> trashcan;
extern vector<Analyser::Analysis_Arguments*> trashcan_Analysis_Arguments;
extern vector<vector<Analyser::References_ToLoad>*> trashcan_Reference_ToLoad;

#endif
