#pragma once
#ifndef MATRIXGPU_H
#define MATRIXGPU_H

#include <vector>
#include "../platform/MultiThreading.h"
#include "MatrixResult.h"
#include "GPUDevice.h"
#include "../output/Display.h"
#include <algorithm>

#if defined(__OPENCL__)
#pragma comment(lib, "OpenCL.lib")
#include <CL/opencl.h>
#include <CL/cl_ext.h>
#include "cl.hpp"
#include <unordered_set>
#include <unordered_map>
#endif

using namespace std;
class MatrixResult;
class Sequences;
class MatrixGPU
{
private:
	bool AgainstTranslated = false;
	size_t NumOfSequencesAgainst = 0;
	size_t seqLenAgainst = 0;
	size_t* seqLengthsAgainst;
	size_t* SeqStartingPointsAgainst;
	char* charsAgainst;
	size_t* intAgainst;
	MultiThreading *multiThreading;
	Display *display;

#if defined(__CUDA__)
	void InitialiseCUDA(int platformID, int deviceID);
	static vector<GPUDevice> GetDevicesCUDA();
#endif
#if defined(__OPENCL__)
	cl::Program program;
	cl::CommandQueue queue;
	cl::Context context;
	void InitialiseOpenCL(int platformID, int deviceID);
	static vector<GPUDevice> GetDevicesOpenCL();
	static void SelectReferencesOpenCL(vector<SEQ_ID_t>* queryReferenceCombinations, vector<vector<Enum::Position>>* queryReferenceCombinationsCombiPositions, vector<vector<Enum::Position>>* queryReferenceCombinationsCombiPositions_LastPositionInRange, vector<vector<Enum::HeadTailSequence>>* matchedReferencesPerQuery_HeadTailSequences, SEQ_AMOUNT_t queriesToAnalyse_SizePerAnalysis, vector<SEQ_ID_t>& sortedUsedOriginalReferenceIDs, unordered_set<SEQ_ID_t>& unRefIDs, unordered_map<SEQ_ID_t, SEQ_ID_t>& referenceTranslateTable, vector<vector<SEQ_ID_t>>& relativeQueryReferenceCombinations, vector<vector<vector<SEQ_POS_t>>>& relativeQueryReferenceCombinationsRefPositions, vector<vector<vector<SEQ_POS_t>>>& relativeQueryReferenceCombinationsQueryPositions, vector<vector<vector<SEQ_POS_t>>>& relativeQueryReferenceCombinationsRefPositions_LastPositionInRange, vector<vector<vector<SEQ_POS_t>>>& relativeQueryReferenceCombinationsQueryPositions_LastPositionInRange, vector<vector<vector<Enum::HeadTailSequence>*>>& relativeHeadTailSequences);
	static void GetQueryLengthsOpenCL(vector<vector<char>*>& seqQuery, SEQ_POS_t NumOfSequencesQuery, SEQ_AMOUNT_t queriesToAnalyse_Offset, SEQ_POS_t* seqLengthsQuery, SEQ_POS_t* SeqStartingPointsQuery, SEQ_POS_t& seqLenQuery);
	static void GetQueryCharsOpenCL(vector<vector<char>*>& seqQuery, SEQ_POS_t NumOfSequencesQuery, SEQ_AMOUNT_t queriesToAnalyse_Offset, char* charsQuery);
	static void CreateResultsScoresOpenCL(vector<vector<char>*>& seqQuery, Sequences* sequences, float* RESULT_SCORES, SEQ_POS_t NumOfSequencesQuery, SEQ_ID_t longestAgainstPerQuery, bool cudaOptimisedKernelUsage, int threadSize, SEQ_AMOUNT_t queriesToAnalyse_Offset, vector<SEQ_ID_t>& sortedUsedOriginalReferenceIDs, vector<vector<SEQ_ID_t>>& relativeQueryReferenceCombinations, vector<MatrixResult>& retVal);
#endif
public:


	string Name;
	MatrixGPU(MultiThreading *m, Display *d);
	bool Initialise(int platformID, int deviceID);

	~MatrixGPU();
	static vector<GPUDevice> GetDevices();
	vector<MatrixResult> OpenCLGetHighestScore(vector<vector<char>*> seqQuery, Sequences* sequences, bool debug, int cudaDeviceID, size_t ConsiderThreshold, vector<SEQ_ID_t>* queryReferenceCombinations, vector<vector<SEQ_POS_t>>* queryReferenceCombinationsRefPositions, vector<vector<SEQ_POS_t>>* queryReferenceCombinationsQueryPositions, vector<vector<Enum::Position>>* queryReferenceCombinationsCombiPositions, vector<vector<Enum::Position>>* queryReferenceCombinationsCombiPositions_LastPositionInRange, int threadSize, Display *display, MultiThreading *multiThreading, SEQ_AMOUNT_t referencesToAnalyse_Offset, SEQ_AMOUNT_t referencesToAnalyse_SizePerAnalysis, SEQ_AMOUNT_t queriesToAnalyse_Offset, SEQ_AMOUNT_t queriesToAnalyse_SizePerAnalysis, vector<vector<Enum::HeadTailSequence>>* matchedReferencesPerQuery_HeadTailSequences);
};
#endif