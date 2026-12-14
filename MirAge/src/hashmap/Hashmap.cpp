#include "Hashmap.h"
#include "HashmapGlobals.h"
#include <random>


mutex Hashmap::mAllowNextThreadFor_BuildHashmap;
bool Hashmap::bAllowNextThreadFor_BuildHashmap = true;
int32_t *Hashmap::ConsiderThreshold = nullptr;
vector<vector<BufferHashmapToReadFromFile>> Hashmap::Hashmap_Position_Data_Decompressed;
vector<char*> Hashmap::Hashmap_Position_Data;
vector<SEQ_ID_t>* Hashmap::MultipleHashmaps_SequenceOffset = new vector<SEQ_ID_t>();
vector<HASH_STREAMPOS>  Hashmap::referenceSequences_First_HashStreamPos;
vector<HASH_STREAMPOS>  Hashmap::Hashmap_First_PosData_HashStreamPos;
vector<hashmap_streams*>* Hashmap::referenceHashMap_Lazy = new vector<hashmap_streams*>();
vector<hashmap_streams*> Hashmap::referenceHashMap_Lazy_Buffer_Used_For_Current_Analysis;
vector<Hashmap::HashmapSettings>* Hashmap::MultipleHashmaps_Settings = new vector<Hashmap::HashmapSettings>();
hashmap_positions* Hashmap::referenceHashMapPaired = new hashmap_positions();
unordered_map<HASH_t, vector<SEQ_ID_t>>* Hashmap::referenceHashMap = new unordered_map<HASH_t, vector<SEQ_ID_t>>();
unordered_map<HASH_t, vector<SEQ_POS_t>>* Hashmap::referenceHashMapPositions = new unordered_map<HASH_t, vector<SEQ_POS_t>>();
unordered_map<HASH_t, size_t>* Hashmap::referenceHashMap_UsageCount = new unordered_map<HASH_t, size_t>();
vector<unordered_map<HASH_t, HASH_STREAMPOS>*>* Hashmap::referenceHashMapPositions_Lazy = new vector<unordered_map<HASH_t, HASH_STREAMPOS>*>();
vector<unordered_map<HASH_STREAMPOS, BufferHashmapToReadFromFile>> Hashmap::MatchedHashStreamPos_Cache = vector<unordered_map<HASH_STREAMPOS, BufferHashmapToReadFromFile>>();

MultiThreading *Hashmap::multiThreading = nullptr;


Enum::Hashmap_MemoryUsageMode Hashmap::Hashmap_Load_Reference_Memory_UsageMode = Enum::Hashmap_MemoryUsageMode::Low;
int Hashmap::Hashmap_Performance_Boost = 0;
int Hashmap::Hashmap_LazyLoading_Cache_FreeMemory_Percentage_Tidy = 0;
int Hashmap::Hashmap_LazyLoading_Cache_FreeMemory_Percentage_Threshold = 0;
bool Hashmap::Use_Experimental_LazyLoading = true;
bool Hashmap::UseCacheForLazyHashmap = true;
bool Hashmap::Hashmap_Load_Hashmap_From_File_After_Build = true; // Set to true, since we now build hashes in vector and then save them to MHM files. So there is no local hashmap build during initial building
int Hashmap::Hashmap_Save_Hashmap_During_Build_Below_Free_Memory = 0;
int Hashmap::Hashmap_Load_Hashmap_Percentage = 0;
bool Hashmap::Hashmap_Load_Hashmap_Skip_On_Failure = true;

int32_t Hashmap::LoadedBytes = 8;
size_t Hashmap::loaded_TotalNumberOfReferences = 0;

SEQ_AMOUNT_t Hashmap::TBuildHashMapAnalysedSequences = 0;
vector<string> Hashmap::HashmapFileLocations = {};
vector<ifstream*> Hashmap::HashmapFileLocations_IFStream = {};
vector<size_t> Hashmap::LazyLoadingCacheCounter = {};
vector<future<void>> _future_Fill_refHashMap_Lazy;

mutex m;


vector<Hashmap::HashPosID>* vHashBuildByThreads = new vector<Hashmap::HashPosID>();
vector<Hashmap::HashPosIDGroup>* vHashmap = new vector<Hashmap::HashPosIDGroup>();

// Hashmap trashcan
vector<future<void>> fClearHashmapThrashCan;
vector<hashmap_positions*> fToClearHashmapThrashCan;
mutex mClearHashmapThrashCan_AddToVector;
mutex mClearHashmapThrashCan;

// For calculating hashes
bool Auto_BuildHashmapTable_Timer_Busy(false);
size_t Auto_BuildHashmapTable_Timer_Start;
size_t Auto_BuildHashmapTable_Timer_End;
mutex mCalculateNumberOfUniqueHashes;
size_t CalculateHashes_FinalHashmap_Offset = 0;
size_t CalculateHashes_FinalHashmap_Size = 0;
size_t CalculateHashes_NumThreadsContributedTo_FinalHashmap_Size = 0;
bool CalculateHashes_ReadyToFillFinalHashmap = false;



/*
Architecture of the hashmap file:

..
11 HASH 1
12 StreampPos to Num of RefID's 1 (48)
13 HASH 2
14 StreampPos to Num of RefID's 2 (53)
.. Num of TaxIDs
.. TaxID 1
.. TaxID 2
.. TaxID 3
15 HASH_STREAMPOS to end of TOC Sequences (19)
16 HASH_STREAMPOS to sequence 1 (23)
17 HASH_STREAMPOS to sequence 2 (29)
18 HASH_STREAMPOS to sequence 3 (34)
19 HASH_STREAMPOS to end of TOC Headers (23)
20 HASH_STREAMPOS to header 1 (39)
21 HASH_STREAMPOS to header 2 (42)
22 HASH_STREAMPOS to header 3 (45)
23 Sequence 1 # Chars
24 Sequence 1 Char 1
25 Sequence 1 Char 2
26 Sequence 1 Char 3
27 Sequence 1 Char 4
28 Sequence 1 Char 5
29 Sequence 2 # Chars
30 Sequence 2 Char 1
31 Sequence 2 Char 2
32 Sequence 2 Char 3
33 Sequence 2 Char 4
34 Sequence 3 # Chars
35 Sequence 3 Char 1
36 Sequence 3 Char 2
37 Sequence 3 Char 3
38 Header 1 # Chars
39 Header 1 Char 1
40 Header 1 Char 2
41 Header 1 Char 3
42 Header 1 # Chars
43 Header 2 Char 1
44 Header 2 Char 2
45 Header 3 # Chars
46 Header 3 Char 1
47 Header 3 Char 2
48 Num of RefID's 1 (2)   <--------------------- spOffsetPrediction pointing to this position
49 RefID
50 POS
51 RefID
52 POS
53 Num of RefID's 2 (2)
54 RefID
55 POS
56 RefID
57 POS

*/


#ifdef _WIN32
#include "Windows.h" // MultiByteToWideChar
///
/// Convert String to wString
///
std::wstring Hashmap::s2ws(const std::string& s)
{
	int len;
	int slength = (int)s.length() + 1;
	len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, 0, 0);
	wchar_t* buf = new wchar_t[len];
	MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, buf, len);
	std::wstring r(buf);
	delete[] buf;
	return r;
}

///
/// Streambuffer used to read input files
///
struct Hashmap::membuf : std::streambuf
{
	membuf(char const* const buf, std::size_t const size)
	{
		char* const p = const_cast<char*>(buf);
		this->setg(p, p, p + size);
	}
};

///
/// IStream used to read input files
///
struct Hashmap::imemstream : virtual membuf, std::istream
{
	imemstream(char const* const buf, std::size_t const size)
		: membuf(buf, size),
		std::istream(static_cast<std::streambuf*>(this))
	{ }
};
#endif




///
/// Clean current and create new hashmap table
void Hashmap::ResetHashmapTable()
{
	// Clean
	vector<Hashmap::HashPosIDGroup>().swap(*vHashmap);
	Hashmap::referenceHashMapPaired->clear();
	Hashmap::referenceHashMapPaired->rehash(0);
	delete Hashmap::referenceHashMapPaired;

	// Create new
	Hashmap::referenceHashMapPaired = new hashmap_positions();
}


///
/// Multithread sort hashPosID list
///
void mtSort_HashPosID(Hashmap::HashPosID  *data, size_t len, int numThreads)
{
	if (numThreads < 2 || len <= numThreads) {
		sort(data, (&(data[len])), [&](Hashmap::HashPosID i, Hashmap::HashPosID j) { return i.hash < j.hash; });
	}
	else {

		std::future<void> b = std::async(std::launch::async, mtSort_HashPosID, data, len / 2, numThreads / 2);
		std::future<void> a = std::async(std::launch::async, mtSort_HashPosID, &data[len / 2], len - len / 2, numThreads / 2);

		a.wait();
		b.wait();

		std::inplace_merge(data, &data[len / 2], &data[len], [&](Hashmap::HashPosID i, Hashmap::HashPosID j) { return i.hash < j.hash; });
	}
}



///
/// Copy hashes from threads to one container
///
void Hashmap::ConvertHashesFromThreadToHashmap(size_t vHashBuildByThreads_size)
{
	// Now we have a vector full of struct HashPosID's, sort them
	mtSort_HashPosID(&vHashBuildByThreads->front(), vHashBuildByThreads_size, 4);


	if (vHashBuildByThreads_size > 0)
	{
		// Get number of unique items
		const size_t sizeLoop = vHashBuildByThreads_size;
		HASH_t currentHash = (*vHashBuildByThreads)[0].hash;
		size_t numUnique = 1;
		Hashmap::HashPosID* ptrHPID = &(*vHashBuildByThreads)[1];

		for (size_t i = 1; i < sizeLoop; i++)
		{
			if (ptrHPID->hash != currentHash)
			{
				numUnique++;
				currentHash = ptrHPID->hash;
			}
			ptrHPID++;
		}


		// Insert first
		vHashmap->resize(numUnique);
		size_t vHPIDG_Cnt = 0;

		// Get reference to first
		ptrHPID = &(*vHashBuildByThreads)[0];
		currentHash = ptrHPID->hash;
		ptrHPID++;
		HashPosIDGroup* cHashPosIDGroup = &((*vHashmap)[vHPIDG_Cnt++]);
		const size_t sizeMinusOne = sizeLoop - 1;

		size_t firstIndexOfRange = 0;

		// Loop hashes and group them together with all the positions
		for (size_t i = 1; i <= sizeLoop; i++)
		{
			// Are we at the end of a group or total list?
			if (i == sizeLoop || ptrHPID->hash != currentHash)
			{
				// Get number of positions
				size_t numInsert = i - firstIndexOfRange;

				// Save hash and related positions
				cHashPosIDGroup->hash = currentHash;
				cHashPosIDGroup->PosIDs.reserve(numInsert);

				// Loop the positions
				Hashmap::HashPosID* ptrHPID_Copy = &(*vHashBuildByThreads)[firstIndexOfRange];
				for (size_t j = firstIndexOfRange; j < i; j++)
				{
					cHashPosIDGroup->PosIDs.emplace_back(move(ptrHPID_Copy->PosIDs));
					ptrHPID_Copy++;
				}

				// Are we done?
				if (i == sizeLoop)
					break;

				// Go to next container
				firstIndexOfRange = i;
				currentHash = ptrHPID->hash;
				cHashPosIDGroup = &(*vHashmap)[vHPIDG_Cnt++];
			}
			ptrHPID++;
		}

	}

	// Clean up
	vHashBuildByThreads->clear();
	vHashBuildByThreads->shrink_to_fit();
	vector<Hashmap::HashPosID>().swap(*vHashBuildByThreads);
}



///
/// Build hashmap table
///
vector<string> Hashmap::BuildHashmapTable(char* SourceFileLocation, size_t ReferenceID_Offset)
{
	// Do we have an output path set?
	if (Output_Path == "")
	{
		display->logWarningMessage << "No output path provided during hashmap build." << endl;
		display->FlushWarning(true);
	}

	// Initialise
	vector<string> retVal;
	size_t startTime = time(NULL);
	int32_t cReferenceCnt = 0;
	int refStepping = 2; //todo: was 100
	maxThreadsHashmap = 50;


	display->DisplayTitle("Building hash table v" + to_string(hashmapVersion) + ((Create_Hashmap_ProportionPercentage < 100) ? " (" + to_string(Create_Hashmap_ProportionPercentage) + "%)" : "") + ":", false);


	///
	/// Auto thread size
	///
	int threadPercentageIncrease = 110;
	Auto_BuildHashmapTable_Timer_Start = 0;
	Auto_BuildHashmapTable_Timer_End = 0;
	size_t previousThreadTimeElapsed = 0;
	bool presaveHashmapOccured(false);
	bool autoIncreaseThreadSize(false);
	bool autoIncreaseThreadSizeSet(false);

	int previousProgressLength = -1;
	int MemoryMinimumRequiredForBuildingHashmap = 60;

	size_t numReferenceChars = 0;
	for (int firstRefID = 0; firstRefID < sequences->referenceSequences.size(); firstRefID++)
		numReferenceChars += sequences->referenceSequences[firstRefID].size();

	size_t numHashesPerDatabaseFile = numReferenceChars;
	size_t numHashesPerDatabaseFile_Initial = numHashesPerDatabaseFile;


	size_t startTimeLoading = time(NULL);
	size_t infoTime = startTimeLoading - (Display::ProgressLoading_ShowEvery_Second + 1);
	size_t firstRefID_InCurrentHashMap = 0;
	size_t lastRefID_InCurrentHashMap = 0;

	TBuildHashMapAnalysedSequences = 0; // Reset counter if building hashmap is done multiple times (due to out of cache situations)

	size_t startTimeThreadsTotal = time(NULL);
	size_t startTimeThreads = time(NULL);


	HASH_t steppingQuery = (*ConsiderThreshold) / 2;
	const HASH_t hashSizeRef = *ConsiderThreshold - steppingQuery + 1;


	vector<HashPosID>().swap(*vHashBuildByThreads);
	vHashBuildByThreads->resize(numHashesPerDatabaseFile);



	size_t index_vHashBuildByThreads = 0;
	size_t maxBuildHashThreads = 0;


	for (int firstRefID = 0; firstRefID < sequences->referenceSequences.size(); firstRefID += refStepping)
	{

		while (!Hashmap::bAllowNextThreadFor_BuildHashmap
			)
			multiThreading->SleepWaitForCPUThreads();

		Hashmap::mAllowNextThreadFor_BuildHashmap.lock();
		Hashmap::bAllowNextThreadFor_BuildHashmap = false;
		Hashmap::mAllowNextThreadFor_BuildHashmap.unlock();

		// Do we have enough memory to work with?
		// If not, save and start a new hashmap
		size_t freeMem = Analyser::GetMemFreePercentage();

		// Determine the range
		int referenceCount = refStepping;
		if (firstRefID + referenceCount > sequences->referenceSequences.size())
			referenceCount = sequences->referenceSequences.size() - firstRefID;


		size_t numHashesPerDatabaseFile_InCurrentBuild = 0;
		for (int j = firstRefID; j < sequences->referenceSequences.size() && j < firstRefID + referenceCount; j++)
			numHashesPerDatabaseFile_InCurrentBuild += sequences->referenceSequences[j].size();

	
		if (index_vHashBuildByThreads + numHashesPerDatabaseFile_InCurrentBuild > numHashesPerDatabaseFile)
		{


			while (multiThreading->runningThreadsBuildHashMap > 0)
			{
				multiThreading->SleepWaitForCPUThreads();
				display->ShowLoadingProgress(TBuildHashMapAnalysedSequences, numHashesPerDatabaseFile_Initial, &previousProgressLength, startTimeLoading, &infoTime);
			}


			if (!Save_Hashmap_Database)
			{
				display->logWarningMessage << "Unable to start a new thread to build hashmap!" << endl;
				display->logWarningMessage << "Out of memory." << endl;
				display->logWarningMessage << "Program will stop." << endl;
				display->FlushWarning(true);
			}

			// Save current hashmap and start building a new one

			size_t timeConvert = time(NULL);
			ConvertHashesFromThreadToHashmap(TBuildHashMapAnalysedSequences);
			TBuildHashMapAnalysedSequences = 0;


			size_t startTimeLoading = time(NULL);
			string hashmapPath = SaveHashmapTableV3(Output_Path, SourceFileLocation, firstRefID_InCurrentHashMap, lastRefID_InCurrentHashMap);

			retVal.push_back(hashmapPath);

			SaveHashMapOutput_Prefix++;
			// reset hashmap
			ResetHashmapTable();
			firstRefID_InCurrentHashMap = firstRefID;
			presaveHashmapOccured = true;
			multiThreading->TerminateFinishedThreads(true);


			vHashBuildByThreads->clear();
			vHashBuildByThreads->shrink_to_fit();
			vHashBuildByThreads->resize(numHashesPerDatabaseFile);
			index_vHashBuildByThreads = 0;

		}




		// Remember the last ID
		lastRefID_InCurrentHashMap = firstRefID + referenceCount;

		display->ShowLoadingProgress(TBuildHashMapAnalysedSequences, numHashesPerDatabaseFile_Initial, &previousProgressLength, startTimeLoading, &infoTime);

		multiThreading->TerminateFinishedThreads(true);

		while (multiThreading->runningThreadsAnalysing >= maxThreadsHashmap)
		{
			display->ShowLoadingProgress(TBuildHashMapAnalysedSequences, numHashesPerDatabaseFile_Initial, &previousProgressLength, startTimeLoading, &infoTime);
			multiThreading->SleepWaitForCPUThreads();
		}


		multiThreading->mutHashMap.lock();
		multiThreading->runningThreadsAnalysing++;
		multiThreading->runningThreadsBuildHashMap++;
		multiThreading->mutHashMap.unlock();


		vector<vector<char>> buildForReferences(sequences->referenceSequences.begin() + firstRefID, sequences->referenceSequences.begin() + firstRefID + referenceCount);

		BuildHashmapTableArgs* argsForPrepareGPU = new BuildHashmapTableArgs();
		argsForPrepareGPU->thisAnalysesUsedForTiming = !autoIncreaseThreadSizeSet;
		autoIncreaseThreadSizeSet = true;


		argsForPrepareGPU->files = files;
		argsForPrepareGPU->ptrReference = buildForReferences;
		argsForPrepareGPU->FirstReferenceID = firstRefID + ReferenceID_Offset;
		argsForPrepareGPU->threadID = (double)multiThreading->activeThreads.size();
		argsForPrepareGPU->tmpBuildFolder = Output_Path;
		argsForPrepareGPU->Create_Hashmap_ProportionPercentage = Create_Hashmap_ProportionPercentage;
		argsForPrepareGPU->Index_vHashBuildByThreads = index_vHashBuildByThreads;
		buildForReferences.clear();
		buildForReferences.shrink_to_fit();

		startTimeThreads = time(NULL);




#ifdef __linux__
		pthread_t pthreadID;
#else
		thread* t;
#endif

		bool threadStarted(false);
		int threadRetryCount = 0;
		int errorCode = 0;

		while (!threadStarted)
		{

			bool startSuccess(false);
			bool ErrorCodeAgain(false);
#ifdef __linux__

			int threadStartResult = pthread_create(&pthreadID, NULL, TBuildHashmapForReference, argsForPrepareGPU);
			startSuccess = threadStartResult == 0;
			ErrorCodeAgain = threadStartResult == EAGAIN;
			errorCode = threadStartResult;
#else


			try
			{
				t = new thread(TBuildHashmapForReference, argsForPrepareGPU);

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
				multiThreading->activeThreads.push_back(pthreadID);
#else
				this->multiThreading->activeThreads.push_back(t);
#endif

			}
			else if (threadRetryCount < MultiThreading::THREAD_MAX_RETRY_COUNT && ErrorCodeAgain)
			{
				threadRetryCount++;
				std::this_thread::sleep_for(MultiThreading::THREAD_START_FAILED_WAIT_SLEEP); // Just give the CPU some rest..
			}
			else
			{
				display->logWarningMessage << "Unable to start a new thread to build hashmap!" << endl;
				display->logWarningMessage << "Does your machine have enough resources left?" << endl;
				display->logWarningMessage << "Try to set Hardware_BlockSize_AutoIncrease_Enabled=0 for your CPU in your configuration or lower the Hardware_maxCPUThreads setting until you don't get this error." << endl;
				display->logWarningMessage << "Error phase: Build hashmap" << endl;
				display->logWarningMessage << "Thread ID: " << argsForPrepareGPU->FirstReferenceID << endl;
				display->logWarningMessage << "Running threads: " << multiThreading->runningThreadsBuildHashMap << endl;
				display->logWarningMessage << "Program will stop." << endl;
				display->FlushWarning(true);
			}
		}





		// Get number of chars to be used for index in vHashBuildByThreads
		for (int i = firstRefID; i < firstRefID + referenceCount; i++)
		{
			SEQ_POS_t iStop = sequences->referenceSequences[i].size();
			if (hashSizeRef < iStop)
				iStop -= hashSizeRef;
			index_vHashBuildByThreads += iStop;
		}

	}




	// Wait until all threads are really finished running
	int previousRunningThreads = 0;
	while (multiThreading->runningThreadsBuildHashMap > 0)
	{
		display->ShowLoadingProgress(TBuildHashMapAnalysedSequences, numHashesPerDatabaseFile_Initial, &previousProgressLength, startTimeLoading, &infoTime);

		if (previousRunningThreads != multiThreading->runningThreadsBuildHashMap)
		{
			multiThreading->TerminateFinishedThreads(true);
			previousRunningThreads = multiThreading->runningThreadsBuildHashMap;
		}
		// Just give the CPU some rest..
		multiThreading->SleepWaitForCPUThreads();
	}

	size_t timeConvert = time(NULL);
	ConvertHashesFromThreadToHashmap(index_vHashBuildByThreads);






	display->EraseChars(previousProgressLength);
	display->DisplayValue("Done", true);


	multiThreading->TerminateFinishedThreads(true);





	if (!(multiNodePlatform->divideSequenceReadBetweenNodes && multiNodePlatform->Node_Total > 1))
		if (Save_Hashmap_Database)
		{
			string hashmapPath = SaveHashmapTableV3(Output_Path, SourceFileLocation, firstRefID_InCurrentHashMap, lastRefID_InCurrentHashMap);
			retVal.push_back(hashmapPath);
		}

	return retVal;

}


string Hashmap::GetHashmapFileName(char* HashmapFileLocation, size_t prefixID)
{
	string retVal = "hashmap_";
	retVal += files->GetFileNameFromPath(string(HashmapFileLocation));

	if (prefixID > 0)
		retVal += to_string(prefixID);
	retVal += ".mhm";
	return retVal;
}






#include<numeric>







template<typename T>
inline void freeMem(T& memObject)
{
	T emptyObject;
	swap(memObject, emptyObject);
}

#include<set> // for set operations 


void* Hashmap::TBuildHashmapForReference(void* args)
{






	HASH_t steppingRef = 1;
	HASH_t steppingQuery = (*ConsiderThreshold) / 2;
	const HASH_t hashSizeRef = *ConsiderThreshold - steppingQuery + 1;

	BuildHashmapTableArgs* argsBuildHashMap = (BuildHashmapTableArgs*)args;
	vector<vector<char>>* references = &argsBuildHashMap->ptrReference;
	SEQ_POS_t FirstReferenceID = argsBuildHashMap->FirstReferenceID;
	double threadID = argsBuildHashMap->threadID;




	// Use random generator for building smaller hashmap databases

	HASH_t refCount = 0;


	string ignoreString = string(hashSizeRef, 'N');

	//
	//

	HASH_t eNNN = CreateHash24(reinterpret_cast<unsigned char*>(&ignoreString[0]), hashSizeRef);

	//// todo: remove this




	size_t bufSeqPosID_CurrentIndex = 0;

	vector<Hashmap::HashPosID> bufSeqPosID;
	size_t reserveSize = 0;
	for (SEQ_ID_t iRefID = 0; iRefID < (*references).size(); iRefID++)
	{

		SEQ_POS_t iStop = (*references)[iRefID].size();
		if (hashSizeRef < iStop)
			iStop -= hashSizeRef;
		reserveSize += iStop;

	}
	bufSeqPosID.resize(reserveSize);


	// Building hashmap: Inside new thread.. ready allocating memory, allow next new thread to start (or save when out of mem)..
	Hashmap::mAllowNextThreadFor_BuildHashmap.lock();
	Hashmap::bAllowNextThreadFor_BuildHashmap = true;
	Hashmap::mAllowNextThreadFor_BuildHashmap.unlock();


	vector<char>* currentReference = &references->front();
	size_t numRef = references->size();
	for (SEQ_ID_t iRefID = 0; iRefID < numRef; iRefID++)
	{
		SEQ_POS_t iStop = currentReference->size();
		if (hashSizeRef < iStop)
			iStop -= hashSizeRef;

		size_t currentRefID = FirstReferenceID + refCount;

		char* ptr_inRef = currentReference->data();
		for (SEQ_POS_t i = 0; i < iStop; i += steppingRef)
		{

			Hashmap::HashPosID* cHashPosID = &bufSeqPosID[bufSeqPosID_CurrentIndex++];
			cHashPosID->hash = CreateHash24(reinterpret_cast<unsigned char*>(ptr_inRef), hashSizeRef);



			if (cHashPosID->hash == eNNN)
			{
				bufSeqPosID_CurrentIndex--;
				continue;
			}

			cHashPosID->PosIDs.ID = currentRefID;
			cHashPosID->PosIDs.Pos = i;
			ptr_inRef++;
		}


		refCount++;
		currentReference++;

	}



	multiThreading->mutHashMapEndResult.lock();

	move(bufSeqPosID.begin(), bufSeqPosID.begin() + bufSeqPosID_CurrentIndex, vHashBuildByThreads->begin() + TBuildHashMapAnalysedSequences);


	multiThreading->mutMainMultithreads.lock();
	TBuildHashMapAnalysedSequences += bufSeqPosID_CurrentIndex;
	multiThreading->mutMainMultithreads.unlock(); // used for FinishThreads method



	multiThreading->mutHashMapEndResult.unlock();



	// Keep track of elapsed time fur current thread, used for auto increase thread size during build of hashmap
	if (argsBuildHashMap->thisAnalysesUsedForTiming)
	{
		Auto_BuildHashmapTable_Timer_End = time(NULL);
	}


	multiThreading->mutMainMultithreads.lock();
	multiThreading->mutHashMap.lock();

	argsBuildHashMap->ptrReference.clear();
	argsBuildHashMap->ptrReference.shrink_to_fit();
	delete argsBuildHashMap;
	bufSeqPosID.clear();
	bufSeqPosID.shrink_to_fit();

	multiThreading->runningThreadsAnalysing--;
	multiThreading->threadsFinished.push_back(threadID);
	multiThreading->runningThreadsBuildHashMap--;


	// Mem todo-perform-memcheck
	// Clean up





	multiThreading->mutHashMap.unlock();
	multiThreading->mutMainMultithreads.unlock(); // used for FinishThreads method




	return NULL;
}




bool Hashmap::IsReferenceHashMapDatabase(char* Path)
{


	string fileExtention = Files::TryGetFileExtention(Path);
	return fileExtention == ".mhm";

}



HASH_t Hashmap::GetLoadedThreshold()
{
	return loaded_Threshold;
}


int Hashmap::GetHashmapID(size_t referenceID)
{
	SEQ_ID_t* ptrSeqIDt = &(*Hashmap::MultipleHashmaps_SequenceOffset)[0];
	SEQ_ID_t* ptrSeqIDt_next = ptrSeqIDt;
	size_t ms_size_min_one = Hashmap::MultipleHashmaps_SequenceOffset->size() - 1;

	if (ms_size_min_one > 0)
		ptrSeqIDt_next++;
	for (int i = 0; i < ms_size_min_one; i++)
	{
		if (referenceID >= *ptrSeqIDt && referenceID < *ptrSeqIDt_next)
			return i;
		ptrSeqIDt++;
		ptrSeqIDt_next++;
	}

	return ms_size_min_one;

}




//https://gist.github.com/gregkrsak/9046561
uint8_t Hashmap::pearsonLookupTable[256] = {
  98, 6, 85, 150, 36, 23, 112, 164, 135, 207, 169, 5, 26, 64, 165, 219,
  61, 20, 68, 89, 130, 63, 52, 102, 24, 229, 132, 245, 80, 216, 195, 115,
  90, 168, 156, 203, 177, 120, 2, 190, 188, 7, 100, 185, 174, 243, 162, 10,
  237, 18, 253, 225, 8, 208, 172, 244, 255, 126, 101, 79, 145, 235, 228, 121,
  123, 251, 67, 250, 161, 0, 107, 97, 241, 111, 181, 82, 249, 33, 69, 55,
  59, 153, 29, 9, 213, 167, 84, 93, 30, 46, 94, 75, 151, 114, 73, 222,
  197, 96, 210, 45, 16, 227, 248, 202, 51, 152, 252, 125, 81, 206, 215, 186,
  39, 158, 178, 187, 131, 136, 1, 49, 50, 17, 141, 91, 47, 129, 60, 99,
  154, 35, 86, 171, 105, 34, 38, 200, 147, 58, 77, 118, 173, 246, 76, 254,
  133, 232, 196, 144, 98, 124, 53, 4, 108, 74, 223, 234, 134, 230, 157, 139,
  189, 205, 199, 128, 176, 19, 211, 236, 127, 192, 231, 70, 233, 88, 146, 44,
  183, 201, 22, 83, 13, 214, 116, 109, 159, 32, 95, 226, 140, 220, 57, 12,
  221, 31, 209, 182, 143, 92, 149, 184, 148, 62, 113, 65, 37, 27, 106, 166,
  3, 14, 204, 72, 21, 41, 56, 66, 28, 193, 40, 217, 25, 54, 179, 117,
  238, 87, 240, 155, 180, 170, 242, 212, 191, 163, 78, 218, 137, 194, 175, 110,
  43, 119, 224, 71, 122, 142, 42, 160, 104, 48, 247, 103, 15, 11, 138, 239
};





//https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
uint32_t Hashmap::CreateHash32(unsigned char* key, int len)
{
	unsigned char* p = key;

	// 32 bit
	unsigned int h = 2166136261;
	const unsigned int prime = 16777619;

	size_t i;
	for (i = 0; i < len; i++)
		h = (h * prime) ^ p[i];


	return h;
}


//http://www.isthe.com/chongo/tech/comp/fnv/
//To translate the hash to any other size (ie 24 bit, 56 bit, etc), right shift the top of the hash and xor with the bottom:
/* NOTE: non-standard use of a larger hash */
uint32_t Hashmap::CreateHash24(unsigned char* key, int len)
{
	const size_t mask = pow(2, HashBits) - (size_t)1;

	if (HashBits == 32)
	{
		return Hashmap::CreateHash32(key, len);;
	}
	else
	{
		// 28 bit


		// 24:


		// 16 bit:


		// Use const
		uint32_t hash = Hashmap::CreateHash32(key, len);
		return (((hash >> HashBits) ^ hash) & mask);
	}
}


//http://www.isthe.com/chongo/tech/comp/fnv/
//To translate the hash to any other size (ie 24 bit, 56 bit, etc), right shift the top of the hash and xor with the bottom:
/* NOTE: non-standard use of a larger hash */



Hashmap::Hashmap(Display *d, MultiThreading *mt, MultiNodePlatform *mnp, Sequences *s, int32_t *ct, LogManager *lfm, Files *f, Configuration *c)
{
	display = d;
	multiThreading = mt;
	multiNodePlatform = mnp;
	sequences = s;
	ConsiderThreshold = ct;
	logFileManager = lfm;
	files = f;
	configuration = c;
}


mutex mBuildHashesForQuery;





