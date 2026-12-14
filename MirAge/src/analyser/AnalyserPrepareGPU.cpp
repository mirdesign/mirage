#include "Analyser.h"
#include "AnalyserGlobals.h"
#include <numeric>
#include <iomanip>
#include<thread>

// Sort data based on Reference ID and Position
// When threads are less than 2 or data length is less than number of threads, do normal sort
// Otherwise, split data in half and sort each half in a separate thread, then merge the sorted halves
void mtSort_FoundRefID_Pos_Pairs(pair<SEQ_ID_t, Enum::Position>  *data, size_t len, int nbThreads)
{
	if (nbThreads < 2 || len <= nbThreads) {
		// Single thread sort
		sort(data, (&(data[len])), [&](pair<SEQ_ID_t, Enum::Position> i, pair<SEQ_ID_t, Enum::Position> j) {
			if (i.first < j.first) return true;
			if (i.first > j.first) return false;


			if (i.second.Reference != j.second.Reference)
				return i.second.Reference < j.second.Reference;

			return i.second.Query < j.second.Query;
		});
	}
	else {
		// Multi-threaded sort
		std::future<void> b = std::async(std::launch::async, mtSort_FoundRefID_Pos_Pairs, data, len / 2, nbThreads / 2);

		mtSort_FoundRefID_Pos_Pairs(&data[len / 2], len - len / 2, nbThreads / 2);
		b.wait();

		std::inplace_merge(data, &data[len / 2], &data[len], [&](pair<SEQ_ID_t, Enum::Position> i, pair<SEQ_ID_t, Enum::Position> j) {
			if (i.first < j.first) return true;
			if (i.first > j.first) return false;


			if (i.second.Reference != j.second.Reference)
				return i.second.Reference < j.second.Reference;

			return i.second.Query < j.second.Query;

		});
	}
}

// Resize combiHitsPositions
void vector_Resize_combiHitsPositions(vector<vector <Enum::Position>>* toResize, size_t size)
{
	toResize->resize(size);
}

// Load hashmap data from disk into memory (Normal memory mode)
void LoadHashlistFromDisk(size_t iFileID, vector<pair<HASH_STREAMPOS, BufferHashmapToReadFromFile*>>* elems, MultiThreading* multiThreading, byte** buffer_total, byte** buffer_total_start)
{
	char* LocalIFStreamBuffer;
	size_t LocalIFStreamBufferSize = 4096;
	ifstream* ptrvIFStream = new ifstream();

	LocalIFStreamBuffer = new char[LocalIFStreamBufferSize];

	Sequences::OpenFile(ptrvIFStream, &Hashmap::HashmapFileLocations[iFileID], LocalIFStreamBuffer, LocalIFStreamBufferSize);


	size_t buffer_total_size = 0;
	for (auto& el : *elems)
	{
		buffer_total_size += el.second->BufferSize;
	}
	*buffer_total = new byte[buffer_total_size];
	*buffer_total_start = *buffer_total;



	for (auto& el : *elems)
	{
		ptrvIFStream->seekg(el.first);
		ptrvIFStream->read((char*)*buffer_total, el.second->BufferSize);
		*buffer_total += el.second->BufferSize;
	}

	*buffer_total = *buffer_total_start;


	ptrvIFStream->close();
	delete ptrvIFStream;
	delete[] LocalIFStreamBuffer;
}

// Main function to prepare data for GPU analysis
void* Analyser::TPrepareGPUAnalysis(void* args)
{
	PrepareGPU_Arguments* argsForGPU = (PrepareGPU_Arguments*)args;
	Analysis_Arguments* gpuReturnData = argsForGPU->AnalysisArguments;


	size_t numOfReferences = argsForGPU->sequences->referenceHeaders.size();
	size_t highestNumberOfUniqueValues = 0;


	double debug_preparingReadFromDisk = 0;
	double debug_ReadFromDisk = 0;
	double debug_MatchLookUp = 0;
	double debug_Sort = 0;
	double debug_BuildCombi = 0;
	double debug_PreCalc = 0;
	double debug_RemainHeadTail = 0;

	const bool useFutures(true);
	const bool measureDebugTimings(true);

	// Check if we are on a GPU device
	if (argsForGPU->hardware->Type[argsForGPU->DeviceID] == Hardware::HardwareTypes::GPU)
		argsForGPU->multiThreading->SetGPUActive(true, argsForGPU->hardware->DeviceID[argsForGPU->DeviceID]);

#ifdef show_timings
	float mDebugTime;
	clock_t begin_prepare_time_against = clock();
#endif


	auto begin = high_resolution_clock::now();


	size_t AppendToCombiPosition_OrderNumber = 0;
	size_t AppendToCombiPosition_CurrentCnt = 0;

	size_t numOfCombi_Highest = 0;
	vector<pair<pair<SEQ_ID_t, Enum::Position>*, pair<SEQ_ID_t, Enum::Position>*>> combiPosition;





	size_t startTimeThreads = clock();
	size_t QueryIDs_Size = argsForGPU->QueryIDs.size();

	// Todo: Whatever reason, always a mem error. Due to firstd malloc in this thread? Join wrong? Something else?

	std::unique_ptr<std::vector<std::pair<SEQ_ID_t, Enum::Position>>> FoundRefID_Pos_Pairs = std::make_unique<std::vector<std::pair<SEQ_ID_t, Enum::Position>>>();

	FoundRefID_Pos_Pairs->reserve(combiPosition_Size_Highest);


	size_t hashmapHighestSteppingSize = (argsForGPU->ConsiderThreshold / 2);
	size_t ptrSteppingQuery = argsForGPU->ConsiderThreshold / 2;
	size_t hashSize = argsForGPU->ConsiderThreshold - ptrSteppingQuery + 1;




		/**************
		*
		* Find hashes per query position
		*
		***************/
	hashmap_streams* ptrreferenceHashMap_Lazy;



	size_t presize_mhsp = 0;

	for (SEQ_ID_t indexQID = 0; indexQID < QueryIDs_Size; indexQID++)
	{
		// Get Query information
		SEQ_ID_t qID = argsForGPU->QueryIDs[indexQID];
		vector<char>* ptrQuerySeq = &(*argsForGPU->sequences->inputSequences)[qID];

		presize_mhsp += ptrQuerySeq->size() / ptrSteppingQuery;
	}

	////MatchedHashStreamPos[0].set_empty_key(0);



	for (size_t i = 1; i < Hashmap::HashmapFileLocations.size(); i++)
	{
		(*argsForGPU->MatchedHashStreamPos)[i]->reserve(presize_mhsp);
	}

	vector<vector<vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>>> loadedStreamIterators;
	loadedStreamIterators.reserve(QueryIDs_Size);

	// For each query
	for (SEQ_ID_t indexQID = 0; indexQID < QueryIDs_Size; indexQID++)
	{

		// Get Query information
		SEQ_ID_t qID = argsForGPU->QueryIDs[indexQID];
		vector<char>* ptrQuerySeq = &(*argsForGPU->sequences->inputSequences)[qID];
		SEQ_POS_t iStop = ptrQuerySeq->size();

		// Make sure we don't overshoot with the threshold
		if (argsForGPU->ConsiderThreshold < iStop)
			iStop -= argsForGPU->ConsiderThreshold;


		loadedStreamIterators.emplace_back();
		vector<vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>>* ptrLSI_Q = &loadedStreamIterators.back();
		ptrLSI_Q->reserve(Hashmap::HashmapFileLocations.size());

		const size_t numPositions = (iStop / ptrSteppingQuery) + 1;

		vector<HASH_t> queryHashes;
		queryHashes.reserve(numPositions);
		for (SEQ_POS_t currentCharPosition_InQuery = 0; currentCharPosition_InQuery < iStop; currentCharPosition_InQuery += ptrSteppingQuery)
			queryHashes.emplace_back(Hashmap::CreateHash24(reinterpret_cast<unsigned char*>(&(*ptrQuerySeq)[currentCharPosition_InQuery]), hashSize));



		// For each hashmap file, quickly find references to send to GPU
		for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
		{

			HASH_t* ptrQuerySeq_Hash = &queryHashes[0];
			ptrreferenceHashMap_Lazy = (*Hashmap::referenceHashMap_Lazy)[iFileID];

			hashmap_streams::const_iterator ptrLG_End = ptrreferenceHashMap_Lazy->end();
			hashmap_MatchedHashStreamPos* ptrTestHashStreamPos = (*argsForGPU->MatchedHashStreamPos)[iFileID];

			ptrLSI_Q->emplace_back();
			vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>* ptrLSI_QF = &ptrLSI_Q->back();
			ptrLSI_QF->reserve(numPositions);


			size_t currentPosIndex = 0;
			for (SEQ_POS_t currentCharPosition_InQuery = 0; currentCharPosition_InQuery < iStop; currentCharPosition_InQuery += ptrSteppingQuery)
			{

				hashmap_streams::const_iterator found = ptrreferenceHashMap_Lazy->find(*ptrQuerySeq_Hash);

				if (found != ptrLG_End)
				{
					BufferHashmapToReadFromFile* ptrBHTRFF = &(*ptrTestHashStreamPos)[found->second.StreamPos];
					ptrBHTRFF->BufferSize = found->second.BufferSize; // add the steampos to our list

					if (ptrBHTRFF != NULL)
						ptrLSI_QF->emplace_back(currentCharPosition_InQuery, ptrBHTRFF);
				}
				currentPosIndex++;
				ptrQuerySeq_Hash++;
			}
		}
	}


	if (measureDebugTimings)
	{
		debug_timing_1 = debug_timing_1 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin).count();
		begin = high_resolution_clock::now();
	}


	vector<byte*> buffer_total;
	vector<byte*> buffer_total_start;
	vector < vector<pair< HASH_STREAMPOS, BufferHashmapToReadFromFile*>>> vMatchedHashStreamPos;

	// Load required hashmap data from disk into memory
	if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode < Enum::Hashmap_MemoryUsageMode::High)
	{
		vector<future<void>> future_LoadHashlistFromDisk;

		buffer_total.resize(Hashmap::HashmapFileLocations.size()); // Make sure no reallocations occure since we provide a pointer from this vector to the async method
		buffer_total_start.resize(Hashmap::HashmapFileLocations.size()); // Make sure no reallocations occure since we provide a pointer from this vector to the async method

		vMatchedHashStreamPos.resize(Hashmap::HashmapFileLocations.size());

		for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
		{


			// Create loading list
			vector<pair< HASH_STREAMPOS, BufferHashmapToReadFromFile*>>* ptrVMHSP = &vMatchedHashStreamPos[iFileID];
			ptrVMHSP->reserve((*argsForGPU->MatchedHashStreamPos)[iFileID]->size());
			for (auto& e : *(*argsForGPU->MatchedHashStreamPos)[iFileID])
			{
				ptrVMHSP->emplace_back(e.first, &e.second);
			}

			sort(ptrVMHSP->begin(), ptrVMHSP->end(), [](const pair< HASH_STREAMPOS, BufferHashmapToReadFromFile*>& i, const  pair< HASH_STREAMPOS, BufferHashmapToReadFromFile*>& j) { return i.first < j.first; });

			if (useFutures)
				future_LoadHashlistFromDisk.emplace_back(std::async(launch::async, LoadHashlistFromDisk, iFileID, ptrVMHSP, argsForGPU->multiThreading, &buffer_total[iFileID], &buffer_total_start[iFileID]));
			else
				LoadHashlistFromDisk(iFileID, ptrVMHSP, argsForGPU->multiThreading, &buffer_total[iFileID], &buffer_total_start[iFileID]);

		}

		///////////////////////////////



		if (useFutures)
			Asynchronise::wait_for_futures(&future_LoadHashlistFromDisk);

	}


	if (measureDebugTimings)
	{
		debug_timing_2a = debug_timing_2a + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin).count();
		begin = high_resolution_clock::now();
	}


	// Now read the loaded hashmap data into memory structures
	for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
	{
		size_t raise_StartValue = (*Hashmap::MultipleHashmaps_SequenceOffset)[iFileID];
		size_t hashStreampOffset = Hashmap::Hashmap_First_PosData_HashStreamPos[iFileID];
		char* ptrhashStreampStartData = Hashmap::Hashmap_Position_Data[iFileID];

		if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode >= Enum::Hashmap_MemoryUsageMode::High)
		{
			// Load references with high memory mode

			hashmap_MatchedHashStreamPos* ptrTestHashStreamPos = (*argsForGPU->MatchedHashStreamPos)[iFileID];

			size_t count = 0;
			for (auto& el : *ptrTestHashStreamPos)
			{

				if (el.second.BufferSize == 0)
					continue;

				BYTE_CNT bytes_currentRef_PosOffset = 0;
				BYTE_CNT bytes_currentRefID = 0;
				BYTE_CNT bytes_currentRefPOS = 0;
				BYTE_CNT bytes_currentRef_NumSeconds = 0;
				BYTE_CNT bytes_PosNumberRepeation = 0;
				SEQ_ID_t refIDMin = 0;
				SEQ_ID_t refPOSMin = 0;
				size_t numIDs = 0; // Get number of reference ID's


				const HASH_STREAMPOS gotoHashStreamPos = el.first;
				const size_t HashStreamPos_BufferSize = el.second.BufferSize;


				char* buffer_all = (ptrhashStreampStartData + (el.first - hashStreampOffset));
				count++;

				memcpy(&bytes_currentRef_PosOffset, buffer_all, 1);
				memcpy(&bytes_currentRefID, buffer_all + 1, 1);
				memcpy(&bytes_currentRefPOS, buffer_all + 2, 1);
				memcpy(&bytes_currentRef_NumSeconds, buffer_all + 3, 1);
				buffer_all += 4;


				size_t bufferSize = 0;
				bufferSize += bytes_currentRef_PosOffset;
				bufferSize += bytes_currentRef_PosOffset;
				bufferSize += bytes_currentRef_NumSeconds;


				memcpy(&refIDMin, buffer_all, bytes_currentRef_PosOffset);
				memcpy(&refPOSMin, buffer_all + bytes_currentRef_PosOffset, bytes_currentRef_PosOffset);
				memcpy(&numIDs, buffer_all + bytes_currentRef_PosOffset + bytes_currentRef_PosOffset, bytes_currentRef_NumSeconds);
				buffer_all += bufferSize;


				el.second.NumIDs = numIDs;

				// Precalculate values
				size_t listOffset = el.second.vSeqIDs.size(); // If we have multiple hashmaps files, stack the ID's
				size_t numIDs_ListOffset = numIDs + listOffset;

				// Reserve new or extended memory space
				el.second.vSeqIDs.resize(numIDs_ListOffset, 0); // Since we can write ID's to the hashmap with less bits than sizeof(size_t), set all bits to 0 so we only set the bits to 1 which will be really read from file below (otherwise you might end up with bits to 1 at random places outside the bytes_currentRefID window)

				SEQ_ID_t raise = raise_StartValue; // Now we have the reference ID's, but if we have multiple hashmaps, we stack all reference in 1 list, so we need to add the offset per hashmap to the newly loaded reference ID's
				raise += refIDMin; // raise due to the memory compression method used in saving the hashmap database

				// Buffer file data
				bufferSize = bytes_currentRefID * numIDs;

				vector<SEQ_ID_t>* ptrVSIT = &el.second.vSeqIDs;
				SEQ_ID_t* sit = &(*ptrVSIT)[listOffset];

				for (size_t iRefID = 0; iRefID < numIDs; iRefID++)
				{
					memcpy(sit, buffer_all, bytes_currentRefID);
					buffer_all += bytes_currentRefID;
					sit++;
				}


				// Add raise, since we load all reference sequences in 1 big vector
				for (auto i = ptrVSIT->begin(); i != ptrVSIT->end(); ++i)
					(*i) += raise;

				// Buffer file data
				bufferSize = 0;
				bufferSize += 1;
				bufferSize += bytes_currentRefPOS;


				// Positions
				size_t numRepeations = 0;
				memcpy(&bytes_PosNumberRepeation, buffer_all, 1);
				memcpy(&numRepeations, buffer_all + 1, bytes_currentRefPOS);
				buffer_all += bufferSize;


				// Buffer file data
				bufferSize = 0;
				bufferSize += numRepeations * bytes_PosNumberRepeation;
				bufferSize += numRepeations * bytes_currentRefPOS;


				vector<SEQ_ID_t> vRepeations(numRepeations, 0);
				vector<SEQ_ID_t> offsetPositions(numRepeations, 0);
				SEQ_ID_t* ptrNumRep = &vRepeations.front();
				SEQ_ID_t* ptroffsetPositions = &offsetPositions.front();

				size_t cnt = 0;
				size_t totalNumbers = 0;

				// Read positions and number of repeations
				for (size_t iPos = 0; iPos < numRepeations; iPos++)
				{
					memcpy(ptrNumRep, buffer_all + cnt, bytes_PosNumberRepeation);
					buffer_all += bytes_PosNumberRepeation;
					memcpy(ptroffsetPositions, buffer_all + cnt, bytes_currentRefPOS);
					buffer_all += bytes_currentRefPOS;

					*ptroffsetPositions = *ptroffsetPositions + refPOSMin;
					totalNumbers += *ptrNumRep;

					ptrNumRep++;
					ptroffsetPositions++;
				}

				// Now fill positions based on number of repeations
				size_t cPos = 0;
				size_t offset = el.second.vPos.size();
				el.second.vPos.resize(el.second.vPos.size() + totalNumbers);

				ptrNumRep = &vRepeations.front();
				ptroffsetPositions = &offsetPositions.front();
				for (size_t iPos = 0; iPos < numRepeations; iPos++)
				{
					fill(el.second.vPos.begin() + cPos + offset, el.second.vPos.begin() + cPos + offset + *ptrNumRep, *ptroffsetPositions);
					cPos += *ptrNumRep;

					ptrNumRep++;
					ptroffsetPositions++;
				}

				buffer_all++;
			}

		}
		else
		{
			// Load references with normal memory mode

			vector<pair<HASH_STREAMPOS, BufferHashmapToReadFromFile*>>* ptrTestHashStreamPos = &vMatchedHashStreamPos[iFileID];

			for (auto& el : *ptrTestHashStreamPos)
			{

				if (el.second->BufferSize == 0)
					continue;

				BYTE_CNT bytes_currentRef_PosOffset = 0;
				BYTE_CNT bytes_currentRefID = 0;
				BYTE_CNT bytes_currentRefPOS = 0;
				BYTE_CNT bytes_currentRef_NumSeconds = 0;
				BYTE_CNT bytes_PosNumberRepeation = 0;
				SEQ_ID_t refIDMin = 0;
				SEQ_ID_t refPOSMin = 0;
				size_t numIDs = 0; // Get number of reference ID's


				const HASH_STREAMPOS gotoHashStreamPos = el.first;
				const size_t HashStreamPos_BufferSize = el.second->BufferSize;




				byte* buffer_all = buffer_total[iFileID];
				buffer_total[iFileID] += el.second->BufferSize;

				memcpy(&bytes_currentRef_PosOffset, buffer_all, 1);
				memcpy(&bytes_currentRefID, buffer_all + 1, 1);
				memcpy(&bytes_currentRefPOS, buffer_all + 2, 1);
				memcpy(&bytes_currentRef_NumSeconds, buffer_all + 3, 1);
				buffer_all += 4;


				size_t bufferSize = 0;
				bufferSize += bytes_currentRef_PosOffset;
				bufferSize += bytes_currentRef_PosOffset;
				bufferSize += bytes_currentRef_NumSeconds;


				memcpy(&refIDMin, buffer_all, bytes_currentRef_PosOffset);
				memcpy(&refPOSMin, buffer_all + bytes_currentRef_PosOffset, bytes_currentRef_PosOffset);
				memcpy(&numIDs, buffer_all + bytes_currentRef_PosOffset + bytes_currentRef_PosOffset, bytes_currentRef_NumSeconds);
				buffer_all += bufferSize;



				el.second->NumIDs = numIDs;


				// Precalculate values
				size_t listOffset = el.second->vSeqIDs.size(); // If we have multiple hashmaps files, stack the ID's
				size_t numIDs_ListOffset = numIDs + listOffset;

				// Reserve new or extended memory space
				el.second->vSeqIDs.resize(numIDs_ListOffset, 0); // Since we can write ID's to the hashmap with less bits than sizeof(size_t), set all bits to 0 so we only set the bits to 1 which will be really read from file below (otherwise you might end up with bits to 1 at random places outside the bytes_currentRefID window)

				SEQ_ID_t raise = raise_StartValue; // Now we have the reference ID's, but if we have multiple hashmaps, we stack all reference in 1 list, so we need to add the offset per hashmap to the newly loaded reference ID's
				raise += refIDMin; // raise due to the memory compression method used in saving the hashmap database

				// Buffer file data
				bufferSize = bytes_currentRefID * numIDs;

				vector<SEQ_ID_t>* ptrVSIT = &el.second->vSeqIDs;
				SEQ_ID_t* sit = &(*ptrVSIT)[listOffset];

				for (size_t iRefID = 0; iRefID < numIDs; iRefID++)
				{
					memcpy(sit, buffer_all, bytes_currentRefID);
					buffer_all += bytes_currentRefID;
					sit++;
				}



				// Add raise, since we load all reference sequences in 1 big vector
				for (auto i = ptrVSIT->begin(); i != ptrVSIT->end(); ++i)
					(*i) += raise;

				// Buffer file data
				bufferSize = 0;
				bufferSize += 1;
				bufferSize += bytes_currentRefPOS;



				// Positions
				size_t numRepeations = 0;
				memcpy(&bytes_PosNumberRepeation, buffer_all, 1);
				memcpy(&numRepeations, buffer_all + 1, bytes_currentRefPOS);
				buffer_all += bufferSize;



				// Buffer file data
				bufferSize = 0;
				bufferSize += numRepeations * bytes_PosNumberRepeation;
				bufferSize += numRepeations * bytes_currentRefPOS;


				vector<SEQ_ID_t> vRepeations(numRepeations, 0);
				vector<SEQ_ID_t> offsetPositions(numRepeations, 0);
				SEQ_ID_t* ptrNumRep = &vRepeations.front();
				SEQ_ID_t* ptroffsetPositions = &offsetPositions.front();

				size_t cnt = 0;
				size_t totalNumbers = 0;

				// Read positions and number of repeations
				for (size_t iPos = 0; iPos < numRepeations; iPos++)
				{
					memcpy(ptrNumRep, buffer_all + cnt, bytes_PosNumberRepeation);
					buffer_all += bytes_PosNumberRepeation;
					memcpy(ptroffsetPositions, buffer_all + cnt, bytes_currentRefPOS);
					buffer_all += bytes_currentRefPOS;

					*ptroffsetPositions = *ptroffsetPositions + refPOSMin;
					totalNumbers += *ptrNumRep;

					ptrNumRep++;
					ptroffsetPositions++;
				}

				// Now fill positions based on number of repeations
				size_t cPos = 0;
				size_t offset = el.second->vPos.size();
				el.second->vPos.resize(el.second->vPos.size() + totalNumbers);

				ptrNumRep = &vRepeations.front();
				ptroffsetPositions = &offsetPositions.front();
				for (size_t iPos = 0; iPos < numRepeations; iPos++)
				{
					fill(el.second->vPos.begin() + cPos + offset, el.second->vPos.begin() + cPos + offset + *ptrNumRep, *ptroffsetPositions);
					cPos += *ptrNumRep;

					ptrNumRep++;
					ptroffsetPositions++;
				}
			}
		}


	}

	if (measureDebugTimings)
	{
		debug_timing_2 = debug_timing_2 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin).count();
		begin = high_resolution_clock::now();
	}


	size_t occureBufferSize = 1; // When more memory is required due to a higher referenceID, this will be managed in the re-initialisation
	int* occure = new int[occureBufferSize];
	int* occure_start = occure;
	int* occureMax = new int[occureBufferSize];
	int* occureMax_Start = occureMax;
	int* occure_LastPos = new int[occureBufferSize];

	SEQ_ID_t* qID = &argsForGPU->QueryIDs[0];

	size_t sizeOf_RefIDAboveHighestSuccesive = 1;
	bool* ptrRefIDAboveHighestSuccesive = new bool[sizeOf_RefIDAboveHighestSuccesive];
	bool* ptrRefIDAboveHighestSuccesive_start = ptrRefIDAboveHighestSuccesive;


	if (measureDebugTimings)
	{
		debug_timing_10 = debug_timing_10 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin).count();
		begin = high_resolution_clock::now();
	}

	//	For each query, find matching references
	for (SEQ_ID_t indexQID = 0; indexQID < QueryIDs_Size; indexQID++)
	{
		auto begin_time = high_resolution_clock::now();


		size_t cnt = 0;
		vector<char>* ptrQuerySeq = &(*argsForGPU->sequences->inputSequences)[*qID];


		/**************
		*
		* Find hash based similarities
		*
		***************/
		size_t newRelativeReferenceID = 1;
		size_t currentAnalysisArgumentID = (argsForGPU->NumQIDs_PerThread * argsForGPU->ThreadResultID) + indexQID;

		gpuReturnData->querySequences[currentAnalysisArgumentID] = ptrQuerySeq;
		gpuReturnData->queryIDs[currentAnalysisArgumentID] = *qID;
		qID++;

		vector<SEQ_ID_t>* refHitsIDs = &gpuReturnData->matchedReferencesPerQuery[currentAnalysisArgumentID];
		vector<vector <Enum::Position>>* combiHitsPositions = &gpuReturnData->matchedReferencesPerQuery_CombiPositions[currentAnalysisArgumentID];
		vector<vector <Enum::Position>>* combiHitsPositions_LastPositionInRange = &gpuReturnData->matchedReferencesPerQuery_CombiPositions_LastPositionInRange[currentAnalysisArgumentID];

		vector<SEQ_ID_t> FoundRefIDs;
		vector<Enum::Position> FoundPositions;

		// Reuse vector
		FoundRefID_Pos_Pairs->clear();
		FoundRefID_Pos_Pairs->reserve(combiPosition_Size_Highest); // reserve after clear, since clear does not guaranteed keep the capacity


		// Make sure we don't overshoot with the threshold
		SEQ_POS_t iStop = ptrQuerySeq->size();
		if (argsForGPU->ConsiderThreshold < iStop)
			iStop -= argsForGPU->ConsiderThreshold;


		vector<vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>>* ptrLSI_Q = &loadedStreamIterators[indexQID];


		if (measureDebugTimings)
		{
			debug_timing_11 = debug_timing_11 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin).count();
			begin = high_resolution_clock::now();
		}


		/**************
		*
		* Search per hashmap file
		*
		***************/
		for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
		{


			size_t highestSuccesive = 0;
			SEQ_ID_t highestRefID = 0;
			SEQ_ID_t lowestRefID = argsForGPU->sequences->referenceSequences.size();



			vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>* ptrLSI_QF = &(*ptrLSI_Q)[iFileID];

			/**************
			*
			* Get all reference sequences per query position and find the highest reference ID
			*
			***************/
			// Do not continue if we haven't found anything to work with
			if (ptrLSI_QF->size() == 0)
				continue;

			pair<SEQ_POS_t, BufferHashmapToReadFromFile*>* ptrLSI_QF_Pair = &(*ptrLSI_QF)[0];
			for (size_t i = 0; i < ptrLSI_QF->size(); i++)

			{
				vector<SEQ_ID_t>* ptrVSeqIDs = &(ptrLSI_QF_Pair->second->vSeqIDs);
				if (ptrVSeqIDs->size() > 0)
				{
					const auto minmax_result = std::minmax_element(ptrVSeqIDs->begin(), ptrVSeqIDs->end());
					lowestRefID = std::min<SEQ_ID_t>(lowestRefID, *(minmax_result.first));
					highestRefID = max(highestRefID, *(minmax_result.second));
				}
				ptrLSI_QF_Pair++;
			}


			if (lowestRefID > highestRefID)
				continue;

			const SEQ_ID_t lowest_highest_RefID_Diff = highestRefID - lowestRefID;

			// Prepare occure buffer
			InitialiseOccureBuffer(lowest_highest_RefID_Diff, occureBufferSize, occure_start, occure, occureMax_Start, occureMax, occure_LastPos);


			/**************
			*
			* Find number of succesive occurence per reference
			*
			***************/
			int currentPos = 0;
			size_t numItems_Prev;
			size_t numSeqIDs_Total = 0;
			for (size_t i = 0; i < ptrLSI_QF->size(); i++)
			{
				const vector<SEQ_ID_t>* ptrFRIDCF_PP = &((*ptrLSI_QF)[i].second->vSeqIDs);
				size_t numItems = ptrFRIDCF_PP->size();
				numSeqIDs_Total += numItems;
				if (i == 0)
				{
					// First, initialse all reference ID's to have occured 1
					for (size_t j = 0; j < numItems; j++)
					{
						SEQ_ID_t currentSeqID = (*ptrFRIDCF_PP)[j];
						currentSeqID -= lowestRefID;
						int* currentOccure_Last = occure_LastPos + currentSeqID;

						int* currentOccure = occure + currentSeqID;
						int* currentOccureMax = occureMax + currentSeqID;
						*currentOccure = 1;
						*currentOccureMax = 1;
						*currentOccure_Last = 0;
					}
				}
				else
				{
					// Then check for succesive occurence
					for (size_t j = 0; j < numItems; j++)
					{
						SEQ_ID_t currentSeqID = (*ptrFRIDCF_PP)[j];
						currentSeqID -= lowestRefID;
						int* currentOccure_Last = occure_LastPos + currentSeqID;

						if (*currentOccure_Last == i)
							continue;

						bool bFoundInPrev = *(currentOccure_Last) == (i - 1);
						int* currentOccure = occure + currentSeqID;
						int* currentOccureMax = occureMax + currentSeqID;

						if (bFoundInPrev)
						{
							(*currentOccure)++;
							*currentOccureMax = max(*currentOccureMax, *currentOccure);
							highestSuccesive = max(highestSuccesive, (size_t)*currentOccureMax);
						}
						else
						{
							(*currentOccure) = 1;
							*currentOccureMax = max(*currentOccureMax, *currentOccure);

						}

						*(currentOccure_Last) = i;

					}
				}
				numItems_Prev = numItems;
			}


			const size_t highestSuccesive_const = max((size_t)1, (highestSuccesive != 0 ? highestSuccesive - 1 : 0)); // So we take results with 1 difference in matrix calculation as well


			// Calculate extra required capacity
			occureMax = occureMax_Start;
			size_t FoundRefID_Pos_Pairs_requiredCapacity = FoundRefID_Pos_Pairs->size();
			pair<SEQ_POS_t, BufferHashmapToReadFromFile* >* lsi = &ptrLSI_QF->front();
			pair<SEQ_POS_t, BufferHashmapToReadFromFile*>* lsi_last = &ptrLSI_QF->back();

			if (numSeqIDs_Total > sizeOf_RefIDAboveHighestSuccesive)
			{
				sizeOf_RefIDAboveHighestSuccesive = numSeqIDs_Total;
				delete[]ptrRefIDAboveHighestSuccesive_start;
				ptrRefIDAboveHighestSuccesive = new bool[sizeOf_RefIDAboveHighestSuccesive];
				ptrRefIDAboveHighestSuccesive_start = ptrRefIDAboveHighestSuccesive;
			}



			ptrRefIDAboveHighestSuccesive = ptrRefIDAboveHighestSuccesive_start;
			memset(ptrRefIDAboveHighestSuccesive, false, ptrLSI_QF->size());
			occureMax = occureMax_Start;
			while (lsi <= lsi_last)
			{
				//Prepare lookup tables for next hash positions
				const SEQ_ID_t* referenceID = &(lsi->second->vSeqIDs[0]);
				const SEQ_ID_t* hashmapHitPos = &(lsi->second->vPos[0]);
				size_t vSeqIDs_Size = lsi->second->vSeqIDs.size();
				for (size_t k = 0; k < vSeqIDs_Size; k++)
				{
					const SEQ_ID_t refID = *referenceID;
					const SEQ_ID_t refID_occure = refID - lowestRefID;

					if ((*(occureMax + refID_occure) >= highestSuccesive_const))
					{
						*ptrRefIDAboveHighestSuccesive = true;
						FoundRefID_Pos_Pairs_requiredCapacity++;
					}

					referenceID++;
					hashmapHitPos++;
					ptrRefIDAboveHighestSuccesive++;
				}
				lsi++;
			}
			FoundRefID_Pos_Pairs->reserve(FoundRefID_Pos_Pairs_requiredCapacity);



			/**************
			*
			* Only keep the reference with positions with the highest succesive
			*
			***************/
			lsi = &ptrLSI_QF->front();
			lsi_last = &ptrLSI_QF->back();
			ptrRefIDAboveHighestSuccesive = ptrRefIDAboveHighestSuccesive_start;
			while (lsi <= lsi_last)
			{
				//Prepare lookup tables for next hash positions
				const SEQ_ID_t* referenceID = &(lsi->second->vSeqIDs[0]);
				const SEQ_ID_t* hashmapHitPos = &(lsi->second->vPos[0]);
				size_t vSeqIDs_Size = lsi->second->vSeqIDs.size();
				for (size_t k = 0; k < vSeqIDs_Size; k++)
				{

					if (*ptrRefIDAboveHighestSuccesive)
					{
						FoundRefID_Pos_Pairs->emplace_back(*referenceID, Enum::Position{ *hashmapHitPos, lsi->first });

					}
					referenceID++;
					hashmapHitPos++;
					ptrRefIDAboveHighestSuccesive++;
				}
				lsi++;
			}
		}

		if (measureDebugTimings)
		{
			debug_timing_3 = debug_timing_3 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin_time).count();
			begin_time = high_resolution_clock::now();
		}

		if (FoundRefID_Pos_Pairs->size() == 0)
			continue;


		//// Also check if we haven't found the previous direct neighbour hash, so we're not going to count a region of hashes multiple times


		int numThreads = min(argsForGPU->multiThreading->maxCPUThreads, 4);
		if (numThreads < 8)
			if (numThreads < 1)
				numThreads = 1;
			else if (numThreads < 3)
				numThreads = 2;
			else
				numThreads = 4;


		size_t FoundRefID_Pos_Pairs_size = FoundRefID_Pos_Pairs->size();
		mtSort_FoundRefID_Pos_Pairs(FoundRefID_Pos_Pairs->data(), FoundRefID_Pos_Pairs_size, 1);


		if (measureDebugTimings)
		{
			debug_timing_4 = debug_timing_4 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin_time).count();
			begin_time = high_resolution_clock::now();
		}
		size_t sizeFoundRefIDs = FoundRefID_Pos_Pairs->size();
		size_t numUniqueRefHitID = 0;


		// Get Number of unique FoundReferenceID
		if (sizeFoundRefIDs > 1)
		{
			pair<SEQ_ID_t, Enum::Position> * ptrFRID = (&FoundRefID_Pos_Pairs->front());
			pair<SEQ_ID_t, Enum::Position> * ptrFRID_End = (&FoundRefID_Pos_Pairs->back());
			SEQ_ID_t prevID = ptrFRID->first;
			ptrFRID++;
			while (ptrFRID <= ptrFRID_End)
			{
				if (ptrFRID->first != prevID)
				{
					prevID = ptrFRID->first;
					numUniqueRefHitID++;
				}
				ptrFRID++;
			}
		}
		numUniqueRefHitID++;


		// If we have all different reference ID's, we will never be able to find 2 succesive hashes, so there is no use to continue searching for those.
		// If no reference is found with 2 or more succesive hashes, they will all never reach the threshold (since hash is half of threshold)
		if (refHitsIDs->size() == numUniqueRefHitID)
			continue;


		if (measureDebugTimings)
		{
			debug_timing_5 = debug_timing_5 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin_time).count();
			begin_time = high_resolution_clock::now();
		}



		// We could place this above the filling of refHitsIDs, but that may result in ending the resize while we would like to continue
		future<void> future_vector_Resize_combiHitsPositions = std::async(launch::deferred, vector_Resize_combiHitsPositions, combiHitsPositions, numUniqueRefHitID);
		future<void> future_vector_Resize_combiHitsPositions_LastPositionInRange = std::async(launch::deferred, vector_Resize_combiHitsPositions, combiHitsPositions_LastPositionInRange, numUniqueRefHitID);
		future_vector_Resize_combiHitsPositions.wait_for(chrono::milliseconds(1));
		future_vector_Resize_combiHitsPositions_LastPositionInRange.wait_for(chrono::milliseconds(1));



		//
		// Transform found RefIDs and positions to sorted combiPositions
		//
		if (sizeFoundRefIDs > 0)
		{


			refHitsIDs->reserve(numUniqueRefHitID);
			numOfCombi_Highest = max(numOfCombi_Highest, numUniqueRefHitID);
			combiPosition.resize(numOfCombi_Highest);
			pair<pair<SEQ_ID_t, Enum::Position>*, pair<SEQ_ID_t, Enum::Position>*>* ptrCP = &combiPosition[0];


			pair<SEQ_ID_t, Enum::Position>* ptrFRID_POSSEQ = &(*FoundRefID_Pos_Pairs)[0];
			pair<SEQ_ID_t, Enum::Position>* firstPos = ptrFRID_POSSEQ;
			pair<SEQ_ID_t, Enum::Position>* lastPos = ptrFRID_POSSEQ;

			SEQ_ID_t prevRefID = ptrFRID_POSSEQ->first;
			refHitsIDs->emplace_back(ptrFRID_POSSEQ->first); // Store the reference ID
			for (size_t i = 0; i < sizeFoundRefIDs; i++)
			{
				if (ptrFRID_POSSEQ->first != prevRefID)
				{
					*ptrCP = { firstPos, lastPos + 1 };
					ptrCP++;
					firstPos = ptrFRID_POSSEQ;
					refHitsIDs->emplace_back(ptrFRID_POSSEQ->first); // Store the reference ID
				}
				lastPos = ptrFRID_POSSEQ;
				prevRefID = ptrFRID_POSSEQ->first;
				ptrFRID_POSSEQ++;
			}

			*ptrCP = { firstPos, lastPos + 1 };
		}




		if (measureDebugTimings)
		{
			debug_timing_6 = debug_timing_6 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin_time).count();
			begin_time = high_resolution_clock::now();
		}



		const bool bSuccesivePreCheck(true); // todo make this a mode in config (fast/high presicion)



		//
		// Get succesive hash counts
		//

		size_t highestSuccesiveHashFound = 0;
		vector<SEQ_ID_t> succesiveHashCounts;
		succesiveHashCounts.reserve(numUniqueRefHitID);
		vector<size_t> CombiTarget_Size_Required; // Keep track of required memory for later use
		CombiTarget_Size_Required.resize(numUniqueRefHitID, 0);
		size_t* ptrCombiTarget_Size_Required = &CombiTarget_Size_Required[0];

		pair< pair<SEQ_ID_t, Enum::Position>*, pair<SEQ_ID_t, Enum::Position>*>* ptrCombi = &((combiPosition)[0]);

		for (size_t relativeReferenceID = 0; relativeReferenceID < numUniqueRefHitID; relativeReferenceID++)
		{
			size_t numOfPositions = get<1>(*ptrCombi) - get<0>(*ptrCombi);

			pair<SEQ_ID_t, Enum::Position>* ptrPosition_CombiPosition_MinOne;
			pair<SEQ_ID_t, Enum::Position>* ptrPosition_CombiPosition;

			ptrPosition_CombiPosition = get<0>(*ptrCombi);
			ptrPosition_CombiPosition_MinOne = ptrPosition_CombiPosition;
			ptrPosition_CombiPosition++;

			size_t currentHighestSuccesiveHashFound = 0;
			size_t currentSuccesiveHashFound = 1;
			for (size_t iNumRef = 1; iNumRef < numOfPositions; iNumRef++)
			{
				Enum::Position* posPrev = &ptrPosition_CombiPosition_MinOne->second;
				Enum::Position* posCur = &ptrPosition_CombiPosition->second;


				if ((posPrev->Reference != posCur->Reference - hashmapHighestSteppingSize
					|| posPrev->Query != posCur->Query - hashmapHighestSteppingSize
					)
					)
				{

					currentHighestSuccesiveHashFound = max(currentSuccesiveHashFound, currentHighestSuccesiveHashFound);
					currentSuccesiveHashFound = 0;
					(*ptrCombiTarget_Size_Required)++;
				}

				currentSuccesiveHashFound++;
				ptrPosition_CombiPosition_MinOne++;
				ptrPosition_CombiPosition++;
			}

			(*ptrCombiTarget_Size_Required)++;

			// Also add the last position
			currentHighestSuccesiveHashFound = max(currentSuccesiveHashFound, currentHighestSuccesiveHashFound);
			succesiveHashCounts.emplace_back(currentHighestSuccesiveHashFound); // Keep track of the succesive hash sizes, so we don't starting to build combiTargets when not required

			// Track all high
			highestSuccesiveHashFound = max(currentHighestSuccesiveHashFound, highestSuccesiveHashFound);

			// Goto next
			ptrCombi++;
			ptrCombiTarget_Size_Required++;

		}


		future_vector_Resize_combiHitsPositions.wait();
		future_vector_Resize_combiHitsPositions_LastPositionInRange.wait();

		// If no reference is found with 2 or more succesive hashes, they will all never reach the threshold (since hash is half of threshold)
		if (highestSuccesiveHashFound < 2)
			continue;

		if (measureDebugTimings)
		{
			debug_timing_7 = debug_timing_7 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin_time).count();

			begin_time = high_resolution_clock::now();
		}


		ptrCombi = &((combiPosition)[0]);
		vector<Enum::Position>* ptrCombiTarget_LastPositionInRange = &(*combiHitsPositions_LastPositionInRange)[0];
		vector<Enum::Position>* ptrCombiTarget = &(*combiHitsPositions)[0];

		SEQ_ID_t* ptrSHC = &succesiveHashCounts[0];
		ptrCombiTarget_Size_Required = &CombiTarget_Size_Required[0];

		const bool bSpeedmodeIsUltraFast = Analyser::SpeedMode == Enum::Analysis_Modes::UltraFast;
		for (size_t relativeReferenceID = 0; relativeReferenceID < numUniqueRefHitID; relativeReferenceID++)
		{
			// Since higher succesive parts of equal sequences will result in much higher scores, discard all low succesive parts based only on the found hashes.
			// This is a little less accurate since more succesive parts in 1 reference migh result in a higher score compared to a reference with just 1 large succesive part.
			// But this is a tradeoff between less memory usage + less analysis/preperation time (less sequences to load from disk and less scores to calculate) and high accuracy when comparing everything

			bool skipCurrent(false);
			if (bSuccesivePreCheck)
				if (*ptrSHC < highestSuccesiveHashFound)
					skipCurrent = true;

			//// If reference has no 2 or more succesive hashes, it will never reach the threshold (since hash is half of threshold)
			if (!skipCurrent && *ptrSHC < 2)
				skipCurrent = true;

			if (!skipCurrent)
			{
				size_t numOfPositions = get<1>(*ptrCombi) - get<0>(*ptrCombi);

				// Order
				pair<SEQ_ID_t, Enum::Position>* ptrPosition_CombiPosition_MinOne;
				pair<SEQ_ID_t, Enum::Position>* ptrPosition_CombiPosition;

				ptrCombiTarget_LastPositionInRange->reserve(*ptrCombiTarget_Size_Required);
				ptrCombiTarget->reserve(*ptrCombiTarget_Size_Required);


				// Now add combitargets
				ptrPosition_CombiPosition = get<0>(*ptrCombi);
				ptrPosition_CombiPosition_MinOne = ptrPosition_CombiPosition;
				ptrCombiTarget->emplace_back(ptrPosition_CombiPosition->second.Reference, ptrPosition_CombiPosition->second.Query);
				ptrPosition_CombiPosition++;



				for (size_t iNumRef = 1; iNumRef < numOfPositions; iNumRef++)
				{
					Enum::Position* posPrev = &ptrPosition_CombiPosition_MinOne->second;
					Enum::Position* posCur = &ptrPosition_CombiPosition->second;


					if (posPrev->Reference != posCur->Reference - hashmapHighestSteppingSize
						|| posPrev->Query != posCur->Query - hashmapHighestSteppingSize)
					{
						ptrCombiTarget->emplace_back(posCur->Reference, posCur->Query);

						ptrCombiTarget_LastPositionInRange->emplace_back(posPrev->Reference, posPrev->Query);
						ptrCombiTarget_LastPositionInRange->back().Query += hashmapHighestSteppingSize;
						ptrCombiTarget_LastPositionInRange->back().Reference += hashmapHighestSteppingSize;

					}
					ptrPosition_CombiPosition_MinOne++;
					ptrPosition_CombiPosition++;
				}

				// Also add the last position
				ptrCombiTarget_LastPositionInRange->emplace_back(ptrPosition_CombiPosition_MinOne->second.Reference, ptrPosition_CombiPosition_MinOne->second.Query);
				ptrCombiTarget_LastPositionInRange->back().Query += hashmapHighestSteppingSize;
				ptrCombiTarget_LastPositionInRange->back().Reference += hashmapHighestSteppingSize;
			}

			ptrCombiTarget++;
			ptrCombiTarget_LastPositionInRange++;
			ptrCombi++;
			ptrSHC++;
			ptrCombiTarget_Size_Required++;
		}

		if (measureDebugTimings)
		{
			debug_timing_8 = debug_timing_8 + duration<double, std::ratio<1, 1>>(high_resolution_clock::now() - begin_time).count();
			begin_time = high_resolution_clock::now();
		}

		succesiveHashCounts.clear();
	}
	delete[] ptrRefIDAboveHighestSuccesive_start;




	argsForGPU->multiThreading->mutexGPUPrepare.lock();
	argsForGPU->multiThreading->mutMainMultithreads.lock();

	if (argsForGPU->hardware->Type[argsForGPU->DeviceID] == Hardware::HardwareTypes::GPU)
		argsForGPU->multiThreading->SetGPUActive(false, argsForGPU->hardware->DeviceID[argsForGPU->DeviceID]);

	(argsForGPU->AnalysisArguments->runningThreadsGPUPreAnalysis)--;
	argsForGPU->multiThreading->threadsFinished.push_back(argsForGPU->ThreadID);
	argsForGPU->multiThreading->mutMainMultithreads.unlock();
	argsForGPU->multiThreading->mutexGPUPrepare.unlock();


	// Do not wait, since we have a static amount of worker jobs processing these threads

	//// Wait until all are ready, so we do not waste CPU time by deallocating memory, do at the last moment possible

	// Clean up
	delete[] occure_start;
	delete[] occureMax_Start;
	delete[] occure_LastPos;


	for (auto e : loadedStreamIterators)
		for (auto a : e)
			for (auto d : a)
				delete d.second->bufferPosition;

	vector<vector<vector<pair<SEQ_POS_t, BufferHashmapToReadFromFile*>>>>().swap(loadedStreamIterators);

	// Store in trashcan for later cleanup
	if (UseTrashCan)//&& Hashmap::Hashmap_Load_Reference_Memory_UsageMode != Enum::Hashmap_MemoryUsageMode::High)
	{
		if (combiPosition.size() > 0)
		{
			mTrashCan.lock();

			trashcan.push_back(move(combiPosition));

			mTrashCan.unlock();
		}
	}





	// IS now deleted in the worker thread


	return NULL;

}
// Initialise occure buffer
void Analyser::InitialiseOccureBuffer(SEQ_ID_t highestRefID, size_t &occureBufferSize, int * &occure_start, int * &occure, int * &occureMax_Start, int * &occureMax, int * &occure_LastPos)
{
	size_t requiredBufferSize = highestRefID + 1;
	if (requiredBufferSize > occureBufferSize)
	{
		occureBufferSize = requiredBufferSize;
		delete[]  occure_start;
		occure = new int[occureBufferSize];
		occure_start = occure;

		delete[]  occureMax_Start;
		occureMax = new int[occureBufferSize];
		occureMax_Start = occureMax;

		delete[]  occure_LastPos;
		occure_LastPos = new int[occureBufferSize];
	}
	else
	{
		occure = occure_start;
		occureMax = occureMax_Start;
	}
	memset(occure, 0, requiredBufferSize * sizeof(int));
	memset(occureMax, 0, requiredBufferSize * sizeof(int));
	memset(occure_LastPos, -1, requiredBufferSize * sizeof(int));
}

