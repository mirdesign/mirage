#include "Analyser.h"
#include "AnalyserGlobals.h"
#include <numeric>
#include <iomanip>
#include<thread>

void Analyser::LogResultsToScreen(int InputID, vector<SEQ_ID_t>* Results, double Score, float relativeMatrixScore, Sequences* sequences, LogToScreen* logResultsToScreen)
{

	string References = "";
	if (Results->size() == 0)
	{
		References = "-";
	}
	else
	{
		// Write 1 or multiple header hits
		for (SEQ_ID_t hsrIDs = 0; hsrIDs < Results->size(); hsrIDs++)
		{
			SEQ_ID_t rID = (*Results)[hsrIDs];
			string referenceHeader;
			if (Hashmap::Use_Experimental_LazyLoading)
			{
				vector<char> s;
				Sequences::GetLazyContentWithCache(&sequences->referenceHeaders, &sequences->referenceHeaderSizes, &Hashmap::LazyLoadingCacheCounter, &sequences->referenceHeadersHashStreamPos, rID, &s);
				referenceHeader = string(s.begin(), s.end());
			}
			else
				referenceHeader = string(sequences->referenceHeaders[rID]->begin(), sequences->referenceHeaders[rID]->end());

			if (References != "")
				References += ";";
			References += to_string(rID);
			References += ";";
			References += referenceHeader;
			References += ";";
		}
	}


	(*logResultsToScreen)
		<< InputID
		<< ";"
		<< string(&(*sequences->inputHeaders[InputID])[0], sequences->inputHeaders[InputID]->size())
		<< ";"
		<< relativeMatrixScore
		<< ";"
		<< References
		<< endl;

}

///
/// Write an input sequence hit on a reference sequence to the log file
///
void Analyser::LogResultsToFileManager(int InputID, vector<SEQ_ID_t> Results, double Score, float relativeMatrixScore, Sequences* sequences, vector<LogManager*> logManagers)
{


	string result = "";
	string sBuffer;
	sBuffer.reserve(3000);


	sBuffer += to_string(InputID);
	sBuffer += LogManager::Output_ColumnSeperator;
	sBuffer.append(sequences->inputHeaders[InputID]->begin(), sequences->inputHeaders[InputID]->end() - 1);

	sBuffer += LogManager::Output_ColumnSeperator;
	sBuffer += to_string(relativeMatrixScore);
	sBuffer += LogManager::Output_ColumnSeperator;

	if (Results.size() == 0)
	{
		sBuffer += "?";
		sBuffer += LogManager::Output_ColumnSeperator;
	}
	else
	{

		// Get TaxIDOcc
		unordered_map<SEQ_ID_t, size_t> TaxIDOccurences;
		for (SEQ_ID_t hsrIDs = 0; hsrIDs < Results.size(); hsrIDs++)
		{
			SEQ_ID_t taxID = sequences->NCBITaxIDs[(Results)[hsrIDs]];
			TaxIDOccurences[taxID]++;
		}

		// sort by occurences
		vector<int32_t>* ptrNCBITaxIDs = &(sequences->NCBITaxIDs);

		const size_t ptrNCBITaxIDs_Size = ptrNCBITaxIDs->size();
		std::stable_sort(
			Results.begin(),
			Results.end(),
			[&TaxIDOccurences, ptrNCBITaxIDs, &ptrNCBITaxIDs_Size](SEQ_ID_t const& a, SEQ_ID_t const& b) {
			SEQ_ID_t taxIDA;
			SEQ_ID_t taxIDB;

			taxIDA = (*ptrNCBITaxIDs)[a];
			taxIDB = (*ptrNCBITaxIDs)[b];

			if (taxIDA == -1)
				return true;

			if (taxIDB == -1)
				return false;

			if (taxIDA == taxIDB) {
				return false;
			}
			if (TaxIDOccurences[taxIDA] == TaxIDOccurences[taxIDB]) {
				return false;
			}
			if (TaxIDOccurences[taxIDA] > TaxIDOccurences[taxIDB]) {
				return true;
			}
			if (TaxIDOccurences[taxIDA] < TaxIDOccurences[taxIDB]) {
				return false;
			}
			return taxIDA < taxIDB;

		});


		// Write TaxIDs
		int32_t currentTaxID = (*ptrNCBITaxIDs)[Results[0]];
		size_t maxOccurence = TaxIDOccurences[currentTaxID];
		bool ShowLargestOccurenceOnly(true);

		for (SEQ_ID_t hsrIDs = 0; hsrIDs < Results.size(); hsrIDs++)
		{

			SEQ_ID_t rID = (Results)[hsrIDs];
			const int32_t* NTI = &(*ptrNCBITaxIDs)[rID];

			if (hsrIDs > 0)
				if (*NTI == currentTaxID)
					continue;

			size_t numOccurence = TaxIDOccurences[*NTI];
			if (ShowLargestOccurenceOnly)
				if (numOccurence != maxOccurence)
					break;

			currentTaxID = *NTI;

			if (hsrIDs != 0)
				sBuffer += LogManager::Output_DuplicateSeperator;

			sBuffer += to_string(currentTaxID);
		}
		sBuffer += LogManager::Output_ColumnSeperator;

		// Write Occurences
		for (SEQ_ID_t hsrIDs = 0; hsrIDs < Results.size(); hsrIDs++)
		{

			SEQ_ID_t rID = (Results)[hsrIDs];
			const int32_t* NTI = &(*ptrNCBITaxIDs)[rID];

			if (hsrIDs > 0)
				if (*NTI == currentTaxID)
					continue;

			size_t numOccurence = TaxIDOccurences[*NTI];
			if (ShowLargestOccurenceOnly)
				if (numOccurence != maxOccurence)
					break;

			currentTaxID = *NTI;

			if (hsrIDs != 0)
				sBuffer += LogManager::Output_DuplicateSeperator;

			sBuffer += to_string(numOccurence);
		}
		sBuffer += LogManager::Output_ColumnSeperator;


		// Write Accession IDs (Or just headers from the fasta)
		for (SEQ_ID_t hsrIDs = 0; hsrIDs < Results.size(); hsrIDs++)
		{
			SEQ_ID_t rID = (Results)[hsrIDs];
			const int32_t* NTI = &(*ptrNCBITaxIDs)[rID];
			size_t numOccurence = TaxIDOccurences[*NTI];
			if (ShowLargestOccurenceOnly)
				if (numOccurence != maxOccurence)
					break;

			if (hsrIDs != 0)
				sBuffer += LogManager::Output_DuplicateSeperator;

			vector<char> s;
			Sequences::GetLazyContentWithCache(&sequences->referenceHeaders, &sequences->referenceHeaderSizes, &Hashmap::LazyLoadingCacheCounter, &sequences->referenceHeadersHashStreamPos, rID, &s);
			sBuffer.append(s.begin(), s.end() - 1);
		}
	}

	// Log buffer to all log managers
	for (auto& l : logManagers)
		l->Log(sBuffer, true);
}

void Analyser::LogMatrixResults(vector<MatrixResult>* matrixResults, SEQ_ID_t inputIDOffset, vector<SEQ_ID_t>* queryIDs, MultiThreading* multiThreading, Sequences* sequences, Output_Modes* Output_Mode, LogToScreen* logResultsToScreen, LogManager* logManagerHighSensitivity, LogManager* logManagerHihhPrecision, LogManager* logManagerBalanced, LogManager* logManagerRaw, bool Output_HighestScoredResultsOnly)
{
	// Log each matrix result
	vector<future<void>> futures;
	futures.reserve(matrixResults->size());

	for (size_t j = 0; j < matrixResults->size(); j++)
	{
		MatrixResult* mr = &(matrixResults->at(j));

		if (mr->Scores.size() == 0 || mr->HighestScore == 0)
			continue;

		LogMatrixResult(mr, inputIDOffset, queryIDs, multiThreading, sequences, Output_Mode, logResultsToScreen, logManagerHighSensitivity, logManagerHihhPrecision, logManagerBalanced, logManagerRaw, Output_HighestScoredResultsOnly);

	}

}

void Analyser::LogMatrixResult(MatrixResult* mr, SEQ_ID_t inputIDOffset, vector<SEQ_ID_t>* queryIDs, MultiThreading* multiThreading, Sequences* sequences, Output_Modes* Output_Mode, LogToScreen* logResultsToScreen, LogManager* logManagerHighSensitivity, LogManager* logManagerHighPrecision, LogManager* logManagerBalanced, LogManager* logManagerRaw, bool Output_HighestScoredResultsOnly)
{
	// Sort scores descending
	sort(mr->Scores.begin(), mr->Scores.end(), [&](const MatrixResult::ResultsScores &left, const MatrixResult::ResultsScores &right) { return left.score > right.score; });

	// Group scores
	vector < pair<float, vector<SEQ_ID_t>>> sortedScores;
	sortedScores.emplace_back(mr->Scores[0].score, vector<SEQ_ID_t>());
	pair<float, vector<SEQ_ID_t>>* currentSS = &sortedScores.back();
	float currentScore = currentSS->first;
	for (MatrixResult::ResultsScores scoreItem : mr->Scores)
	{
		if (scoreItem.score != currentScore)
		{
			if (Output_HighestScoredResultsOnly)
				break;
			currentScore = scoreItem.score;
			sortedScores.emplace_back(currentScore, vector<SEQ_ID_t>());
			currentSS = &sortedScores.back();
		}

		// Add current refID to the current list with the same scores
		currentSS->second.emplace_back(scoreItem.referenceID);
	}


	// Show result to screen
	if (*Output_Mode == Output_Modes::ResultsNoLog || *Output_Mode == Output_Modes::Results)
	{
		multiThreading->mutexWriteMatrixResultLog.lock();

		for (pair<float, vector<SEQ_ID_t>> scoreItem : sortedScores)
		{
			LogResultsToScreen((*queryIDs)[mr->QueryID], &(scoreItem.second), mr->HighestScore, scoreItem.first, sequences, logResultsToScreen);

			if (Output_HighestScoredResultsOnly)
				break;

		}
		multiThreading->mutexWriteMatrixResultLog.unlock();

	}

	// Save results to file
	if (configuration->Output_Mode != Output_Modes::ResultsNoLog)
	{
		vector<future<void>> futures;
		futures.reserve(sortedScores.size());


		for (pair<float, vector<SEQ_ID_t>> scoreItem : sortedScores)
		{


			vector<LogManager*> logManagers;

			// High sensitivity
			if (scoreItem.first >= LogManager::LogThreshold_HighSensitivity)
				logManagers.push_back(logManagerHighSensitivity);

			// High Precision
			if (scoreItem.first >= LogManager::LogThreshold_HighPrecision)
				logManagers.push_back(logManagerHighPrecision);

			// Balanced
			if (scoreItem.first >= LogManager::LogThreshold_Balanced)
				logManagers.push_back(logManagerBalanced);

			// Raw
			logManagers.push_back(logManagerRaw);

			LogResultsToFileManager((*queryIDs)[mr->QueryID], (scoreItem.second), mr->HighestScore, scoreItem.first, sequences, logManagers);


			//// Create percentage overview 

			if (Output_HighestScoredResultsOnly)
				break;

		}

	}
}

void* Analyser::TGetHighestScoreUsingCPU(void* args)
{
	Analysis_Arguments* a = (Analysis_Arguments*)args;

	int deviceID = a->DeviceID;
	MatrixCPU mc(a->display, a->multiThreading);

	auto begin = high_resolution_clock::now();


	while (a->runningThreadsGPUPreAnalysis > 0)
	{
		// Just give the CPU some rest..
		a->multiThreading->SleepGPU();
	}

	// Show Timings
	if (false)
	{
		std::cout << "debug_timing_1: " << debug_timing_1 << "\n";
		std::cout << "debug_timing_2a: " << debug_timing_2a << "\n";
		std::cout << "debug_timing_2: " << debug_timing_2 << "\n";
		std::cout << "debug_timing_3: " << debug_timing_3 << "\n";
		std::cout << "debug_timing_4: " << debug_timing_4 << "\n";
		std::cout << "debug_timing_5: " << debug_timing_5 << "\n";
		std::cout << "debug_timing_6: " << debug_timing_6 << "\n";
		std::cout << "debug_timing_7: " << debug_timing_7 << "\n";
		std::cout << "debug_timing_8: " << debug_timing_8 << "\n";
		std::cout << "debug_timing_9: " << debug_timing_9 << "\n";
		std::cout << "debug_timing_10: " << debug_timing_10 << "\n";
		std::cout << "debug_timing_11: " << debug_timing_11 << "\n";
	}

	debug_timing_1 = 0;
	debug_timing_2a = 0;
	debug_timing_2 = 0;
	debug_timing_3 = 0;
	debug_timing_4 = 0;
	debug_timing_5 = 0;
	debug_timing_6 = 0;
	debug_timing_7 = 0;
	debug_timing_8 = 0;
	debug_timing_9 = 0;
	debug_timing_10 = 0;
	debug_timing_11 = 0;

	begin = high_resolution_clock::now();
	if (Analyser::SpeedMode != Enum::Analysis_Modes::UltraFast)
		PreloadReferences_InQueryList(
			a->sequences,
			&a->matchedReferencesPerQuery,
			&a->matchedReferencesPerQuery_CombiPositions,
			&a->matchedReferencesPerQuery_CombiPositions_LastPositionInRange,
			&a->matchedReferencesPerQuery_HeadTailSequences,
			&a->sequences->referenceHashStreamPos,
			a->ConsiderThreshold,
			&a->ReferenceSequences_Buffer);



	begin = high_resolution_clock::now();

	// Start analysis
	clock_t test_time = clock();

	// Get highest scores
	vector<MatrixResult> matrixResults = mc.CPUGetHighestScore(&(a->querySequences), a->sequences, true, deviceID, a->ConsiderThreshold, &(a->matchedReferencesPerQuery), &(a->matchedReferencesPerQuery_CombiPositions), &(a->matchedReferencesPerQuery_CombiPositions_LastPositionInRange), &a->matchedReferencesPerQuery_HeadTailSequences, -1);

	begin = high_resolution_clock::now();


	if (bUseReverseComplementInQuery)
	{
		// If we do not work with references with ReverseComplement added, use the reverseComplement of the query instead.
		sort(matrixResults.begin(), matrixResults.end(), [&](const MatrixResult& i, const MatrixResult& j) {return i.QueryID < j.QueryID; });
		for (size_t i = 0; i < matrixResults.size(); i = i + 2)
		{

			size_t rc_i = i + 1;
			MatrixResult* ptrMR = &matrixResults[i];
			MatrixResult* ptrMR_RC = &matrixResults[rc_i];

			if (ptrMR->HighestScore < ptrMR_RC->HighestScore)
			{
				*ptrMR = *ptrMR_RC;
				ptrMR->QueryID = i;
			}
			ptrMR_RC->HighestScore = 0;
		}
	}



	begin = high_resolution_clock::now();



	// Unlock this CPU, so post processing takes places while the CPU can get some new data to work on
	a->multiThreading->mutGPUResults.lock();
	a->hardware->DeviceQueueSize[a->DeviceID]--;


	(*a->TotalQuerySequencesAnalysed) += a->numOfQueriesPigyBacked;
	a->multiThreading->mutGPUResults.unlock();

	// Release this thread
	a->multiThreading->mutMainMultithreads.lock();
	a->multiThreading->runningThreadsAnalysis--;
	a->multiThreading->threadsFinished.push_back(a->threadID);

	// Unlock this device
	a->multiThreading->mutexAnalysis[deviceID] = false;
	a->multiThreading->mutMainMultithreads.unlock();

	begin = high_resolution_clock::now();


	a->logManagerHighSensitivity->BufferOn();
	a->logManagerHighPrecision->BufferOn();
	a->logManagerBalanced->BufferOn();
	a->logManagerRaw->BufferOn();

	if (matrixResults.size() > 0)
		Analyser::LogMatrixResults(&matrixResults, -1, &a->queryIDs, a->multiThreading, a->sequences, a->Output_Mode, a->logResultsToScreen, a->logManagerHighSensitivity, a->logManagerHighPrecision, a->logManagerBalanced, a->logManagerRaw, a->Output_HighestScoredResultsOnly);

	a->logManagerHighSensitivity->Flush();
	a->logManagerHighPrecision->Flush();
	a->logManagerBalanced->Flush();
	a->logManagerRaw->Flush();

	a->multiThreading->runningLogResults--;
	begin = high_resolution_clock::now();

	if (matrixResults.size() > 0)
	{
		matrixResults.clear();
		matrixResults.shrink_to_fit();

		vector<MatrixResult>().swap(matrixResults);
	}


	if (UseTrashCan)// && Hashmap::Hashmap_Load_Reference_Memory_UsageMode != Enum::Hashmap_MemoryUsageMode::High)
	{
		mTrashCan_Analysis_Arguments.lock();
		trashcan_Analysis_Arguments.emplace_back(a);
		mTrashCan_Analysis_Arguments.unlock();
	}
	else
	{
		delete[] a->ReferenceSequences_Buffer;

		vector<vector<vector <Enum::Position>>>().swap(a->matchedReferencesPerQuery_CombiPositions_LastPositionInRange);
		vector<vector<vector <Enum::Position>>>().swap(a->matchedReferencesPerQuery_CombiPositions);
		vector<vector<vector <Enum::HeadTailSequence>>>().swap(a->matchedReferencesPerQuery_HeadTailSequences);
		vector<vector<vector <SEQ_POS_t>>>().swap(a->matchedReferencesPerQuery_RefPositions);
		vector<vector<vector <SEQ_POS_t>>>().swap(a->matchedReferencesPerQuery_QueryPositions);

		delete a;
	}

	return NULL;
}

///
/// Calculate highest MirAge score using GPU (CUDA/OpenCL)
///
void* Analyser::TGetHighestScoreUsingGPU(void* args)
{

	Analysis_Arguments* a = (Analysis_Arguments*)args;

	while (a->runningThreadsGPUPreAnalysis > 0)
	{
		// Just give the CPU some rest..
		a->multiThreading->SleepGPU();
	}

	a->multiThreading->mutexCUDARunning[a->hardware->DeviceID[a->DeviceID]].lock();


	MatrixGPU* GPUEngine = a->GPUEngine;
	int DeviceID = a->DeviceID;
	SEQ_AMOUNT_t numOfQueriesBridged = a->numOfQueriesPigyBacked;
	double vectorThreadID = a->threadID;
	vector<MatrixResult> matrixResults;

	// Used to decrease blocksize on failure of the GPU code
	int GPUFailure_DecreasePercentage_Query = 20;
	int GPUFailure_DecreasePercentage_Reference = 50;
	bool queriesToAnalyse_Available(true);
	bool queriesToAnalyse_SizePerAnalysis_LowestReached(false);
	bool querySizeLocked_ResizeReference(false);
	bool LowerReferenceEnabled(false); // Todo: Turn off for now, since multiple results per query are not yet grouped together. Add this before enabling this setting again.
	SEQ_ID_t queriesToAnalyse_Offset = 0;
	SEQ_AMOUNT_t queriesToAnalyse_SizePerAnalysis = a->queryIDs.size();
	SEQ_AMOUNT_t referencesToAnalyse;
	SEQ_AMOUNT_t referencesToAnalyse_SizePerAnalysis;

	if (Hashmap::Use_Experimental_LazyLoading)
		referencesToAnalyse = Hashmap::loaded_TotalNumberOfReferences;
	else
		referencesToAnalyse = a->sequences->referenceSequences.size();
	referencesToAnalyse_SizePerAnalysis = referencesToAnalyse;
	SEQ_AMOUNT_t referencesToAnalyse_Offset = 0;


	float mDebugTime;
	auto begin_time_total = high_resolution_clock::now();

	// Load the heads and tails of the references, same as the CPU analysis does (only used for memory usage mode low)
	char* ReferenceSequences_Buffer = nullptr;
	if (Analyser::SpeedMode != Enum::Analysis_Modes::UltraFast)
		PreloadReferences_InQueryList(
			a->sequences,
			&a->matchedReferencesPerQuery,
			&a->matchedReferencesPerQuery_CombiPositions,
			&a->matchedReferencesPerQuery_CombiPositions_LastPositionInRange,
			&a->matchedReferencesPerQuery_HeadTailSequences,
			&a->sequences->referenceHashStreamPos,
			a->ConsiderThreshold,
			&ReferenceSequences_Buffer);

	if (ddebug)
		cout << "start while" << endl;

	while (queriesToAnalyse_Available)
	{

		vector<SEQ_ID_t>* queryReferenceCombinations = &a->matchedReferencesPerQuery[queriesToAnalyse_Offset];
		vector<vector<Enum::Position>>* queryReferenceCombinationsCombiPositions_LastPositionInRange = &a->matchedReferencesPerQuery_CombiPositions_LastPositionInRange[queriesToAnalyse_Offset];
		vector<vector<Enum::Position>>* queryReferenceCombinationsCombiPositions = &a->matchedReferencesPerQuery_CombiPositions[queriesToAnalyse_Offset];
		vector<vector<SEQ_POS_t>>* queryReferenceCombinationsRefPositions = &a->matchedReferencesPerQuery_RefPositions[queriesToAnalyse_Offset];
		vector<vector<SEQ_POS_t>>* queryReferenceCombinationsQueryPositions = &a->matchedReferencesPerQuery_QueryPositions[queriesToAnalyse_Offset];
		vector<vector<Enum::HeadTailSequence>>* matchedReferencesPerQuery_HeadTailSequences = &a->matchedReferencesPerQuery_HeadTailSequences[queriesToAnalyse_Offset];

		try
		{
			vector<MatrixResult> matrixCurrentResults;
			if (queriesToAnalyse_SizePerAnalysis > 0)
			{
				int threadSize = 512;
				if (ddebug)
				{
					cout << "start cuda" << endl;
					cout << "queriesToAnalyse_Offset " << queriesToAnalyse_Offset << endl;
					cout << "queriesToAnalyse_SizePerAnalysis " << queriesToAnalyse_SizePerAnalysis << endl;
					cout << "referencesToAnalyse_Offset " << referencesToAnalyse_Offset << endl;
					cout << "referencesToAnalyse_SizePerAnalysis " << referencesToAnalyse_SizePerAnalysis << endl;
				}

#if defined(__CUDA__)
				matrixCurrentResults = CUDAGetHighestScore(a->querySequences, a->sequences, true, a->hardware->DeviceID[DeviceID], a->ConsiderThreshold, queryReferenceCombinations, queryReferenceCombinationsRefPositions, queryReferenceCombinationsQueryPositions, queryReferenceCombinationsCombiPositions, queryReferenceCombinationsCombiPositions_LastPositionInRange, threadSize, a->display, a->multiThreading, referencesToAnalyse_Offset, referencesToAnalyse_SizePerAnalysis, queriesToAnalyse_Offset, queriesToAnalyse_SizePerAnalysis, matchedReferencesPerQuery_HeadTailSequences);
#elif defined(__OPENCL__)
				matrixCurrentResults = GPUEngine->OpenCLGetHighestScore(a->querySequences, a->sequences, true, a->hardware->DeviceID[DeviceID], a->ConsiderThreshold, queryReferenceCombinations, queryReferenceCombinationsRefPositions, queryReferenceCombinationsQueryPositions, queryReferenceCombinationsCombiPositions, queryReferenceCombinationsCombiPositions_LastPositionInRange, threadSize, a->display, a->multiThreading, referencesToAnalyse_Offset, referencesToAnalyse_SizePerAnalysis, queriesToAnalyse_Offset, queriesToAnalyse_SizePerAnalysis, matchedReferencesPerQuery_HeadTailSequences);
#else
				a->display->logWarningMessage << "Executing matrix on GPU FAILED!" << endl;
				a->display->logWarningMessage << "Unable to determine the hardware control type." << endl;
				a->display->logWarningMessage << "Do you have OpenCL Or CUDA installed?" << endl;
				a->display->logWarningMessage << "Is OpenCL Or CUDA environmental variable set during compile time?" << endl;
				a->display->logWarningMessage << "Program will stop." << endl;
				a->display->FlushWarning(true);
#endif

				matrixResults.insert(matrixResults.end(), matrixCurrentResults.begin(), matrixCurrentResults.end());
			}

			// Are we in a query=1 and reference=divided mode?
			if (querySizeLocked_ResizeReference)
			{
				// We will only reach this state if we had exceptions ending up into lowering the number of queries per cycle, which in the end failed as well with 1 query;
				// So now we are going to try to analyse with less references
				// Got to the next set of references
				referencesToAnalyse_Offset++;
				referencesToAnalyse_Offset += referencesToAnalyse_SizePerAnalysis;

				// Are we done?
				if (referencesToAnalyse_Offset >= referencesToAnalyse)
				{
					querySizeLocked_ResizeReference = false; // So we can go to the next query

					// Reset reference values for the next query
					referencesToAnalyse_Offset = 0;
					referencesToAnalyse_SizePerAnalysis = referencesToAnalyse;
				}
				else if (referencesToAnalyse_SizePerAnalysis + referencesToAnalyse_Offset > referencesToAnalyse) // Check if we do not overshoot the number of references
				{
					referencesToAnalyse_SizePerAnalysis = referencesToAnalyse - referencesToAnalyse_Offset; // Set the amount so we only analyse the last part of the reference
				}
			}

			if (!querySizeLocked_ResizeReference)
			{
				queriesToAnalyse_Offset += queriesToAnalyse_SizePerAnalysis;
				if (queriesToAnalyse_Offset + queriesToAnalyse_SizePerAnalysis > a->queryIDs.size())
				{
					queriesToAnalyse_SizePerAnalysis = (a->queryIDs.size() - queriesToAnalyse_Offset);

					// If we are again to large, we're done.
					if (queriesToAnalyse_SizePerAnalysis == 0 || queriesToAnalyse_Offset + queriesToAnalyse_SizePerAnalysis > a->queryIDs.size())
					{
						queriesToAnalyse_Available = false;
						break;
					}
				}
			}

		}
		catch (exception &ex)
		{

#ifdef show_cuda_crash
			cout << "#########" << endl;
			cout << "#########" << endl;
			cout << "Oops..cuda crashed.." << endl << flush;
			cout << "#########" << endl;
			cout << "#########" << endl;
			cout << ex.what() << endl << flush;
			cout << "Stop auto increase.." << endl;
			cout << "LowerReferenceEnabled: " << LowerReferenceEnabled << endl;
			cout << "querySizeLocked_ResizeReference: " << querySizeLocked_ResizeReference << endl;
			cout << "queriesToAnalyse_SizePerAnalysis: " << queriesToAnalyse_SizePerAnalysis << endl;
			cout << "referencesToAnalyse_SizePerAnalysis: " << referencesToAnalyse_SizePerAnalysis << endl;
#endif

			// When we receive an exception, it is by design that the CUDA/OpenCL code does not try to solve the issue.
			// We just try to lower the amount of queries (and references) and thereby assume we went out of memory on the GPU card.

			a->hardware->DeviceIsStabilized(DeviceID); // Don't auto increase anymore
			if (LowerReferenceEnabled && (querySizeLocked_ResizeReference || queriesToAnalyse_SizePerAnalysis == 1))
			{
				// We even failed with 1 query. Perhaps we are also sending to much reference data to the GPU?
				// Divide the number of references and retry again.

				if (referencesToAnalyse_SizePerAnalysis == 1)
				{
					// Ok, now we really failed. Bye!
					a->display->logWarningMessage << "Executing matrix on GPU FAILED!" << endl;
					a->display->logWarningMessage << "Unable to recover. Unable to analyse query on GPU: Lowest amount of references (=1) per analysis reached." << endl;
					a->display->logWarningMessage << "There is probably not enough GPU memory. Try to decrease the sequence size of the references or set a lower blocksize." << endl;
					a->display->logWarningMessage << "Program will stop." << endl;
					a->display->logWarningMessage << "Error: " << ex.what() << endl;
					a->display->FlushWarning(true);
				}


				querySizeLocked_ResizeReference = true;


				referencesToAnalyse_SizePerAnalysis = ((referencesToAnalyse_SizePerAnalysis / 100) * GPUFailure_DecreasePercentage_Reference) + 1; // +1 so we always decrease at least with 1 (if 10% results in 0 due to rounding features of int)
#ifdef show_cuda_crash
				cout << endl << "New values:..." << endl;
				cout << "referencesToAnalyse_SizePerAnalysis: " << referencesToAnalyse_SizePerAnalysis << endl;
				cout << "referencesToAnalyse_SizePerAnalysis: " << referencesToAnalyse_SizePerAnalysis << endl;
				cout << "GPUFailure_DecreasePercentage_Reference: " << GPUFailure_DecreasePercentage_Reference << endl;
				cout << endl << endl;

#endif
			}
			else
			{

				// Decrease or load our last known not-error value?
				if (a->hardware->AutoIncrease_BlockSize_LastNoError[DeviceID] == -1) // (-1 = init value)
					// Decrease
					queriesToAnalyse_SizePerAnalysis -= ((queriesToAnalyse_SizePerAnalysis / 100) * GPUFailure_DecreasePercentage_Query) + 1; // +1 so we always decrease at least with 1 (if 10% results in 0 due to rounding features of int)
				else
				{
					// Did we went to high? Go back to the last know not-error value.
					queriesToAnalyse_SizePerAnalysis = a->hardware->AutoIncrease_BlockSize_LastNoError[DeviceID];
					// But if we fail again, we want to try lowering again
					a->hardware->AutoIncrease_BlockSize_LastNoError[DeviceID] = -1; // So next time we have a GPU failure, we try lowering the blockSize by x% again
				}


				if (queriesToAnalyse_SizePerAnalysis < 1)
				{
					if (queriesToAnalyse_SizePerAnalysis_LowestReached)
					{
						a->display->logWarningMessage << "Executing matrix on GPU FAILED!" << endl;
						a->display->logWarningMessage << "Unable to recover. Unable to analyse query on GPU: Lowest amount of queries (=1) per analysis reached." << endl;
						a->display->logWarningMessage << "There is probably not enough GPU memory. Try to decrease the sequence size of the references or set a lower blocksize." << endl;
						a->display->logWarningMessage << "Program will stop." << endl;
						a->display->logWarningMessage << "Error: " << ex.what() << endl;
						a->display->FlushWarning(true);
					}
					else
					{
						// Perhaps we ended up with 0, so set it to 1 and try for the last time
						queriesToAnalyse_SizePerAnalysis = 1;
						queriesToAnalyse_SizePerAnalysis_LowestReached = true;
					}
				}

				// Also update the blocksize for next run on this device
				a->multiThreading->mutGPUResults.lock();
				a->hardware->BlockSize_Current[DeviceID] = queriesToAnalyse_SizePerAnalysis;
				a->multiThreading->mutGPUResults.unlock();
			}
		}

	}

	float spentTime = (float)duration<double, ratio<1, 1>>(high_resolution_clock::now() - begin_time_total).count();

	// Unlock this GPU, so post processing takes places while the GPU can get some new data to work on

	//// Append direct hits

	// Write results to log file
	if (matrixResults.size() > 0)
		Analyser::LogMatrixResults(&matrixResults, -1, &a->queryIDs, a->multiThreading, a->sequences, a->Output_Mode, a->logResultsToScreen, a->logManagerHighSensitivity, a->logManagerHighPrecision, a->logManagerBalanced, a->logManagerRaw, a->Output_HighestScoredResultsOnly);

	a->multiThreading->runningLogResults--;

	vector<vector<SEQ_ID_t>>().swap(a->matchedReferencesPerQuery);
	vector<vector<vector<Enum::Position>>>().swap(a->matchedReferencesPerQuery_CombiPositions_LastPositionInRange);
	vector<vector<vector<Enum::Position>>>().swap(a->matchedReferencesPerQuery_CombiPositions);
	vector<vector<int>>().swap(a->matchedReferencesPerQuery_FileIDs);
	vector<vector<char>*>().swap(a->querySequences);
	vector<SEQ_ID_t>().swap(a->queryIDs);

	vector<MatrixResult>().swap(matrixResults);

	// Release this thread
	a->multiThreading->mutMainMultithreads.lock();
	a->multiThreading->runningThreadsAnalysis--;
	a->multiThreading->threadsFinished.push_back(vectorThreadID);
	a->multiThreading->mutMainMultithreads.unlock();


	// Unlock this device
	a->multiThreading->mutexAnalysis[a->DeviceID] = false;
	a->multiThreading->mutexCUDARunning[a->hardware->DeviceID[DeviceID]].unlock();


	a->multiThreading->mutGPUResults.lock();
	a->hardware->TryAutoIncreaseBlocksize(DeviceID, spentTime, a->PrepareSpentTime, a->queryIDs.size(), a->multiThreading->maxCPUThreads);
	a->hardware->DeviceQueueSize[DeviceID]--;
	(*a->TotalQuerySequencesAnalysed) += numOfQueriesBridged;
	a->multiThreading->mutGPUResults.unlock();

	delete[] ReferenceSequences_Buffer;
	delete a;

	return NULL;
}

// Sort data based on Hashmap_ID and HashStreamPosition
// When threads are less than 2 or data length is less than number of threads, do normal sort
// Otherwise, split data in half and sort each half in a separate thread, then merge the sorted halves
void mtSort_ToLoad(Analyser::References_ToLoad *data, size_t len, int nbThreads)
{
	if (nbThreads < 2 || len <= nbThreads) {
		// Single thread sort
		sort(data, (&(data[len])), [&](const Analyser::References_ToLoad& i, const Analyser::References_ToLoad& j) {
			if (i.Hashmap_ID < j.Hashmap_ID) return true;
			if (i.Hashmap_ID > j.Hashmap_ID) return false;

			if (i.HashStreamPosition < j.HashStreamPosition) return true;
			if (i.HashStreamPosition > j.HashStreamPosition) return false;
			return false;
		});


	}
	else {
		//Multi-threaded sort
		std::future<void> b = std::async(std::launch::async, mtSort_ToLoad, data, len / 2, nbThreads - 2);
		std::future<void> a = std::async(std::launch::async, mtSort_ToLoad, &data[len / 2], len - len / 2, nbThreads - 2);

		a.wait();
		b.wait();

		std::inplace_merge(data, &data[len / 2], &data[len], [&](const Analyser::References_ToLoad& i, const Analyser::References_ToLoad& j) {
			if (i.Hashmap_ID < j.Hashmap_ID) return true;
			if (i.Hashmap_ID > j.Hashmap_ID) return false;

			if (i.HashStreamPosition < j.HashStreamPosition) return true;
			if (i.HashStreamPosition > j.HashStreamPosition) return false;
			return false;
		});
	}
}

// Open file stream with retries
void OpenStream(ifstream* s, char* file)
{
	size_t retryCount = 0;

	while (!s->is_open())
	{
		try
		{
			s->open(file, ios::in | ios::binary);
		}
		catch (...) {

			std::this_thread::sleep_for(Sequences::FILE_OPEN_FAILED_WAIT_MS); // Just give the CPU some rest..

			if (retryCount >= Sequences::MAX_RETRY_OPEN_FILE)
			{
				cerr << "Unable to open new file stream for " << file;
				exit(1);
			}
		}
		retryCount++;
	}
}

// Pre-reserve memory for head-tail sequences
void Analyser::PreloadReferences_HeadTail_Prereserve_Mem(vector<SEQ_ID_t>* R, vector<Enum::LazyData>* lazyData, vector<SEQ_ID_t>* lazyDataSizes, vector<vector<Enum::Position>>* combiPosition, vector<vector<Enum::Position>>* combiPosition_Last, vector<vector<Enum::HeadTailSequence>>* dest, vector<HASH_STREAMPOS>* refStreamPos, size_t considerThreshold, size_t* ReferenceSequences_HeadTail_Buffer_Size, mutex* mutex_ReferenceSequences_HeadTail_Buffer_Size)
{
	if (R->size() == 0)
		return;

	dest->reserve(R->size());

	int prev_HashmapID = Hashmap::GetHashmapID((*R)[0]);

	vector<Enum::HeadTailSequence>* ptrDest;
	vector<Enum::Position>* ptrCombiPosition = &(*combiPosition)[0];
	vector<Enum::Position>* ptrCombiPosition_Last = &(*combiPosition_Last)[0];
	size_t totalHeadTailChars = 0;
	for (size_t i = 0; i < R->size(); i++)
	{
		const size_t size_combiPosition = ptrCombiPosition->size();
		dest->emplace_back();
		ptrDest = &dest->back();
		ptrDest->reserve(size_combiPosition);
		if (size_combiPosition > 0)
		{
			ptrDest->emplace_back();
			Enum::HeadTailSequence* ptrHTS = &ptrDest->back();
			Enum::Position* ptrCombiPosition_Pos = &(*ptrCombiPosition)[0];
			Enum::Position* ptrCombiPosition_Last_Pos = &(*ptrCombiPosition_Last)[0];
			size_t refSize = (*lazyDataSizes)[(*R)[i]];
			for (size_t cID = 0; cID < size_combiPosition; cID++)
			{

				size_t numCharsTail = min(considerThreshold, refSize - ptrCombiPosition_Last_Pos->Reference);
				size_t numCharsHead = std::min<size_t>(ptrCombiPosition_Pos->Reference, considerThreshold);
				totalHeadTailChars += numCharsTail;
				totalHeadTailChars += numCharsHead;

				ptrHTS->Head_Size = numCharsHead;
				ptrHTS->Tail_Size = numCharsTail;
				ptrHTS++;

				ptrCombiPosition_Pos++;
				ptrCombiPosition_Last_Pos++;

			}
		}
		ptrDest++;
		ptrCombiPosition++;
		ptrCombiPosition_Last++;
	}

	mutex_ReferenceSequences_HeadTail_Buffer_Size->lock();
	*ReferenceSequences_HeadTail_Buffer_Size += totalHeadTailChars;
	mutex_ReferenceSequences_HeadTail_Buffer_Size->unlock();
}

// Preload references from disk using local buffer and grouping reads
void TPreloadReferences_LoadFromDisk_LocalBuffer(Analyser::References_ToLoad* rtl_Current, Analyser::References_ToLoad* rtl_end)
{
	ifstream s;
	char* LocalIFStreamBuffer;
	size_t LocalIFStreamBufferSize = 4096;
	LocalIFStreamBuffer = new char[LocalIFStreamBufferSize];

	int prev_HashmapID = 0;

	s.rdbuf()->pubsetbuf(LocalIFStreamBuffer, LocalIFStreamBufferSize);

	OpenStream(&s, &Hashmap::HashmapFileLocations[0][0]);
	vector<char>* prev_DstReference = nullptr;

	const size_t maxSizeBytes = 1 * 1000 * 1000; //  How many bytes can 1 disk read do
	const size_t maxByteDiffernce = 1 * 1000; // How many bytes may 2 different heads be apart from each other
	HASH_STREAMPOS firstPosInShortList = 0;
	int firstHashmapIDInShortList = 0;


	size_t currentReadBufferSize = 0;
	char* readBuffer = new char[currentReadBufferSize];


	Analyser::References_ToLoad* shortList_Start = rtl_Current;
	Analyser::References_ToLoad* rtl_Previous = rtl_Current;

	firstPosInShortList = shortList_Start->HashStreamPosition;
	firstHashmapIDInShortList = shortList_Start->Hashmap_ID;

	HASH_STREAMPOS shortList_End = 0;

	while (true)
	{

		if (rtl_Current > rtl_end ||
			rtl_Current->HashStreamPosition - rtl_Previous->HashStreamPosition > maxByteDiffernce ||
			rtl_Current->HashStreamPosition - firstPosInShortList > maxSizeBytes ||
			rtl_Current->Hashmap_ID != firstHashmapIDInShortList)
		{


			if (firstHashmapIDInShortList != prev_HashmapID)
			{
				s.close();
				OpenStream(&s, &Hashmap::HashmapFileLocations[firstHashmapIDInShortList][0]);
				prev_HashmapID = firstHashmapIDInShortList;

			}

			size_t readSize = shortList_End - firstPosInShortList;

			// Only allocate new buffer when we need more than the previous round
			if (readSize > currentReadBufferSize)
			{
				delete[] readBuffer;
				readBuffer = new char[readSize];
			}

			Sequences::GetLazyContent_HeadTail(&s, &shortList_Start->HashStreamPosition, readBuffer, readSize);

			size_t ShortListSize = distance(shortList_Start, rtl_Current);
			Analyser::References_ToLoad* ptrShortList = shortList_Start;

			for (size_t i = 0; i < ShortListSize; i++)
			{
				memcpy(ptrShortList->dstReference, readBuffer + (ptrShortList->HashStreamPosition - firstPosInShortList), ptrShortList->dstSize);
				ptrShortList++;
			}


			if (rtl_Current > rtl_end)
				break;

			shortList_Start = rtl_Current;
			firstPosInShortList = shortList_Start->HashStreamPosition;
			firstHashmapIDInShortList = shortList_Start->Hashmap_ID;
			shortList_End = 0;
		}

		if (rtl_Current->HashStreamPosition + rtl_Current->dstSize > shortList_End)
			shortList_End = rtl_Current->HashStreamPosition + rtl_Current->dstSize;

		rtl_Previous = rtl_Current;
		rtl_Current++;
	}

	delete[] readBuffer;

	s.close();
}

// Preload references in query list
void Analyser::PreloadReferences_InQueryList(Sequences* sequences, vector<vector<SEQ_ID_t>>* References, vector<vector<vector<Enum::Position>>>* comboPosition, vector<vector<vector<Enum::Position>>>* combiPosition_Last, vector<vector<vector<Enum::HeadTailSequence>>>* headTailSequences, vector<HASH_STREAMPOS>* refStreamPos, size_t considerThreshold, char** ReferenceSequences_Buffer)
{

	if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode != Enum::Hashmap_MemoryUsageMode::Low)
		return;

	if (comboPosition->size() == 0)
		return;


	size_t startTimeThreads_InQuery = clock();
	size_t startTimeThreads_InQuery_FirstPart = clock();

	float mDebugTime;

	auto begin = high_resolution_clock::now();





	size_t count = 0;
	vector<vector<Enum::Position>>* ptrCP = &(*comboPosition)[0];
	for (int i = 0; i < combiPosition_Last->size(); i++)
	{
		vector<Enum::Position>* ptrP = &(*ptrCP)[0];
		for (int j = 0; j < ptrCP->size(); j++)
		{
			count += ptrP->size();
			ptrP++;
		}
		ptrCP++;
	}
	vector<future<void>> _futures;



	begin = high_resolution_clock::now();

	vector<vector<Enum::Position>>* ptrCombiPosition = &(*comboPosition)[0];
	vector<vector<Enum::Position>>* ptrCombiPosition_Last = &(*combiPosition_Last)[0];
	vector<vector<Enum::HeadTailSequence>>* ptrheadTailSequences = &(*headTailSequences)[0];


	size_t ReferenceSequences_HeadTail_Buffer_Size = 0;
	mutex mutex_ReferenceSequences_HeadTail_Buffer;
	for (int i = 0; i < References->size(); i++)
	{


		if ((*References)[i].size() != 0)
			PreloadReferences_HeadTail_Prereserve_Mem(&(*References)[i], &sequences->referenceSequences_Lazy, &sequences->referenceSequencesSizes, ptrCombiPosition, ptrCombiPosition_Last, ptrheadTailSequences, refStreamPos, considerThreshold, &ReferenceSequences_HeadTail_Buffer_Size, &mutex_ReferenceSequences_HeadTail_Buffer);


		ptrCombiPosition++;
		ptrCombiPosition_Last++;
		ptrheadTailSequences++;
	}

	Asynchronise::wait_for_futures(&_futures);

	*ReferenceSequences_Buffer = new char[ReferenceSequences_HeadTail_Buffer_Size];



	begin = high_resolution_clock::now();





	// Build list of pointers to be able to load the sequences from disk
	ptrCombiPosition = &(*comboPosition)[0];
	ptrCombiPosition_Last = &(*combiPosition_Last)[0];
	ptrheadTailSequences = &(*headTailSequences)[0];


	char* ptrHTLBuffer = *ReferenceSequences_Buffer;


	vector<References_ToLoad>* toLoad = new vector<References_ToLoad>();
	toLoad->reserve(count * 2);




	for (int i = 0; i < References->size(); i++)

	{

		vector<Enum::Position>* ptrCP_i = &(*ptrCombiPosition)[0];
		vector<Enum::Position>* ptrCP_L_i = &(*ptrCombiPosition_Last)[0];
		vector<Enum::HeadTailSequence>* ptrHT_i = &(*ptrheadTailSequences)[0];
		vector<SEQ_ID_t>* ptrReference = &(*References)[i];

		for (int j = 0; j < ptrCombiPosition->size(); j++)
		{
			SEQ_ID_t referenceID = (*ptrReference)[j];
			size_t referenceSize = sequences->referenceSequencesSizes[referenceID];
			HASH_STREAMPOS startStreamPos = (*refStreamPos)[referenceID];

			int hashmapID = Hashmap::GetHashmapID(referenceID);



			Enum::Position* ptrCP_ij = &(*ptrCP_i)[0];
			Enum::Position* ptrCP_L_ij = &(*ptrCP_L_i)[0];
			Enum::HeadTailSequence* ptrHT_ij = &(*ptrHT_i)[0];

			for (int t = 0; t < ptrCP_i->size(); t++)
			{
				size_t numCharsHead = std::min<size_t>(ptrCP_ij->Reference, considerThreshold);
				size_t numCharsTail = min(considerThreshold, referenceSize - ptrCP_L_ij->Reference);
				HASH_STREAMPOS StreamPos = startStreamPos;
				StreamPos += ptrCP_ij->Reference;
				StreamPos -= numCharsHead;

				ptrHT_ij->SequenceLength = referenceSize;
				ptrHT_ij->Head = ptrHTLBuffer;
				if (numCharsHead != 0)
					toLoad->emplace_back(StreamPos, ptrHTLBuffer, hashmapID, numCharsHead);
				ptrHTLBuffer = ptrHTLBuffer + numCharsHead;



				StreamPos += numCharsHead;
				StreamPos += ptrCP_L_ij->Reference - ptrCP_ij->Reference;
				ptrHT_ij->Tail = ptrHTLBuffer;
				if (numCharsTail != 0)
					toLoad->emplace_back(StreamPos, ptrHTLBuffer, hashmapID, numCharsTail);
				ptrHTLBuffer = ptrHTLBuffer + numCharsTail;


				ptrCP_ij++;
				ptrCP_L_ij++;
				ptrHT_ij++;
			}

			ptrCP_i++;
			ptrCP_L_i++;
			ptrHT_i++;
		}


		ptrCombiPosition++;
		ptrCombiPosition_Last++;
		ptrheadTailSequences++;
	}



	begin = high_resolution_clock::now();


	mtSort_ToLoad(toLoad->data(), toLoad->size(), 1);

	begin = high_resolution_clock::now();

	size_t numOfThreads = 20;// min((size_t)multiThreading->maxCPUThreads, min(toLoad->size(), (size_t)200)); // Don't use to much, since every thread opens a new ifstream which takes time
	numOfThreads = max((size_t)1, numOfThreads);


	if (numOfThreads != 0 &&
		toLoad->size() > 0)
	{
		size_t numOf_ToLoad_perThread = max((size_t)1, toLoad->size() / numOfThreads);


		Analyser::References_ToLoad* ptrBeginToLoad = &(*toLoad)[0];
		Analyser::References_ToLoad* ptrEndToLoad = &(*toLoad)[toLoad->size() - 1];

		for (int i = 0; i < numOfThreads; i++)
		{

			size_t start = i * numOf_ToLoad_perThread;
			size_t end = (i * numOf_ToLoad_perThread) + numOf_ToLoad_perThread - 1;

			// Fewer items to load than threads: nothing left for this and the following threads
			if (start >= toLoad->size())
				break;

			if (i == numOfThreads - 1)
				_futures.push_back(std::async(launch::async, TPreloadReferences_LoadFromDisk_LocalBuffer, ptrBeginToLoad + start, ptrEndToLoad));
			else
				_futures.push_back(std::async(launch::async, TPreloadReferences_LoadFromDisk_LocalBuffer, ptrBeginToLoad + start, ptrBeginToLoad + end));
		}


		Asynchronise::wait_for_futures(&_futures);

		begin = high_resolution_clock::now();
	}



	if (UseTrashCan)// && Hashmap::Hashmap_Load_Reference_Memory_UsageMode != Enum::Hashmap_MemoryUsageMode::High)
	{
		mTrashCan.lock();
		trashcan_Reference_ToLoad.push_back(toLoad);
		mTrashCan.unlock();
	}
	else
	{
		delete toLoad;
	}



}

