#pragma once
#ifndef MATRIXCPU_H
#define MATRIXCPU_H
#include <vector>
#include <algorithm>
#include <iostream>
#include <string>
#include <ctime>
#include "MatrixResult.h"
#include "../platform/MultiThreading.h"
#include <atomic> // used for atomic
#include "../output/Display.h"

using namespace std;

#include <unordered_map>

#include <mutex>     
#include <thread>

#ifdef __linux__
#include <unistd.h>
#endif

class MatrixResult;


class MatrixCPU
{
private:
	Display *display;
	MultiThreading *multiThreading;

	vector<float> scoresFromThreads;
	vector<float> percentageMatchFromThreads;
public:


	vector<MatrixResult> CPUGetHighestScore(vector<vector<char>*>* seqQuery, Sequences* sequences, bool debug, int cudaDeviceID, int32_t ConsiderThreshold, vector<vector<SEQ_ID_t>>* queryReferenceCombinations, vector<vector<vector<Enum::Position>>>* queryReferenceCombinationsCombiPositions, vector<vector<vector<Enum::Position>>>* matchedReferencesPerQuery_CombiPositions_LastPositionInRange, vector<vector<vector <Enum::HeadTailSequence>>>*  HeadTailSequence, int threadSize);
	MatrixCPU(Display *d, MultiThreading *m);
	~MatrixCPU();
	static void CreateResultsScores(vector<SEQ_ID_t>* queryReferenceCombination, vector<vector<Enum::HeadTailSequence>>* matchedReferencesPerQuery_HeadTailSequences, SEQ_ID_t queryID, vector<float>* scoresFromThreads, vector<vector<char>*>* seqQuery, Sequences* sequences, size_t threadIDOffset, MatrixResult* retVal);

};

#endif