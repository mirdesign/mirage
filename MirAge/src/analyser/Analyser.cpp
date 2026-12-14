#include "Analyser.h"
#include "AnalyserGlobals.h"
bool ddebug(false);


#include <numeric>
vector<future<void>> futureCleancombiPosition;
bool UseTrashCan(false);
Enum::Analysis_Modes Analyser::SpeedMode = Enum::Analysis_Modes::Fast;
bool Analyser::bUseReverseComplementInQuery = true;
size_t combiPosition_Size_Highest = 500;


Configuration *Analyser::configuration;



#include <iomanip>


#ifdef __linux__



size_t Analyser::GetMemMachineFreeB() {
	try
	{
		string key;
		ifstream f("/proc/meminfo");
		while (f >> key) {
			if (key == "MemAvailable:") {
				size_t mem;
				if (f >> mem) {
					return mem * 1000; // * 1000 for kb to b
				}
				else {
					return 0;
				}
			}
			// ignore rest of the line
			f.ignore(numeric_limits<streamsize>::max(), '\n');
		}
	}
	catch (...) {}
	return 0;
}




int Analyser::GetMemFreePercentage()
{
	struct sysinfo myinfo;
	unsigned long total_bytes;
	unsigned long free_bytes;
	sysinfo(&myinfo);
	total_bytes = myinfo.mem_unit * myinfo.totalram;
	return (100.0 / total_bytes) * Analyser::GetMemMachineFreeB();
}



unsigned long Analyser::GetMemMachineGB()
{
	struct sysinfo myinfo;
	unsigned long total_bytes;
	const double gigabyte = 1024 * 1024 * 1024;
	sysinfo(&myinfo);
	total_bytes = myinfo.totalram / gigabyte;
	return total_bytes;
}





#else



size_t Analyser::GetMemMachineFreeB()
{
	MEMORYSTATUSEX status;
	status.dwLength = sizeof(status);
	GlobalMemoryStatusEx(&status);
	return status.ullAvailPhys;
}

int Analyser::GetMemFreePercentage()
{
	MEMORYSTATUSEX status;
	status.dwLength = sizeof(status);
	GlobalMemoryStatusEx(&status);
	return 100 - status.dwMemoryLoad;
}


unsigned long Analyser::GetMemMachineGB()
{
	MEMORYSTATUSEX status;
	status.dwLength = sizeof(status);
	GlobalMemoryStatusEx(&status);
	const double gigabyte = 1024 * 1024 * 1024;

	return (unsigned long)status.ullTotalPhys / gigabyte;
}
#endif


atomic<float> debug_timing_1;
atomic<float> debug_timing_2a;
atomic<float> debug_timing_2;
atomic<float> debug_timing_3;
atomic<float> debug_timing_4;
atomic<float> debug_timing_5;
atomic<float> debug_timing_6;
atomic<float> debug_timing_7;
atomic<float> debug_timing_8;
atomic<float> debug_timing_9;
atomic<float> debug_timing_10;
atomic<float> debug_timing_11;





mutex mTrashCan;
mutex mTrashCan_Analysis_Arguments;
vector<vector<pair<pair<SEQ_ID_t, Enum::Position>*, pair<SEQ_ID_t, Enum::Position>*>>> trashcan;
vector<Analyser::Analysis_Arguments*> trashcan_Analysis_Arguments;
vector<vector<Analyser::References_ToLoad>*> trashcan_Reference_ToLoad;
vector<vector<hashmap_HeadTailBuffer>*> trashcan_HashmapHeadTailBuffers;
vector<vector<unordered_map<HASH_STREAMPOS, BufferHashmapToReadFromFile>>> trashcan_MatchedHashStreamPos;
vector<vector<byte*>> trashcan_buffer_total_start;
vector<vector<vector<vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>>>> trashcan_loadedStreamIterators;
vector<Analyser::PrepareGPU_Arguments*> trashcan_PrepareGPU_Arguments;


///

/// Calculate highest MirAge score using CPU
///









//Prepare lookup tables for next hash positions
mutex mFoundRefID_Pos_Pairs_AddHighestOnly;




mutex mTest;

//

#include<thread>


#include<thread>






vector<future<void>> fDeletetrashcan;
mutex mClearThrashCan;
atomic_bool stopClearTrashcan(false);
// Clear trashcan memory, is called in low cpu usage moments
void ClearThrashCan(bool EnsistRun = false)
{

	if (stopClearTrashcan)
		return;
	if (!EnsistRun)
	{
		if (!mClearThrashCan.try_lock())
			return;

		if (trashcan.size() == 0 &&
			trashcan_Reference_ToLoad.size() == 0 &&
			trashcan_HashmapHeadTailBuffers.size() == 0 &&
			trashcan_MatchedHashStreamPos.size() == 0 &&
			trashcan_buffer_total_start.size() == 0 &&
			trashcan_loadedStreamIterators.size() == 0 &&
			trashcan_PrepareGPU_Arguments.size() == 0 &&
			trashcan_Analysis_Arguments.size() == 0)
		{
			mClearThrashCan.unlock();
			return;
		}
	}

	vector<Analyser::PrepareGPU_Arguments*> trashcan_PrepareGPU_Arguments_Copy;

	mTrashCan.lock();
	vector<vector<vector<vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>>>> trashcan_loadedStreamIterators_Copy;


	vector<vector<pair<pair<SEQ_ID_t, Enum::Position>*, pair<SEQ_ID_t, Enum::Position>*>>> trashcan_Tmp;
	vector<vector<Analyser::References_ToLoad>*> trashcan_Reference_ToLoad_Tmp;
	vector<vector<hashmap_HeadTailBuffer>*> trashcan_HashmapHeadTailBuffers_Tmp;
	vector< Analyser::Analysis_Arguments*>  trashcan_Analysis_Arguments_Copy;
	vector<vector<unordered_map<HASH_STREAMPOS, BufferHashmapToReadFromFile>>> trashcan_MatchedHashStreamPos_Copy;
	vector<vector<byte*>> trashcan_buffer_total_start_Copy;


	trashcan_Tmp.swap(trashcan);
	trashcan_Reference_ToLoad_Tmp.swap(trashcan_Reference_ToLoad);
	trashcan_HashmapHeadTailBuffers_Tmp.swap(trashcan_HashmapHeadTailBuffers);
	trashcan_MatchedHashStreamPos_Copy.swap(trashcan_MatchedHashStreamPos);
	trashcan_buffer_total_start_Copy.swap(trashcan_buffer_total_start);
	trashcan_loadedStreamIterators_Copy.swap(trashcan_loadedStreamIterators);
	trashcan_PrepareGPU_Arguments_Copy.swap(trashcan_PrepareGPU_Arguments);



	mTrashCan.unlock();


	if (stopClearTrashcan)
		return;

	mTrashCan_Analysis_Arguments.lock();
	trashcan_Analysis_Arguments_Copy.swap(trashcan_Analysis_Arguments);
	mTrashCan_Analysis_Arguments.unlock();


	for (auto t : trashcan_Tmp)
	{


		if (stopClearTrashcan)
			return;
	}



	for (auto t : trashcan_Reference_ToLoad_Tmp)
	{

		if (stopClearTrashcan)
			return;
		delete t;
	}

	for (auto t : trashcan_PrepareGPU_Arguments_Copy)
	{

		if (stopClearTrashcan)
			return;

		delete t;
	}

	for (auto t : trashcan_HashmapHeadTailBuffers_Tmp)
	{

		if (stopClearTrashcan)
			return;
		delete t;
	}

	for (auto t : trashcan_loadedStreamIterators_Copy)
	{

		if (stopClearTrashcan)
			return;
		vector<vector<vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>>>().swap(t);
	}
	for (auto t : trashcan_Analysis_Arguments_Copy)
	{

		if (stopClearTrashcan)
			return;

		delete[] t->ReferenceSequences_Buffer;

		delete t;
	}

	for (auto t : trashcan_buffer_total_start_Copy)
	{
		if (stopClearTrashcan)
			return;
		for (auto e : t)
		{
			delete[] e;
		}
	}


	if (!EnsistRun)
		mClearThrashCan.unlock();
}

mutex fWorkerThreads_tPrepare_Mutex;
int numWorkers_Max_Concurent_Active = 1;
atomic_int numWorkers_Active;
atomic_bool TPrepareGPUAnalysis_Worker_Active;
vector< Analyser::PrepareGPU_Arguments*>  fWorkerThreads_tPrepare_Jobs;
bool TPrepareGPUAnalysis_Worker_Run(true);

void Analyser::CleanUp()
{

	TPrepareGPUAnalysis_Worker_Run = false;


	while (numWorkers_Active > 0)
		multiThreading->SleepGPU();

#ifdef __linux__

#else

	for (auto wt : workerThreads)
	{
		wt->join();
		delete wt;
	}

#endif

	workerThreads.clear();
	fWorkerThreads_tPrepare_Jobs.clear();
	fWorkerThreads_tPrepare_Jobs.shrink_to_fit();


}

void* TPrepareGPUAnalysis_Worker(void*)
{
	MultiThreading mt;

	vector<hashmap_streams*>  referenceHashMap_Lazy;



	vector<hashmap_MatchedHashStreamPos*> MatchedHashStreamPos;
	MatchedHashStreamPos.reserve(Hashmap::HashmapFileLocations.size());

	for (size_t i = 0; i < Hashmap::HashmapFileLocations.size(); i++)
	{
		MatchedHashStreamPos[i] = new hashmap_MatchedHashStreamPos();
	}

	while (TPrepareGPUAnalysis_Worker_Run) {

		while (!TPrepareGPUAnalysis_Worker_Active)
			mt.SleepTPrepareWorkerThread();

		fWorkerThreads_tPrepare_Mutex.lock();

		if (fWorkerThreads_tPrepare_Jobs.size() == 0 ||
			numWorkers_Active >= numWorkers_Max_Concurent_Active)
		{
			mt.SleepTPrepareWorkerThread(); // Inside lock, So other threads sleep as well while trying to get a lock
			fWorkerThreads_tPrepare_Mutex.unlock();
			continue;
		}

		// There is work to do
		numWorkers_Active++;


		// Get next arguments to work with
		Analyser::PrepareGPU_Arguments* preArg = fWorkerThreads_tPrepare_Jobs.back();
		fWorkerThreads_tPrepare_Jobs.pop_back();

		fWorkerThreads_tPrepare_Mutex.unlock();

		// Make use of this local threat buffers. This way, these buffers are reused for next worker runs
		preArg->MatchedHashStreamPos = &MatchedHashStreamPos;
		preArg->ReferenceHashMap_Lazy = &referenceHashMap_Lazy;

		// Execute Prepare of analysis
		Analyser::TPrepareGPUAnalysis(preArg);

		preArg->QueryIDs.clear();
		preArg->QueryIDs.shrink_to_fit();

		delete preArg;
		preArg = nullptr;

		// Clean up for the next worker run
		for (size_t i = 0; i < Hashmap::HashmapFileLocations.size(); i++)
			MatchedHashStreamPos[i]->clear();

		numWorkers_Active--;
	}

	return NULL;
}

// Main analysis execution function for multi hardware setup
void Analyser::ExecuteAnalysis_MultiHardware(size_t timeStartProgram)
{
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


	bool AllSequencesAnalysed(false);
	int cntHardwareExecutionJobs = 0;
	size_t numOfQuerySequences = (sequences->inputSequences->size());
	if (bUseReverseComplementInQuery)
		numOfQuerySequences /= 2;


	// Fast forward to the correct sequence if multiplatform is used
	if (multiNodePlatform->divideSequenceReadBetweenNodes)
		Query_Processed_LastID = multiNodePlatform->Analyse_Sequences_From_Index;

#if defined(__CUDA__) || defined(__OPENCL__)
	display->logWarningMessage << "To prevent hardware failure, please always use" << endl;
	display->logWarningMessage << "CTRL-C to end (or pause) this program." << endl;
	display->FlushWarning();
#endif

	display->DisplayHeader("Start analysing");
	display->DisplayTitle("* = Auto increase system active.", true);
	display->DisplayTitle("    (Trying to determine the optimal blocksize for the combination of your data and hardware-> Time estimation available during this process is an overestimation.)", true);
	display->ShowProgressHeading(false);

	size_t startTimeAnalyse = time(NULL);

	size_t spentSecondsInitialising = time(NULL) - timeStartProgram;


#if defined(__CUDA__) 
	InitialiseCuda(hardware->Devices.size());
#endif
	clock_t begin_time_OverAll = clock();


	size_t numCores = (size_t)max((unsigned int)1, thread::hardware_concurrency());
	size_t TotalPrepareThreads = (size_t)min((size_t)this->multiThreading->maxCPUThreads, (numCores * 40) + 1);
	size_t numWorkers = numCores * 4;
	numWorkers_Max_Concurent_Active = numWorkers;
	numWorkers_Active = 0;
	TPrepareGPUAnalysis_Worker_Active = false;

	for (size_t i = 0; i < numWorkers; i++)  // * 4 so we can run TPrepareGPUAnalysis which are clearing memory and analyzing together
	{

#ifdef __linux__
		pthread_t pthreadID;
#else
		thread* t;
#endif

		bool threadStarted(false);
		int threadRetryCount = 0;
		int errorCode = 0;
		// Protect against a failed start of a new thread. Wait some time and try again; resources might be free after a while.
		// Auto increase mode will downsize the number of threads, so we will find the optimal #threads automatically.
		while (!threadStarted)
		{

			bool startSuccess(false);
			bool ErrorCodeAgain(false);
#ifdef __linux__

			int threadStartResult = pthread_create(&pthreadID, NULL, TPrepareGPUAnalysis_Worker, NULL);
			startSuccess = threadStartResult == 0;
			ErrorCodeAgain = threadStartResult == EAGAIN;
			errorCode = threadStartResult;
			workerThreads.emplace_back(pthreadID);
			pthread_detach(pthreadID);  // Detach, so it will just ends when thread is finished
#else


			try
			{
				t = new thread(TPrepareGPUAnalysis_Worker, nullptr);
				workerThreads.emplace_back(t);
				startSuccess = true;
			}
			catch (const std::system_error& e)
			{
				ErrorCodeAgain = e.code().value() == static_cast<int>(std::errc::resource_unavailable_try_again);
			}

#endif
			if (startSuccess)
			{
				threadStarted = true;
#ifdef __linux__
				pthread_detach(pthreadID);  // Detach, so it will just ends when thread is finished
#endif

			}
			else if (threadRetryCount < MultiThreading::THREAD_MAX_RETRY_COUNT && ErrorCodeAgain)
			{
				threadRetryCount++;
				std::this_thread::sleep_for(MultiThreading::THREAD_START_FAILED_WAIT_SLEEP); // Just give the CPU some rest..
			}
			else
			{
				display->logWarningMessage << "Does your machine have enough resources left?" << endl;
				display->logWarningMessage << "Try to set Hardware_BlockSize_AutoIncrease_Enabled=0 for your CPU in your configuration or lower the Hardware_maxCPUThreads setting until you don't get this error." << endl;
				display->logWarningMessage << "Error phase: Pre process" << endl;
				display->logWarningMessage << "Error code: " << errorCode << endl;
				display->logWarningMessage << "Running threads: " << this->multiThreading->runningThreadsGPUPreAnalysis << endl;
				display->logWarningMessage << "Program will stop." << endl;
				display->FlushWarning(true);
			}

		}



	}
	while (!AllSequencesAnalysed)
	{
#if defined(__CUDA__) || defined(__OPENCL__)
		// Check if the user pressed CTRL-C to pause the program
		if (hardware->GPUAcceleration_Enabled)
			signalHandler->PauseProgramByUserRequest();
#endif

		// Kill finsihed threads
		multiThreading->TerminateFinishedThreads(false);

		// Loop through all available hardware to check if we have 1 free to let it analyse the current sequence
		for (int DeviceID = 0; DeviceID < hardware->AvailableHardware; DeviceID++)
		{

			// Skip if current hardware is disabled
			if (!hardware->DeviceEnabled[DeviceID])
				continue;

			auto fullbegin = high_resolution_clock::now();

			if (!AllSequencesAnalysed && hardware->DeviceQueueSize[DeviceID] < Hardware::MaxDeviceQueueSize)
			{

				float mDebugTime;
				auto begin = high_resolution_clock::now();
				auto begin_prepare = high_resolution_clock::now();


				if (hardware->Device_QuerySize[DeviceID] > 0)
				{
					float spentTime = (float)duration<double, ratio<1, 1>>(std::chrono::high_resolution_clock::now() - hardware->Device_begin_time[DeviceID]).count();

					hardware->TryAutoIncreaseBlocksize(DeviceID, spentTime, 0, hardware->Device_QuerySize[DeviceID], multiThreading->maxCPUThreads);
				}

				hardware->Device_begin_time[DeviceID] = std::chrono::high_resolution_clock::now();


#ifdef show_timings
				mDebugTime = (float(clock() - begin_time_OverAll) / (CLOCKS_PER_SEC / 1000));
				printf(" Start since last time (%f sec) \n", mDebugTime / 1000);
#endif


				// First do some cleanup and try to keep memory usage efficient
				// Check how much memory is left and clean up the hashmap lazy loading cache if needed


				clock_t begin_time_total = clock();



				//// Lock the device, so we protect the cache from being deleted by the 'tidy' method


				multiThreading->mutexAnalysis[DeviceID] = true;

				multiThreading->mutGPUResults.lock();


				// We've hardware to work with! Utilize! :)
				hardware->DeviceQueueSize[DeviceID]++;

				// Prereset the device (in parallel so when it takes a long time, we can do the preparation of the data in parallel)

				// Prepare input data
				size_t blockSize = hardware->BlockSize_Current[DeviceID];

				SEQ_ID_t offset = Query_Processed_LastID;
				SEQ_ID_t offsetStart = offset;
				Query_Processed_LastID += blockSize;

				// If Load is divided over platforms, check if we're already at the end of all sequences after this run.
				// Recalculate the number of sequences if that is the case.
				if (multiNodePlatform->divideSequenceReadBetweenNodes)
				{
					if (Query_Processed_LastID >= multiNodePlatform->Analyse_Sequences_To_Index + 1)
					{
						// We have less sequences to work with than we can give this piece of hardware to work on.
						// Recalculate!
						Query_Processed_LastID = multiNodePlatform->Analyse_Sequences_To_Index + 1;
						AllSequencesAnalysed = true;
					}
				}
				else
				{
					if (offset + blockSize >= numOfQuerySequences) // We're at the end
					{
						Query_Processed_LastID = offset + (numOfQuerySequences - offset);
						AllSequencesAnalysed = true;
					}
				}





				begin = high_resolution_clock::now();

				// Initialise the working order for current hardware
				Analysis_Arguments* argsForGPU = new Analysis_Arguments(); // Will be deleted in thread itself


				// Pause CPU analysis to give time for preparation fase forTPreloadReferences_LoadFromDisk_LocalBuffer current hardware device.
				// This will prevent stalling the GPU since it will get full CPU support.

				if (hardware->Type[DeviceID] == Hardware::HardwareTypes::GPU)
					multiThreading->SetGPUActive(true, hardware->DeviceID[DeviceID]);

				bool addSequencesToArgs(true);



				while (addSequencesToArgs)
				{

					clock_t begin_time_addSequencesToArgs = clock();

					SEQ_AMOUNT_t numQIDs_PerThread = Query_Processed_LastID - offset;


					//start multiple thread to prepare GPU analysis.
					numQIDs_PerThread /= TotalPrepareThreads;
					numQIDs_PerThread = (numQIDs_PerThread < 1 ? 1 : numQIDs_PerThread);

					if (bUseReverseComplementInQuery)
						numQIDs_PerThread *= 2;


					numQIDs_PerThread = numQIDs_PerThread - (numQIDs_PerThread % 2); // Always count per 2 (original + reverse complement).

					// Prepare the qID's which will be send to the threads
					vector<vector<SEQ_ID_t>> qIDs_ForThreads;
					vector<SEQ_ID_t> qIDs;
					qIDs_ForThreads.reserve(TotalPrepareThreads + 1);
					qIDs.reserve(Query_Processed_LastID - offset);
					size_t totalQIDs = 0;
					for (SEQ_ID_t i = offset; i < Query_Processed_LastID; i++)
					{
						// Do not analyse duplicate sequences
						if (sequences->SkipDuplicateSequences && sequences->CountDuplicateList[i].size() == 0)
						{
							if (Query_Processed_LastID != numOfQuerySequences && !(multiNodePlatform->divideSequenceReadBetweenNodes && Query_Processed_LastID > multiNodePlatform->Analyse_Sequences_To_Index))
								Query_Processed_LastID++; // Allow 1 extra query sequence to be added since we do not add this one
							continue;
						}
						totalQIDs++;
						qIDs.emplace_back(i);

						if (bUseReverseComplementInQuery)
						{
							totalQIDs++;
							qIDs.emplace_back(i + (numOfQuerySequences));
						}

						if (qIDs.size() >= numQIDs_PerThread)
						{
							qIDs_ForThreads.emplace_back(qIDs);
							qIDs.clear();
						}
					}

					if (qIDs.size() > 0)
						qIDs_ForThreads.emplace_back(qIDs); // Add remainings


					this->multiThreading->mutexGPUPrepare.lock();
					this->multiThreading->mutMainMultithreads.lock();

					size_t numQIDs_ForThreads = qIDs_ForThreads.size();


					argsForGPU->matchedReferencesPerQuery_CombiPositions_LastPositionInRange.resize(totalQIDs);
					argsForGPU->matchedReferencesPerQuery_HeadTailSequences.resize(totalQIDs);
					argsForGPU->matchedReferencesPerQuery_CombiPositions.resize(totalQIDs);
					argsForGPU->matchedReferencesPerQuery_RefPositions.resize(totalQIDs);
					argsForGPU->matchedReferencesPerQuery_QueryPositions.resize(totalQIDs);
					argsForGPU->matchedReferencesPerQuery.resize(totalQIDs);
					argsForGPU->querySequences.resize(totalQIDs);
					argsForGPU->queryIDs.resize(totalQIDs);
					argsForGPU->runningThreadsGPUPreAnalysis = 0;

					hardware->Device_QuerySize[DeviceID] = totalQIDs;


					TPrepareGPUAnalysis_Worker_Active = false;
					fWorkerThreads_tPrepare_Mutex.lock();
					fWorkerThreads_tPrepare_Jobs.reserve(fWorkerThreads_tPrepare_Jobs.size() + qIDs_ForThreads.size());
					size_t loopSize = qIDs_ForThreads.size();
					for (SEQ_ID_t i = 0; i < loopSize; i++)
					{
						fWorkerThreads_tPrepare_Jobs.emplace_back(new PrepareGPU_Arguments());

						PrepareGPU_Arguments* pgArgs = fWorkerThreads_tPrepare_Jobs.back();

						pgArgs->AnalysisArguments = argsForGPU;

						pgArgs->QueryIDs.insert(pgArgs->QueryIDs.begin(), qIDs_ForThreads[i].begin(), qIDs_ForThreads[i].end());
						pgArgs->ThreadResultID = i;
						pgArgs->NumQIDs_PerThread = numQIDs_PerThread;
						pgArgs->ThreadID = this->multiThreading->activeThreads.size();

						pgArgs->sequences = sequences;
						pgArgs->DeviceID = DeviceID;
						if (ConsiderThreshold_HashmapLoaded != -1)
							pgArgs->ConsiderThreshold = ConsiderThreshold_HashmapLoaded;
						else
							pgArgs->ConsiderThreshold = ConsiderThreshold;
						pgArgs->multiThreading = this->multiThreading;
						pgArgs->hardware = this->hardware;
						pgArgs->display = this->display;



						this->multiThreading->activeThreads.push_back(0); // We use worker threads now, so just push a placeholder 0
						argsForGPU->runningThreadsGPUPreAnalysis++;




					}

					for (auto q : qIDs_ForThreads)
						q.clear();
					qIDs_ForThreads.clear();

					begin = high_resolution_clock::now();


					fWorkerThreads_tPrepare_Mutex.unlock();
					TPrepareGPUAnalysis_Worker_Active = true;



					this->multiThreading->mutMainMultithreads.unlock();
					this->multiThreading->mutexGPUPrepare.unlock();

					// todo-nice-to-have
					// You could check which threads are already ready and add its return information in the main variables (done below)
					// You should check in order, so only proceed with the next folowing thread (you could do this in other multithread situations as well)
					// Wait until all threads are really finished running




#ifdef show_timings

					std::cout << " TPrepate all query done : " << duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin).count() << "\n";
					begin = high_resolution_clock::now();
#endif

					ClearThrashCan(true);







					if (argsForGPU->querySequences.size() < blockSize)
					{
						if (Query_Processed_LastID != numOfQuerySequences &&
							!(multiNodePlatform->divideSequenceReadBetweenNodes && Query_Processed_LastID > multiNodePlatform->Analyse_Sequences_To_Index))
						{

							offset = Query_Processed_LastID;

							Query_Processed_LastID += (blockSize - argsForGPU->querySequences.size()); // Calc available room for GPU

							if (multiNodePlatform->divideSequenceReadBetweenNodes)
							{
								if (Query_Processed_LastID >= multiNodePlatform->Analyse_Sequences_To_Index + 1)
								{
									// We have less sequences to work with than we can give this piece of hardware to work on.
									// Recalculate!
									Query_Processed_LastID = multiNodePlatform->Analyse_Sequences_To_Index + 1;
									AllSequencesAnalysed = true;
								}
							}
							else
							{
								if (Query_Processed_LastID >= numOfQuerySequences) // We're at the end
								{
									Query_Processed_LastID = offset + (numOfQuerySequences - offset);
									AllSequencesAnalysed = true;
								}
							}
						}
						else
							addSequencesToArgs = false;
					}
					else
						addSequencesToArgs = false;




					begin = high_resolution_clock::now();
				}


				// If we do not have any sequence to analyse, continue to the next block.
				if (argsForGPU->querySequences.size() == 0) // && argsForGPU->QueryIDs_DirectHits.size() == 0)
				{
					hardware->DeviceQueueSize[DeviceID]--;
					this->multiThreading->mutGPUResults.unlock();
					continue;
				}


				argsForGPU->sequences = sequences;
				argsForGPU->GPUEngine = &hardware->Devices[DeviceID];
				argsForGPU->numOfQueriesPigyBacked = Query_Processed_LastID - offsetStart;
				argsForGPU->GPUHardwareID = hardware->DeviceID[DeviceID];
				argsForGPU->DeviceID = DeviceID;
				argsForGPU->display = display;
				argsForGPU->multiThreading = this->multiThreading;
				argsForGPU->hardware = hardware;
				argsForGPU->ConsiderThreshold = ConsiderThreshold;
				argsForGPU->TotalQuerySequencesAnalysed = &TotalQuerySequencesAnalysed;
				argsForGPU->Output_Mode = &(configuration->Output_Mode);
				argsForGPU->logResultsToScreen = logResultsToScreen;
				argsForGPU->logManagerHighSensitivity = logManagerHighSensitivity;
				argsForGPU->logManagerHighPrecision = logManagerHighPrecision;
				argsForGPU->logManagerBalanced = logManagerBalanced;
				argsForGPU->logManagerRaw = logManagerRaw;
				argsForGPU->Output_HighestScoredResultsOnly = Output_HighestScoredResultsOnly;
				argsForGPU->threadID = (double)(multiThreading->activeThreads.size());
				argsForGPU->PrepareSpentTime = duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin_prepare).count();



				if (hardware->Type[DeviceID] == Hardware::HardwareTypes::GPU)
					multiThreading->SetGPUActive(false, hardware->DeviceID[DeviceID]);




				multiThreading->mutMainMultithreads.lock();



				// Start threads

#ifdef __linux__
				pthread_t pthreadID;
#else
				thread* t;
#endif

				bool threadStarted(false);
				int threadRetryCount = 0;
				int errorCode = 0;
				// Protect against a failed start of a new thread. Wait some time and try again; resources might be free after a while.
				// Auto increase mode will downsize the number of threads, so we will find the optimal #threads automatically.

				while (!threadStarted)
				{
					bool startSuccess(false);
					bool ErrorCodeAgain(false);
#ifdef __linux__

					int threadStartResult = -1;
					if (hardware->Type[DeviceID] == Hardware::HardwareTypes::CPU)
					{
						threadStartResult = pthread_create(&pthreadID, NULL, Analyser::TGetHighestScoreUsingCPU, argsForGPU);
					}
					else if (hardware->Type[DeviceID] == Hardware::HardwareTypes::GPU)
					{
						threadStartResult = pthread_create(&pthreadID, NULL, Analyser::TGetHighestScoreUsingGPU, argsForGPU);
					}
					else
					{
						display->logWarningMessage << "[ExecuteMultiGPUAnalysis] Unknown hardware type used!" << endl;
						display->logWarningMessage << "Program will stop." << endl;
						display->FlushWarning(true);
					}

					startSuccess = threadStartResult == 0;
					ErrorCodeAgain = threadStartResult == EAGAIN;
					errorCode = threadStartResult;
#else



					try
					{
						if (hardware->Type[DeviceID] == Hardware::HardwareTypes::CPU)
						{
							t = new thread(Analyser::TGetHighestScoreUsingCPU, argsForGPU);
						}
						else if (hardware->Type[DeviceID] == Hardware::HardwareTypes::GPU)
						{
							t = new thread(Analyser::TGetHighestScoreUsingGPU, argsForGPU);
						}
						else
						{
							display->logWarningMessage << "[ExecuteMultiGPUAnalysis] Unknown hardware type used!" << endl;
							display->logWarningMessage << "Program will stop." << endl;
							display->FlushWarning(true);
						}

						startSuccess = true;
					}
					catch (const std::system_error& e)
					{
						errorCode = e.code().value();
						ErrorCodeAgain = e.code().value() == static_cast<int>(std::errc::resource_unavailable_try_again);
					}

#endif
					if (startSuccess)
					{
						threadStarted = true;
#ifdef __linux__
						pthread_detach(pthreadID);  // Detach, so it will just ends when thread is finished
						multiThreading->activeThreads.push_back(pthreadID);
#else
						this->multiThreading->activeThreads.push_back(t);
#endif

						multiThreading->runningThreadsAnalysis++;
						multiThreading->runningLogResults++;


					}
					else if (threadRetryCount < MultiThreading::THREAD_MAX_RETRY_COUNT && ErrorCodeAgain)
					{
						threadRetryCount++;
						std::this_thread::sleep_for(MultiThreading::THREAD_START_FAILED_WAIT_SLEEP); // Just give the CPU some rest..
					}
					else
					{
						display->logWarningMessage << "Unable to start a new thread to analyse current sequence!" << endl;
						display->logWarningMessage << "Does your machine have enough resources left?" << endl;
						display->logWarningMessage << "Try to set Hardware_BlockSize_AutoIncrease_Enabled=0 for your CPU in your configuration or lower the Hardware_maxCPUThreads setting until you don't get this error." << endl;
						display->logWarningMessage << "Error phase: Core process" << endl;
						display->logWarningMessage << "Error code: " << errorCode << endl;
						display->logWarningMessage << "Thread ID: " << argsForGPU->threadID << endl;
						display->logWarningMessage << "Running threads: " << this->multiThreading->runningThreadsAnalysis << endl;
						display->logWarningMessage << "Program will stop." << endl;
						display->FlushWarning(true);
					}
				}


				cntHardwareExecutionJobs++;

				// Thread has been started..
				multiThreading->mutGPUResults.unlock();
				multiThreading->mutMainMultithreads.unlock();


				// Show some timing data
				try {

					int percentageFreeMem = Analyser::GetMemFreePercentage();
					if (TotalQuerySequencesAnalysed == 0)
					{
						display->ShowProgress(argsForGPU->querySequences.size() / 2, TotalQuerySequencesAnalysed, numOfQuerySequences, sequences->DuplicateQuerySequencesCount, DeviceID, hardware->TypeName[DeviceID], multiNodePlatform->Node_Current_Index, startTimeAnalyse, percentageFreeMem);
					}
					else
					{
						if (hardware->BlockSize_AutoIncrease_IsActive)
							display->ShowProgress(argsForGPU->querySequences.size() / 2, TotalQuerySequencesAnalysed, numOfQuerySequences, sequences->DuplicateQuerySequencesCount, DeviceID, hardware->TypeName[DeviceID], multiNodePlatform->Node_Current_Index, startTimeAnalyse, percentageFreeMem, startTimeAnalyse, hardware->BlockSize_AutoIncrease_AllDevicesStabilized);
						else
							display->ShowProgress(argsForGPU->querySequences.size() / 2, TotalQuerySequencesAnalysed, numOfQuerySequences, sequences->DuplicateQuerySequencesCount, DeviceID, hardware->TypeName[DeviceID], multiNodePlatform->Node_Current_Index, startTimeAnalyse, percentageFreeMem, startTimeAnalyse);
					}
				}
				catch (exception &ex) {
					// Whoops.. close your eyes and move along!
				}
				begin_time_total = clock();
				begin_time_OverAll = clock();

			}


			// Just give the CPU some rest..
			multiThreading->SleepGPU();

		}


	}


	// Set GPU's to active, so CPU can finish his work as it free to utilize CPU power

	// Wait until all threads are really finished running
	int previousRunningThreads = 0;
	while (multiThreading->runningThreadsAnalysis > 0 || multiThreading->runningLogResults > 0)
	{

		if (multiThreading->runningThreadsAnalysis > 0)
		{
			multiThreading->TerminateFinishedThreads(true);

			if (previousRunningThreads != multiThreading->runningThreadsAnalysis)
			{
				multiThreading->SetGPUActive_AllStates(true);
				multiThreading->TerminateFinishedThreads(false);
				previousRunningThreads = multiThreading->runningThreadsAnalysis;
			}
		}
		// Just give the CPU some rest..
		multiThreading->SleepGPU();
	}

	multiThreading->TerminateFinishedThreads(true);
	stopClearTrashcan = true;

	// Show that we are ready
	int percentageFreeMem = Analyser::GetMemFreePercentage();

	display->ShowProgress(0, numOfQuerySequences, numOfQuerySequences, 0, -1, "-", multiNodePlatform->Node_Current_Index, timeStartProgram, percentageFreeMem);
	display->ShowEndBlock();
}


Analyser::Analyser(LogToScreen* lrts, Sequences* s, MultiThreading* m, LogManager* lmHS, LogManager* lmHP, LogManager* lmB, LogManager* lmR, Display* d, Hardware* h, MultiNodePlatform* mnp, SignalHandler* sh, Configuration *c)
{

	logResultsToScreen = lrts;
	sequences = s;
	multiThreading = m;
	logManagerHighSensitivity = lmHS;
	logManagerHighPrecision = lmHP;
	logManagerBalanced = lmB;
	logManagerRaw = lmR;
	display = d;
	hardware = h;
	multiNodePlatform = mnp;
	signalHandler = sh;
	configuration = c;
}

Analyser::~Analyser()
{

}
