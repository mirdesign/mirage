// Archived code from MirAge/Analyser.cpp
//
// Not compiled and not part of any build (CPU, CUDA or OpenCL).
// The functions below were not called anywhere in the code and were moved here
// to keep the active sources readable. They are kept for reference.
//
// Every function lists where it came from: its file and lines in the last
// commit that still had it in place (9c82353), with a GitHub link to
// that exact version, and its declaration in the header file.
// To restore a function, copy it back and put its declaration back.

// ============================================================================
// void Analyser::ShowMemUsage()
// Linux only: it stood inside #ifdef __linux__ (in Analyser.cpp and Analyser.h).
// Origin: MirAge/Analyser.cpp, lines 77-111 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L77-L111
// Declaration: MirAge/Analyser.h, line 187
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.h#L187
//     static void ShowMemUsage();
// ============================================================================
void Analyser::ShowMemUsage() {


	struct sysinfo myinfo;
	unsigned long total_bytes;
	unsigned long free_bytes;
	unsigned long used_bytes;
	unsigned long shared_bytes;
	unsigned long bufferram_bytes;
	unsigned long totalhigh_bytes;
	unsigned long freehigh_bytes;

	sysinfo(&myinfo);

	total_bytes = myinfo.mem_unit * myinfo.totalram;
	free_bytes = myinfo.mem_unit * myinfo.freeram;
	used_bytes = total_bytes - free_bytes;
	shared_bytes = myinfo.mem_unit - myinfo.sharedram;
	bufferram_bytes = myinfo.mem_unit - myinfo.bufferram;
	totalhigh_bytes = myinfo.mem_unit - myinfo.totalhigh;
	freehigh_bytes = myinfo.mem_unit - myinfo.freehigh;




	printf("total usable main memory is %lu B, %lu MB, %lu GB\n", total_bytes, total_bytes / 1024 / 1024, total_bytes / 1024 / 1024 / 1024);
	printf("total free main memory is %lu B, %lu MB, %lu GB\n", free_bytes, free_bytes / 1024 / 1024, free_bytes / 1024 / 1024 / 1024);
	printf("total used main memory is %lu B, %lu MB, %lu GB\n", used_bytes, used_bytes / 1024 / 1024, used_bytes / 1024 / 1024 / 1024);
	printf("total sharedram main memory is %lu B, %lu MB, %lu GB\n", shared_bytes, shared_bytes / 1024 / 1024, shared_bytes / 1024 / 1024 / 1024);
	printf("total bufferram main memory is %lu B, %lu MB, %lu GB\n", bufferram_bytes, bufferram_bytes / 1024 / 1024, bufferram_bytes / 1024 / 1024 / 1024);
	printf("total totalhigh main memory is %lu B, %lu MB, %lu GB\n", totalhigh_bytes, totalhigh_bytes / 1024 / 1024, totalhigh_bytes / 1024 / 1024 / 1024);
	printf("total freehigh main memory is %lu B, %lu MB, %lu GB\n", freehigh_bytes, freehigh_bytes / 1024 / 1024, freehigh_bytes / 1024 / 1024 / 1024);


}

// ============================================================================
// void Analyser::AppendToCombiPosition(vector<vector<Enum::Position>>* combiPosition, size_t* cntAppendToCombiPosition, size_t OrderNumber, size_t iCP, SEQ_ID_t hashmapHitPos, SEQ_POS_t currentCharPosition_InQuery)
// Origin: MirAge/Analyser.cpp, lines 647-662 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L647-L662
// Declaration: MirAge/Analyser.h, line 213
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.h#L213
//     static void AppendToCombiPosition(vector<vector<Enum::Position>>* combiPosition, size_t* cntAppendToCombiPosition, size_t OrderNumber, size_t iCP, SEQ_ID_t hashmapHitPos, SEQ_POS_t currentCharPosition_InQuery);
// ============================================================================
void Analyser::AppendToCombiPosition(vector<vector<Enum::Position>>* combiPosition, size_t* cntAppendToCombiPosition, size_t OrderNumber, size_t iCP, SEQ_ID_t hashmapHitPos, SEQ_POS_t currentCharPosition_InQuery)
{

	MultiThreading m;
	while (true)
	{
		if (*cntAppendToCombiPosition == OrderNumber)
		{
			(*combiPosition)[iCP].emplace_back(hashmapHitPos, currentCharPosition_InQuery);
			*cntAppendToCombiPosition = (*cntAppendToCombiPosition) + 1;
			return;
		}

		m.SleepGPU();
	}
}

// ============================================================================
// bool compareCombiPosition(Enum::Position i, Enum::Position j)
// Origin: MirAge/Analyser.cpp, lines 927-934 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L927-L934
// ============================================================================
// Compare two Enum::Position objects
bool compareCombiPosition(Enum::Position i, Enum::Position j)
{
	if (i.Reference != j.Reference)
		return i.Reference < j.Reference;

	return i.Query < j.Query;
}

// ============================================================================
// void mtSort_Pos(Enum::Position *data, size_t len, int nbThreads)
// Origin: MirAge/Analyser.cpp, lines 978-1010 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L978-L1010
// ============================================================================
// Sort data based on Reference ID and Query ID
// When threads are less than 2 or data length is less than number of threads, do normal sort
// Otherwise, split data in half and sort each half in a separate thread, then merge the sorted halves
void mtSort_Pos(Enum::Position *data, size_t len, int nbThreads)
{
	if (nbThreads < 2 || len <= nbThreads) {
		// Single thread sort
		sort(data, (&(data[len])), [&](Enum::Position i, Enum::Position j) {
			if (i.Reference != j.Reference)
				return i.Reference < j.Reference;

			return i.Query < j.Query;
		});
	}
	else {
		// Multi-threaded sort

		std::future<void> b = std::async(std::launch::async, mtSort_Pos, data, len / 2, nbThreads / 2);

		mtSort_Pos(&data[len / 2], len - len / 2, nbThreads / 2);
		b.wait();

		std::inplace_merge(data, &data[len / 2], &data[len], [&](Enum::Position i, Enum::Position j) {


			if (i.Reference != j.Reference)
				return i.Reference < j.Reference;

			return i.Query < j.Query;

		});
	}
}

// ============================================================================
// void mtSort_seqID_VPos(pair<SEQ_ID_t, vector<Enum::Position>> *data, size_t len, int nbThreads)
// Origin: MirAge/Analyser.cpp, lines 1012-1034 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L1012-L1034
// ============================================================================
// Sort data based on SEQ_ID_t
// When threads are less than 2 or data length is less than number of threads, do normal sort
// Otherwise, split data in half and sort each half in a separate thread, then merge the sorted halves
void mtSort_seqID_VPos(pair<SEQ_ID_t, vector<Enum::Position>> *data, size_t len, int nbThreads)
{
	if (nbThreads < 2 || len <= nbThreads) {
		// Single thread sort
		sort(data, (&(data[len])), [&](pair<SEQ_ID_t, vector<Enum::Position>> i, pair<SEQ_ID_t, vector<Enum::Position>> j) {
			return i.first < j.first;
		});
	}
	else {
		// Multi-threaded sort
		std::future<void> b = std::async(std::launch::async, mtSort_seqID_VPos, data, len / 2, nbThreads / 2);

		mtSort_seqID_VPos(&data[len / 2], len - len / 2, nbThreads / 2);
		b.wait();

		std::inplace_merge(data, &data[len / 2], &data[len], [&](pair<SEQ_ID_t, vector<Enum::Position>> i, pair<SEQ_ID_t, vector<Enum::Position>> j) {
			return i.first < j.first;
		});
	}
}

// ============================================================================
// void mtSort_ByVector(SEQ_ID_t *data, size_t len, int nbThreads)
// Origin: MirAge/Analyser.cpp, lines 1073-1094 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L1073-L1094
// ============================================================================
// Sort data based on values in data array
// When threads are less than 2 or data length is less than number of threads, do normal sort
// Otherwise, split data in half and sort each half in a separate thread, then merge the sorted halves
void mtSort_ByVector(SEQ_ID_t *data, size_t len, int nbThreads)
{
	if (nbThreads < 2 || len <= nbThreads) 
	{
		// Single thread sort
		sort(data, (&(data[len])), [&](size_t i, size_t j) { return i < j; });
	}
	else 
	{
		// Multi-threaded sort
		std::future<void> b = std::async(std::launch::async, mtSort_ByVector, data, len / 2, nbThreads - 2);
		std::future<void> a = std::async(std::launch::async, mtSort_ByVector, &data[len / 2], len - len / 2, nbThreads - 2);

		a.wait();
		b.wait();

		std::inplace_merge(data, &data[len / 2], &data[len], [&](size_t i, size_t j) { return i < j; });
	}
}

// ============================================================================
// void transformFoundRef_To_FoundPositions(vector<pair<SEQ_ID_t, Enum::Position>>* in, vector<Enum::Position> * out)
// Origin: MirAge/Analyser.cpp, lines 1103-1107 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L1103-L1107
// ============================================================================
// Transform FoundRefID_Pos_Pairs to FoundRefIDs
void transformFoundRef_To_FoundPositions(vector<pair<SEQ_ID_t, Enum::Position>>* in, vector<Enum::Position> * out)
{
	std::transform(in->begin(), in->end(), std::back_inserter(*out), [](const std::pair<SEQ_ID_t, Enum::Position>& p) {return p.second; });
}

// ============================================================================
// void FoundRefID_Pos_Pairs_AddHighestOnly(const SEQ_ID_t* referenceID, const SEQ_ID_t* hashmapHitPos, size_t vSeqIDs_Size, unordered_set<SEQ_ID_t>* countSuccesivePerSeqID_Highest_Only, vector<pair<SEQ_ID_t, Enum::Position>>* FoundRefID_Pos_Pairs, SEQ_POS_t currentCharPosition_InQuery)
// Origin: MirAge/Analyser.cpp, lines 1112-1128 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L1112-L1128
// ============================================================================
void FoundRefID_Pos_Pairs_AddHighestOnly(const SEQ_ID_t* referenceID, const SEQ_ID_t* hashmapHitPos, size_t vSeqIDs_Size, unordered_set<SEQ_ID_t>* countSuccesivePerSeqID_Highest_Only, vector<pair<SEQ_ID_t, Enum::Position>>* FoundRefID_Pos_Pairs, SEQ_POS_t currentCharPosition_InQuery)
{
	for (size_t k = 0; k < vSeqIDs_Size; k++)
	{
		bool bAppendToPairs = countSuccesivePerSeqID_Highest_Only->find(*referenceID) != countSuccesivePerSeqID_Highest_Only->end();

		if (bAppendToPairs)
		{
			mFoundRefID_Pos_Pairs_AddHighestOnly.lock();
			FoundRefID_Pos_Pairs->emplace_back(*referenceID, Enum::Position{ (*hashmapHitPos), (currentCharPosition_InQuery) });
			mFoundRefID_Pos_Pairs_AddHighestOnly.unlock();

		}
		referenceID++;
		hashmapHitPos++;
	}
}

// ============================================================================
// void mt_mtSort_ByVector(vector<SEQ_ID_t>* FoundRefIDsCurrentFile_PerPos)
// Origin: MirAge/Analyser.cpp, lines 1130-1134 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L1130-L1134
// ============================================================================
// Sort FoundRefIDs based on values in the vector
void mt_mtSort_ByVector(vector<SEQ_ID_t>* FoundRefIDsCurrentFile_PerPos)
{
	mtSort_ByVector(&FoundRefIDsCurrentFile_PerPos->front(), FoundRefIDsCurrentFile_PerPos->size(), 4);
}

// ============================================================================
// void LoadHashlistFromDisk_HighMem(size_t iFileID, hashmap_MatchedHashStreamPos* elems, MultiThreading* multiThreading, vector<byte*>* buffer_total, byte** buffer_total_start)
// Origin: MirAge/Analyser.cpp, lines 1136-1154 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L1136-L1154
// ============================================================================
// Load hashmap data from disk into memory (high memory mode)
void LoadHashlistFromDisk_HighMem(size_t iFileID, hashmap_MatchedHashStreamPos* elems, MultiThreading* multiThreading, vector<byte*>* buffer_total, byte** buffer_total_start)
{
	size_t offset = Hashmap::Hashmap_First_PosData_HashStreamPos[iFileID];
	char* ptrStartData = Hashmap::Hashmap_Position_Data[iFileID];

	size_t buffer_total_size = 0;
	for (auto& el : *elems)
	{
		buffer_total_size += el.second.BufferSize;
	}
	buffer_total->reserve(elems->size());


	for (auto& el : *elems)
	{
		buffer_total->emplace_back((byte*)ptrStartData + (el.first - offset));
	}
}

// ============================================================================
// void Analyser::PreloadReferences_HeadTail(vector<SEQ_ID_t>* R, vector<Enum::LazyData>* lazyData, vector<size_t>* lazyDataSizes, vector<vector<Enum::Position>>* combiPosition, vector<vector<Enum::Position>>* combiPosition_Last, vector<vector<Enum::HeadTailSequence>>* dest, vector<HASH_STREAMPOS>* refStreamPos, size_t considerThreshold, vector<hashmap_HeadTailBuffer>* HashmapHeadTailBufferst, vector<vector<char>>* tempReferenceSequences)
// Origin: MirAge/Analyser.cpp, lines 2442-2513 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L2442-L2513
// Declaration: MirAge/Analyser.h, line 73
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.h#L73
//     static void PreloadReferences_HeadTail(vector<SEQ_ID_t>* R, vector<Enum::LazyData>* lazyData, vector<size_t>* lazyDataSizes, vector<vector<Enum::Position>>* combiPosition, vector<vector<Enum::Position>>* combiPosition_Last, vector<vector<Enum::HeadTailSequence>>* dest, vector<HASH_STREAMPOS>* refStreamPos, size_t considerThreshold, vector<hashmap_HeadTailBuffer>* HashmapHeadTailBuffers, vector<vector<char>>* tempReferenceSequences);
// ============================================================================
// Preload head-tail sequences from references
void Analyser::PreloadReferences_HeadTail(vector<SEQ_ID_t>* R, vector<Enum::LazyData>* lazyData, vector<size_t>* lazyDataSizes, vector<vector<Enum::Position>>* combiPosition, vector<vector<Enum::Position>>* combiPosition_Last, vector<vector<Enum::HeadTailSequence>>* dest, vector<HASH_STREAMPOS>* refStreamPos, size_t considerThreshold, vector<hashmap_HeadTailBuffer>* HashmapHeadTailBufferst, vector<vector<char>>* tempReferenceSequences)
{
	(*dest).resize(R->size());

	int prev_HashmapID = Hashmap::GetHashmapID((*R)[0]);
	Enum::LazyData* ptrLazyData = &(*lazyData)[prev_HashmapID];

	ifstream* s = new ifstream();
	s->rdbuf()->pubsetbuf(0, 0);
	OpenStream(s, &Hashmap::HashmapFileLocations[Hashmap::GetHashmapID((*R)[0])][0]);

	vector<Enum::HeadTailSequence>* ptrDest = &(*dest)[0];
	vector<Enum::Position>* ptrCombiPosition = &(*combiPosition)[0];
	vector<Enum::Position>* ptrCombiPosition_Last = &(*combiPosition_Last)[0];


	vector<hashmap_HeadTailBuffer*>* HashmapHeadTailBuffers = new vector<hashmap_HeadTailBuffer*>();
	HashmapHeadTailBuffers->reserve(Hashmap::HashmapFileLocations.size());

	// Initialise head-tail buffers for each hashmap file
	for (int i = 0; i < Hashmap::HashmapFileLocations.size(); i++)
	{
		hashmap_HeadTailBuffer* ghh = new hashmap_HeadTailBuffer();
		HashmapHeadTailBuffers->emplace_back(ghh);
	}
	hashmap_uniques_seq_IDs LoadedReferenceID;

	// Load head-tail sequences
	for (size_t i = 0; i < R->size(); i++)
	{
		int hashmapID = Hashmap::GetHashmapID((*R)[i]);

		if (hashmapID != prev_HashmapID)
		{
			Enum::LazyData* ptrLazyData = &(*lazyData)[hashmapID];

			s->close();
			OpenStream(s, &Hashmap::HashmapFileLocations[Hashmap::GetHashmapID((*R)[i])][0]);
			prev_HashmapID = hashmapID;
		}
		SEQ_ID_t rID = (*R)[i];
		size_t size_combiPosition = ptrCombiPosition->size();

		Enum::Position* ptrCombiPosition_Pos = &(*ptrCombiPosition)[0];
		Enum::Position* ptrCombiPosition_Last_Pos = &(*ptrCombiPosition_Last)[0];
		Enum::HeadTailSequence* ptrHTS = &(*ptrDest)[0];


		// Load head-tail sequences for each combiPosition
		for (size_t cID = 0; cID < size_combiPosition; cID++)
		{

			if ((*tempReferenceSequences)[rID].size() > 0) // check if cache is used
				Sequences::GetLazyContent_HeadTail(lazyDataSizes, rID, ptrCombiPosition_Pos, ptrCombiPosition_Last_Pos, ptrHTS, considerThreshold, &(*tempReferenceSequences)[rID]);
			else
				Sequences::GetLazyContent_HeadTail(lazyData, lazyDataSizes, rID, ptrCombiPosition_Pos, ptrCombiPosition_Last_Pos, ptrHTS, considerThreshold, s, refStreamPos, hashmapID, ((*HashmapHeadTailBuffers)[hashmapID]), ptrLazyData);
			ptrCombiPosition_Pos++;
			ptrCombiPosition_Last_Pos++;
			ptrHTS++;
		}


		ptrDest++;
		ptrCombiPosition++;
		ptrCombiPosition_Last++;
	}
	s->close();
	delete s;


}

// ============================================================================
// void TPreloadReferences_LoadFromDisk(Analyser::References_ToLoad* rtl_Current, Analyser::References_ToLoad* rtl_end)
// Origin: MirAge/Analyser.cpp, lines 2515-2545 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L2515-L2545
// ============================================================================
// Preload references from disk
void TPreloadReferences_LoadFromDisk(Analyser::References_ToLoad* rtl_Current, Analyser::References_ToLoad* rtl_end)
{


	ifstream* s = new ifstream();

	int prev_HashmapID = 0;
	OpenStream(s, &Hashmap::HashmapFileLocations[0][0]);

	// Load references
	while (rtl_Current <= rtl_end)
	{
		if (rtl_Current->dstSize == 0)
			continue;

		if (rtl_Current->Hashmap_ID != prev_HashmapID)
		{
			s->close();
			OpenStream(s, &Hashmap::HashmapFileLocations[rtl_Current->Hashmap_ID][0]);
			prev_HashmapID = rtl_Current->Hashmap_ID;
		}
		Sequences::GetLazyContent_HeadTail(s, &rtl_Current->HashStreamPosition, rtl_Current->dstReference, rtl_Current->dstSize);

		rtl_Current++;
	}

	s->close();
	delete s;

}

// ============================================================================
// void TPreloadReferences_LoadFromDisk_LocalBuffer_Memcpy(vector<Analyser::References_ToLoad*> shortList, HASH_STREAMPOS firstPosInShortList, char* readBuffer)
// Origin: MirAge/Analyser.cpp, lines 2547-2559 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Analyser.cpp#L2547-L2559
// ============================================================================
// Preload references from disk using local buffer and memcpy
void TPreloadReferences_LoadFromDisk_LocalBuffer_Memcpy(vector<Analyser::References_ToLoad*> shortList, HASH_STREAMPOS firstPosInShortList, char* readBuffer)
{
	Analyser::References_ToLoad** ptrShortList = &shortList[0];
	size_t ShortListSize = shortList.size();
	for (size_t i = 0; i < ShortListSize; i++)
	{
		memcpy((*ptrShortList)->dstReference, readBuffer + ((*ptrShortList)->HashStreamPosition - firstPosInShortList), (*ptrShortList)->dstSize);
		ptrShortList++;
	}

	delete[] readBuffer;
}
