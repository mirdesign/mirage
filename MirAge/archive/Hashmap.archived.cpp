// Archived code from MirAge/Hashmap.cpp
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
// bool Hashmap::LoadReferenceDataFromHashmapDB(ifstream* infile, vector<vector<char>>* dest, vector<SEQ_ID_t>* sizes, size_t numItems)
// Origin: MirAge/Hashmap.cpp, lines 585-618 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L585-L618
// Declaration: MirAge/Hashmap.h, line 167
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L167
//     bool LoadReferenceDataFromHashmapDB(ifstream* infile, vector<vector<char>>* dest, vector<SEQ_ID_t>* sizes, size_t numItems);
// ============================================================================
///
/// Load reference data from disk into new buffer
///
bool Hashmap::LoadReferenceDataFromHashmapDB(ifstream* infile, vector<vector<char>>* dest, vector<SEQ_ID_t>* sizes, size_t numItems)
{
	// Initialise
	size_t startTime = time(NULL);
	int previousProgressLength = -1;
	size_t startTimeLoading = time(NULL);
	size_t infoTime = time(NULL) - (Display::ProgressLoading_ShowEvery_Second + 1);

	// If multiple hashamp are loaded, append to the previous loaded
	size_t offset = dest->size();
	(*dest).reserve(dest->size() + numItems);

	// Loop reference data
	for (int32_t i = 0; i < numItems; i++)
	{
		display->ShowLoadingProgress(i, numItems, &previousProgressLength, startTimeLoading, &infoTime);
		std::vector<char> data;

		// Read out number of items
		int32_t numSubItems = (*sizes)[i + offset];

		// Read data from disk
		data.resize(numSubItems);
		infile->read(&data[0], numSubItems);
		(*dest).push_back(move(data));
	}

	display->EraseChars(previousProgressLength);

	return true;
}

// ============================================================================
// void ClearHashmapThrashCan()
// Origin: MirAge/Hashmap.cpp, lines 655-676 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L655-L676
// ============================================================================
///
/// Empty the hashmap trashcan
///
void ClearHashmapThrashCan()
{
	// Only 1 instance allowed
	if (!mClearHashmapThrashCan.try_lock())
		return;

	vector<hashmap_positions*> tmp_fToClearHashmapThrashCan;

	// Securely pull into local variable
	mClearHashmapThrashCan_AddToVector.lock();
	tmp_fToClearHashmapThrashCan.swap(fToClearHashmapThrashCan);
	mClearHashmapThrashCan_AddToVector.unlock();

	// Delete all content
	for (auto t : tmp_fToClearHashmapThrashCan)
		delete t;

	mClearHashmapThrashCan.unlock();
}

// ============================================================================
// void mtSort_HASHT(HASH_t *data, size_t len, int numThreads)
// Origin: MirAge/Hashmap.cpp, lines 714-732 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L714-L732
// ============================================================================
///
/// Multithread sort Hash_t list
///
void mtSort_HASHT(HASH_t  *data, size_t len, int numThreads)
{
	if (numThreads < 2 || len <= numThreads) {
		sort(data, (&(data[len])));
	}
	else {

		std::future<void> b = std::async(std::launch::async, mtSort_HASHT, data, len / 2, numThreads / 2);
		std::future<void> a = std::async(std::launch::async, mtSort_HASHT, &data[len / 2], len - len / 2, numThreads / 2);

		a.wait();
		b.wait();

		std::inplace_merge(data, &data[len / 2], &data[len]);
	}
}

// ============================================================================
// void CalculateHashes(vector<vector<char>*> sequences, int32_t* ConsiderThreshold, Display* display, vector<HASH_t>* finalHashmap, int index, int* numThreads)
// Origin: MirAge/Hashmap.cpp, lines 817-899 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L817-L899
// ============================================================================
///
/// Build a hashmap table based on the loaded reference file
/// Return by reference: Vector of paths to the new saved hashmap files
///
void CalculateHashes(vector<vector<char>*> sequences, int32_t* ConsiderThreshold, Display* display, vector<HASH_t>* finalHashmap, int index, int* numThreads)
{
	// Initialise
	vector<HASH_t> vHashes;
	HASH_t steppingQuery = (*ConsiderThreshold) / 2;
	const HASH_t hashSizeRef = *ConsiderThreshold - steppingQuery + 1;
	size_t toReserve = 0;

	int perc = 0;
	string ignoreString = string(hashSizeRef, 'N');
	HASH_t ignoreHash = Hashmap::CreateHash24(reinterpret_cast<unsigned char*>(&ignoreString[0]), hashSizeRef);

	// Determine total number of chars
	for (size_t iRefID = 0; iRefID < sequences.size(); iRefID++)
	{
		vector<char>* refSeq = sequences[iRefID];
		SEQ_POS_t iStop = refSeq->size();
		if (hashSizeRef <= iStop)
			iStop -= hashSizeRef;

		toReserve += iStop;
	}

	// Try to reserve space for the chars
	try {
		vHashes.reserve(toReserve);
	}
	catch (...)
	{
		throw new invalid_argument("OUT OF MEMORY - Too large precalc in building database thread.");
	}

	// Loop sequences
	for (size_t iRefID = 0; iRefID < sequences.size(); iRefID++)
	{
		vector<char>* refSeq = sequences[iRefID];
		SEQ_POS_t iStop = refSeq->size();

		// Skip if we have nothing to work with
		if (iStop == 0)
			continue;

		// Substract hashsize if it does not fall below 0
		if (hashSizeRef <= iStop)
			iStop -= hashSizeRef;

		// Get all non-ignored hashes
		for (SEQ_POS_t i = 0; i < iStop; i++)
		{
			HASH_t newHash = Hashmap::CreateHash24(reinterpret_cast<unsigned char*>(&(*refSeq)[i]), hashSizeRef);
			if (newHash != ignoreHash)
				vHashes.emplace_back(newHash);
		}
	}


	
	// Remove duplicates
	Unduplicate(&vHashes);

	// Remember number of found hashes
	mCalculateNumberOfUniqueHashes.lock();
	CalculateHashes_FinalHashmap_Size += vHashes.size();
	CalculateHashes_NumThreadsContributedTo_FinalHashmap_Size++;
	mCalculateNumberOfUniqueHashes.unlock();

	// Wait for all threads to finish
	while (CalculateHashes_NumThreadsContributedTo_FinalHashmap_Size != *numThreads)
		std::this_thread::sleep_for(chrono::milliseconds(500));

	// Insert hashes into main list
	mCalculateNumberOfUniqueHashes.lock();
	finalHashmap->reserve(finalHashmap->size() + vHashes.size());
	std::move(std::begin(vHashes), std::end(vHashes), std::back_inserter(*finalHashmap));
	
	// Unduplicate final hashes, to restrict memory usage
	Unduplicate(finalHashmap);
	mCalculateNumberOfUniqueHashes.unlock();
}

// ============================================================================
// void Unduplicate(std::vector<SEQ_ID_t> *vHashes)
// Origin: MirAge/Hashmap.cpp, lines 901-910 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L901-L910
// Declaration: MirAge/Hashmap.h, line 253
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L253
//     void Unduplicate(std::vector<SEQ_ID_t> *vHashes);
// ============================================================================
///
/// Unduplicate has list
///
void Unduplicate(std::vector<SEQ_ID_t> *vHashes)
{
	mtSort_HASHT(&vHashes->front(), vHashes->size(), 4);
	auto ptrUnique = unique(vHashes->begin(), vHashes->end());
	vHashes->resize(ptrUnique - vHashes->begin());
	vHashes->shrink_to_fit();
}

// ============================================================================
// void CalculateNumberOfUniqueHashes(vector<vector<char>*> sequences, int32_t* ConsiderThreshold, Display* display, hashmap_streams* finalHashmap)
// Origin: MirAge/Hashmap.cpp, lines 912-956 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L912-L956
// ============================================================================
///
/// Get the number of unique hashes from all sequences
///
void CalculateNumberOfUniqueHashes(vector<vector<char>*> sequences, int32_t* ConsiderThreshold, Display* display, hashmap_streams* finalHashmap)
{
	// Initialise
	hashmap_streams uniqueHashSet;
	HASH_t steppingQuery = (*ConsiderThreshold) / 2;
	const HASH_t hashSizeRef = *ConsiderThreshold - steppingQuery + 1;

	// Determine max number of hashes so we quit looking for more
	size_t maxSize = pow(2, Hashmap::HashBits);

	// Loop sequences
	for (int iRefID = 0; iRefID < sequences.size(); iRefID++)
	{
		// A hash can never generate more numbers than 2^UsedBits
		if (uniqueHashSet.size() == maxSize)
			break;

		SEQ_POS_t iStop = sequences[iRefID]->size();
		if (hashSizeRef < iStop)
			iStop -= hashSizeRef;

		// Create hashes
		vector<char>* refSeq = sequences[iRefID];
		for (SEQ_POS_t i = 0; i < iStop; i++)
		{
			HASH_t h = Hashmap::CreateHash24(reinterpret_cast<unsigned char*>(&(*refSeq)[i]), hashSizeRef);
			if (uniqueHashSet.find(h) == uniqueHashSet.end())
			{
				uniqueHashSet[h] = Enum::HASH_STREAMPOS_INFO();
				uniqueHashSet[h].BufferSize = 0;
				uniqueHashSet[h].StreamPos = 0;
			}
		}
	}

	// Append unique hashes
	mCalculateNumberOfUniqueHashes.lock();
	if (finalHashmap->size() < maxSize)
		finalHashmap->insert(uniqueHashSet.begin(), uniqueHashSet.end());
	mCalculateNumberOfUniqueHashes.unlock();

}

// ============================================================================
// void GetMaxMin_Element(vector<SEQ_ID_t>* v, SEQ_ID_t* max, SEQ_ID_t* min)
// Origin: MirAge/Hashmap.cpp, lines 1379-1385 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L1379-L1385
// ============================================================================
void GetMaxMin_Element(vector<SEQ_ID_t>* v, SEQ_ID_t* max, SEQ_ID_t* min)
{
	auto result = std::minmax_element(v->begin(), v->end());

	*min = *result.first;
	*max = *result.second;
}

// ============================================================================
// pair<SEQ_POS_t, SEQ_POS_t> GetMinMax_FromPOS(vector<Hashmap::PosID>* v)
// Origin: MirAge/Hashmap.cpp, lines 1389-1403 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L1389-L1403
// ============================================================================
pair<SEQ_POS_t, SEQ_POS_t> GetMinMax_FromPOS(vector<Hashmap::PosID>* v)
{
	if (v->size() == 0)
		throw invalid_argument("GetMinMax_FromPOS requires at least 1 item");

	SEQ_POS_t minV = (*v)[0].Pos;
	SEQ_POS_t maxV = minV;
	for (auto i : *v)
	{
		minV = min(minV, i.Pos);
		maxV = max(maxV, i.Pos);
	}

	return { minV, maxV };
}

// ============================================================================
// size_t Hashmap::GetSizeOfReferenceSequencesInCache(vector<vector<char>> v)
// Origin: MirAge/Hashmap.cpp, lines 2212-2221 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2212-L2221
// Declaration: MirAge/Hashmap.h, line 148
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L148
//     static size_t GetSizeOfReferenceSequencesInCache(vector<vector<char>> v);
// ============================================================================
size_t Hashmap::GetSizeOfReferenceSequencesInCache(vector<vector<char>> v)
{
	size_t retVal = 0;

	for (auto i : v)
		if (i.size() > 0)
			retVal++;

	return retVal;
}

// ============================================================================
// size_t Hashmap::GetSizeOfUnorderedMap(unordered_map<HASH_t, vector<T>>* om)
// Origin: MirAge/Hashmap.cpp, lines 2223-2227 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2223-L2227
// Declaration: MirAge/Hashmap.h, line 151
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L151
//     template<typename T>
//     static size_t GetSizeOfUnorderedMap(unordered_map<HASH_t, vector<T>>* om);
// ============================================================================
template<typename T>
size_t Hashmap::GetSizeOfUnorderedMap(unordered_map<HASH_t, vector<T>>* om)
{
	return Hashmap::referenceHashMap->size();
}

// ============================================================================
// void Hashmap::TidyLazyLoadingCache(int percentageFreeMem, Sequences* sequences)
// Origin: MirAge/Hashmap.cpp, lines 2229-2340 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2229-L2340
// Declaration: MirAge/Hashmap.h, line 176
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L176
//     static void TidyLazyLoadingCache(int percentageFreeMem, Sequences* sequences);
// ============================================================================
bool FirstTimeTidyLoadingCache(true);
bool FirstTimeTidyLoadingCache_UseLoadFactor(false);
size_t SizeWhenMemoryExceedLimit = 0;
size_t SizeWhenMemoryExceedLimit_ReferenceSequencesCache = 0;
void Hashmap::TidyLazyLoadingCache(int percentageFreeMem, Sequences* sequences)
{

	if (FirstTimeTidyLoadingCache)
	{
		if (percentageFreeMem >= Hashmap::Hashmap_LazyLoading_Cache_FreeMemory_Percentage_Threshold)
			return;

	}
	else
	{
		if (SizeWhenMemoryExceedLimit > GetSizeOfUnorderedMap(Hashmap::referenceHashMap)
			&&
			SizeWhenMemoryExceedLimit_ReferenceSequencesCache > GetSizeOfReferenceSequencesInCache(sequences->referenceSequences))
			return;
	}





	// Get lock on all analysis
	int iNumberLocksRequired = multiThreading->mutexAnalysis.size();
	int iNumberLocksReceived = 0;

	while (iNumberLocksRequired != iNumberLocksReceived)
		for (int i = 0; i < iNumberLocksRequired; i++)
		{
			if (!multiThreading->mutexAnalysis[i])
			{
				multiThreading->mutexAnalysis[i] = true;

				iNumberLocksReceived++;
			}
		}



	MultiThreading::mutHashmapCache.lock();



	if (FirstTimeTidyLoadingCache)
	{
		FirstTimeTidyLoadingCache = false;
		SizeWhenMemoryExceedLimit = GetSizeOfUnorderedMap(Hashmap::referenceHashMap);
		SizeWhenMemoryExceedLimit_ReferenceSequencesCache = GetSizeOfReferenceSequencesInCache(sequences->referenceSequences);
	}

	// Since we use pointers to our data, wait until all gpu's are ready using the pointed-to-data





	time_t startTime = time(NULL);
	size_t highestUsage = 0;



	startTime = time(NULL);




	// Reset all reference headers and sequence data

	for (auto rh : sequences->referenceHeaders)
		delete rh;
	vector<vector<char>*>(sequences->referenceHeaders.size()).swap(sequences->referenceHeaders);
	vector<vector<char>>(sequences->referenceSequences.size()).swap(sequences->referenceSequences);

	// Reset hashmaps
	Hashmap::ResetHashmapTable();



	// Take up all the memory directly, so we know we will go out of memory before reaching SizeWhenMemoryExceedLimit due to other processes eating up more memory
	Hashmap::referenceHashMapPaired->reserve(SizeWhenMemoryExceedLimit);








	//// Hashmap









	MultiThreading::mutHashmapCache.unlock();


	// Release lock on all analysis
	for (int i = 0; i < multiThreading->mutexAnalysis.size(); i++)
		multiThreading->mutexAnalysis[i] = false;


}

// ============================================================================
// uint8_t Hashmap::pearsonHash(unsigned char* key, int len, uint8_t* lookupTable)
// Origin: MirAge/Hashmap.cpp, lines 2569-2578 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2569-L2578
// Declaration: MirAge/Hashmap.h, line 190
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L190
//     static uint8_t pearsonHash(unsigned char* key, int len, uint8_t* lookupTable);
// ============================================================================
uint8_t Hashmap::pearsonHash(unsigned char* key, int len, uint8_t* lookupTable)
{
	uint8_t result = 0;
	for (size_t i = 0; i < len; i++)
	{
		result = lookupTable[result ^ *key];
		key++;
	}
	return result;
}

// ============================================================================
// uint16_t Hashmap::pearsonHash16(unsigned char* key, int len)
// Origin: MirAge/Hashmap.cpp, lines 2581-2597 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2581-L2597
// Declaration: MirAge/Hashmap.h, line 191
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L191
//     static uint16_t pearsonHash16(unsigned char* key, int len);
// ============================================================================
uint16_t Hashmap::pearsonHash16(unsigned char* key, int len)
{
	uint16_t result = 0;

	unsigned char h;
	for (int iteration = 0; iteration < 2; ++iteration)
	{
		h = pearsonLookupTable[(key[0] + iteration) % 256];
		for (size_t i = 1; i < len; ++i) {
			h = pearsonLookupTable[h ^ key[i]];
		}
		result = (result << 8) ^ h;
	}
	return result;


}

// ============================================================================
// uint32_t Hashmap::pearsonHash24(unsigned char* key, int len)
// Origin: MirAge/Hashmap.cpp, lines 2598-2621 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2598-L2621
// Declaration: MirAge/Hashmap.h, line 192
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L192
//     static uint32_t pearsonHash24(unsigned char* key, int len);
// ============================================================================
//
uint32_t Hashmap::pearsonHash24(unsigned char* key, int len)
{
	uint32_t result = 0;

	unsigned char h;
	const int numIt = 4;
	const int numItMinOne = numIt - 1;
	for (int iteration = 0; iteration < numIt; ++iteration)
	{
		h = pearsonLookupTable[(key[0] + iteration) % 256];
		for (size_t i = 1; i < len; ++i) {
			h = pearsonLookupTable[h ^ key[i]];
		}
		if (iteration == numItMinOne)
			result = (result << 4) ^ h;
		else
			result = (result << 8) ^ h;

	}
	return result + 1;


}

// ============================================================================
// uint64_t Hashmap::CreateHash64(unsigned char* key, int len)
// Origin: MirAge/Hashmap.cpp, lines 2642-2655 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2642-L2655
// Declaration: MirAge/Hashmap.h, line 183
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L183
//     static uint64_t CreateHash64(unsigned char * key, int len);
// ============================================================================
uint64_t Hashmap::CreateHash64(unsigned char* key, int len)
{
	unsigned char* p = key;

	//64 bit
	uint64_t h = 14695981039346656037u;
	const uint64_t prime = 1099511628211u;

	size_t i;
	for (i = 0; i < len; i++)
		h = (h * prime) ^ p[i];

	return h;
}

// ============================================================================
// uint32_t Hashmap::CreateHash16(unsigned char* key, int len)
// Origin: MirAge/Hashmap.cpp, lines 2689-2697 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2689-L2697
// Declaration: MirAge/Hashmap.h, line 185
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L185
//     static uint32_t CreateHash16(unsigned char * key, int len);
// ============================================================================
uint32_t Hashmap::CreateHash16(unsigned char* key, int len)
{
	const size_t mask = pow(2, 16) - (size_t)1;

	// 16 bit:

	uint32_t hash = Hashmap::CreateHash32(key, len);
	return (((hash >> 16) ^ hash) & mask);
}

// ============================================================================
// void Hashmap::PrepareHashLookupBuffer(Sequences * sequences, Display* display)
// Origin: MirAge/Hashmap.cpp, lines 2713-2863 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2713-L2863
// Declaration: MirAge/Hashmap.h, line 206
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L206
//     void PrepareHashLookupBuffer(Sequences* sequences, Display* display);
// ============================================================================
void Hashmap::PrepareHashLookupBuffer(Sequences * sequences, Display* display)
{

	auto begin = high_resolution_clock::now();



	display->DisplayTitle("Prepare hash lookup buffer: ");


	const size_t hashmapHighestSteppingSize = (*ConsiderThreshold / 2);
	const size_t ptrSteppingQuery = *ConsiderThreshold / 2;
	const size_t hashSize = *ConsiderThreshold - ptrSteppingQuery + 1;

	// Get max num Hashes
	size_t numHashes = 0;
	for (SEQ_ID_t qID = 0; qID < sequences->inputSequences->size(); qID++)
	{
		vector<char>* ptrQuerySeq = &(*sequences->inputSequences)[qID];

		// Do not calculate this. Takes time and to reserve a little bit more than required is not a problem
		//// Make sure we don't overshoot with the threshold

		numHashes += (ptrQuerySeq->size() / ptrSteppingQuery) + 1;
	}




	// Build hashes
	const size_t numQ = sequences->inputSequences->size();
	vector<char>* ptrQuerySeq = &(*sequences->inputSequences)[0];
	vector<HASH_t> queryHashes;
	queryHashes.reserve(numHashes);

	// To store generated hashes for later use in tPrepare in Analyser
	sequences->inputSequences_Hashes = new vector<vector<HASH_t>*>();
	sequences->inputSequences_Hashes->resize(numQ);
	vector<HASH_t>** ptrISH = &sequences->inputSequences_Hashes->front();




	size_t startGetRefSeqs = time(NULL);
	vector<future<void>> future_BuildHashesForQuery;
	size_t numCores = (size_t)max((unsigned int)1, thread::hardware_concurrency());
	size_t numThreads = numCores * 4;
	int queryPerThread = numQ / numThreads;

	if (true)
	{
		for (SEQ_ID_t qID = 0; qID < numQ; qID += queryPerThread)
		{
			size_t qID_Until = qID + queryPerThread;
			if (qID_Until > numQ)
				qID_Until = numQ;
			future_BuildHashesForQuery.emplace_back(std::async(launch::async, BuildHashesForQuery, ptrQuerySeq + qID, ptrQuerySeq + qID_Until, ptrISH, ptrSteppingQuery, hashSize, &queryHashes));


			ptrISH = ptrISH + queryPerThread;
		}
	}
	else
	{
		for (SEQ_ID_t qID = 0; qID < numQ; qID++)
		{
			SEQ_POS_t iStop = (ptrQuerySeq)->size();

			//Make sure we don't overshoot with the threshold
			if (*ConsiderThreshold < iStop)
				iStop -= *ConsiderThreshold;

			(*ptrISH)->reserve((iStop / ptrSteppingQuery) + 1);


			for (SEQ_POS_t currentCharPosition_InQuery = 0; currentCharPosition_InQuery < iStop; currentCharPosition_InQuery += ptrSteppingQuery)
			{
				const HASH_t cHash = Hashmap::CreateHash24(reinterpret_cast<unsigned char*>(&(*ptrQuerySeq)[currentCharPosition_InQuery]), hashSize);
				queryHashes.emplace_back(cHash);
				(*ptrISH)->emplace_back(move(cHash));
			}
			(*ptrISH)->shrink_to_fit();

			ptrQuerySeq++;
			ptrISH++;

		}
	}

	Asynchronise::wait_for_futures(&future_BuildHashesForQuery);



	sort(queryHashes.begin(), queryHashes.end());
	vector<HASH_t>::iterator unqHashEnd = unique(queryHashes.begin(), queryHashes.end());
	size_t numUnique = unqHashEnd - queryHashes.begin();




	display->DisplayValue(to_string((100.0 / queryHashes.size()) * numUnique) + "% unique");

	referenceHashMap_Lazy_Buffer_Used_For_Current_Analysis.resize(Hashmap::HashmapFileLocations.size());
	for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
	{
		Hashmap::referenceHashMap_Lazy_Buffer_Used_For_Current_Analysis[iFileID] = new hashmap_streams();

		hashmap_streams* ptrreferenceHashMap_Lazy_Buffer = Hashmap::referenceHashMap_Lazy_Buffer_Used_For_Current_Analysis[iFileID];
		
		hashmap_streams* ptrreferenceHashMap_Lazy = (*Hashmap::referenceHashMap_Lazy)[iFileID];
		hashmap_streams::const_iterator ptrLG_End = ptrreferenceHashMap_Lazy->end();



		vector<HASH_t>::iterator unqHashCurrent = queryHashes.begin();

		ptrreferenceHashMap_Lazy_Buffer->rehash(numUnique);
		for (; unqHashCurrent != unqHashEnd; unqHashCurrent++)
		{
			hashmap_streams::const_iterator found = ptrreferenceHashMap_Lazy->find(*unqHashCurrent);
			if (found != ptrLG_End)
			{
				ptrreferenceHashMap_Lazy_Buffer->insert(*found);
			}
		}

		ptrreferenceHashMap_Lazy->rehash(0);
		ptrreferenceHashMap_Lazy->clear();
		delete ptrreferenceHashMap_Lazy;

	}

	vector<HASH_t>().swap(queryHashes);


	if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode == Enum::Hashmap_MemoryUsageMode::High)
	{
		display->DisplayTitle("Load hash buffer:");

		LoadHashmapPositionData(display);

		display->DisplayValue("Done.");
	}







}

// ============================================================================
// void Hashmap::BuildHashesForQuery(vector<char> * ptrQuerySeq_from, vector<char> * ptrQuerySeq_till, vector<HASH_t> ** ptrISH, size_t ptrSteppingQuery, size_t hashSize, vector<SEQ_ID_t>* queryHashes)
// Origin: MirAge/Hashmap.cpp, lines 2867-2913 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2867-L2913
// Declaration: MirAge/Hashmap.h, line 207
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L207
//     static void BuildHashesForQuery(vector<char> * ptrQuerySeq_from, vector<char> * ptrQuerySeq_till, vector<HASH_t> ** ptrISH , size_t  ptrSteppingQuery, size_t hashSize, vector<SEQ_ID_t>* queryHashes);
// ============================================================================
void Hashmap::BuildHashesForQuery(vector<char> * ptrQuerySeq_from, vector<char> * ptrQuerySeq_till, vector<HASH_t> ** ptrISH, size_t  ptrSteppingQuery, size_t hashSize, vector<SEQ_ID_t>* queryHashes)
{
	vector<char> * ptrQuerySeq = ptrQuerySeq_from;
	vector<HASH_t> createdHashes;
	size_t maxNumHashes = 0;
	while (ptrQuerySeq < ptrQuerySeq_till)
	{
		maxNumHashes += ptrQuerySeq->size() / ptrSteppingQuery;
		ptrQuerySeq++;

	}

	createdHashes.reserve(maxNumHashes);
	ptrQuerySeq = ptrQuerySeq_from;
	while (ptrQuerySeq < ptrQuerySeq_till)
	{
		SEQ_POS_t iStop = (ptrQuerySeq)->size();

		//Make sure we don't overshoot with the threshold
		if (*ConsiderThreshold < iStop)
			iStop -= *ConsiderThreshold;

		*ptrISH = new vector<HASH_t>();

		(*ptrISH)->reserve((iStop / ptrSteppingQuery) + 1);


		for (SEQ_POS_t currentCharPosition_InQuery = 0; currentCharPosition_InQuery < iStop; currentCharPosition_InQuery += ptrSteppingQuery)
		{
			const HASH_t cHash = Hashmap::CreateHash24(reinterpret_cast<unsigned char*>(&(*ptrQuerySeq)[currentCharPosition_InQuery]), hashSize);
			createdHashes.emplace_back(cHash);
			(*ptrISH)->emplace_back(move(cHash));
		}
		(*ptrISH)->shrink_to_fit();

		ptrISH++;
		ptrQuerySeq++;
	}


	sort(createdHashes.begin(), createdHashes.end());

	mBuildHashesForQuery.lock();
	queryHashes->insert(queryHashes->end(), createdHashes.begin(), unique(createdHashes.begin(), createdHashes.end()));
	mBuildHashesForQuery.unlock();

}

// ============================================================================
// void LoadHashlistFromDisk(size_t iFileID, char** buffer_total)
// Origin: MirAge/Hashmap.cpp, lines 2917-2960 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2917-L2960
// ============================================================================
void LoadHashlistFromDisk(size_t iFileID, char** buffer_total)
{


	hashmap_streams* ptrreferenceHashMap_Lazy = (Hashmap::referenceHashMap_Lazy_Buffer_Used_For_Current_Analysis)[iFileID];
	vector<pair< HASH_STREAMPOS, Enum::HASH_STREAMPOS_INFO*>> vMatchedHashStreamPos;
	vMatchedHashStreamPos.reserve(ptrreferenceHashMap_Lazy->size());
	for (auto& e : *ptrreferenceHashMap_Lazy)
	{
		vMatchedHashStreamPos.emplace_back(e.first, &e.second);
	}

	sort(vMatchedHashStreamPos.begin(), vMatchedHashStreamPos.end(), [](const pair< HASH_STREAMPOS, Enum::HASH_STREAMPOS_INFO*>& i, const  pair< HASH_STREAMPOS, Enum::HASH_STREAMPOS_INFO*>& j) { return i.first < j.first; });


	char* LocalIFStreamBuffer;
	size_t LocalIFStreamBufferSize = 4096;
	ifstream* ptrvIFStream = new ifstream();

	LocalIFStreamBuffer = new char[LocalIFStreamBufferSize];

	Sequences::OpenFile(ptrvIFStream, &Hashmap::HashmapFileLocations[iFileID], LocalIFStreamBuffer, LocalIFStreamBufferSize);


	size_t buffer_total_size = 0;
	for (auto& el : vMatchedHashStreamPos)
	{
		buffer_total_size += el.second->BufferSize;
	}
	*buffer_total = new char[buffer_total_size];

	for (auto& el : vMatchedHashStreamPos)
	{
		ptrvIFStream->seekg(el.second->StreamPos);
		ptrvIFStream->read((char*)*buffer_total, el.second->BufferSize);
		el.second->StreamPos = (HASH_STREAMPOS)*buffer_total; // Change pointer from file pointer to this new local buffer
		*buffer_total += el.second->BufferSize;
	}


	ptrvIFStream->close();
	delete ptrvIFStream;
	delete[] LocalIFStreamBuffer;
}

// ============================================================================
// void Hashmap::DecrompressHashmapPositionData(Display * display)
// Origin: MirAge/Hashmap.cpp, lines 2963-3124 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L2963-L3124
// Declaration: MirAge/Hashmap.h, line 208
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L208
//     void DecrompressHashmapPositionData(Display * display);
// ============================================================================
void Hashmap::DecrompressHashmapPositionData(Display * display)
{
	if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode < Enum::Hashmap_MemoryUsageMode::High)
		throw new invalid_argument("LoadHashmapPositionData only supported in high or extreme hashmap loading mode");


	Hashmap_Position_Data_Decompressed.resize(Hashmap::HashmapFileLocations.size());


	for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
	{
		size_t raise_StartValue = (*Hashmap::MultipleHashmaps_SequenceOffset)[iFileID];
		size_t hashStreampOffset = Hashmap::Hashmap_First_PosData_HashStreamPos[iFileID];
		char* ptrhashStreampStartData = Hashmap::Hashmap_Position_Data[iFileID];

		hashmap_streams* ptrreferenceHashMap_Lazy = (Hashmap::referenceHashMap_Lazy_Buffer_Used_For_Current_Analysis)[iFileID];

		size_t count = 0;
		for (auto& el : *ptrreferenceHashMap_Lazy)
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


			const HASH_STREAMPOS gotoHashStreamPos = el.second.StreamPos;
			const size_t HashStreamPos_BufferSize = el.second.BufferSize;






			char* buffer_all = (ptrhashStreampStartData + (gotoHashStreamPos - hashStreampOffset));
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


			el.second.DecompressedBuffer = new BufferHashmapToReadFromFile();
			el.second.DecompressedBuffer->NumIDs = numIDs;


			// Precalculate values
			size_t listOffset = el.second.DecompressedBuffer->vSeqIDs.size(); // If we have multiple hashmaps files, stack the ID's
			size_t numIDs_ListOffset = numIDs + listOffset;

			// Reserve new or extended memory space
			el.second.DecompressedBuffer->vSeqIDs.resize(numIDs_ListOffset, 0); // Since we can write ID's to the hashmap with less bits than sizeof(size_t), set all bits to 0 so we only set the bits to 1 which will be really read from file below (otherwise you might end up with bits to 1 at random places outside the bytes_currentRefID window)

			SEQ_ID_t raise = raise_StartValue; // Now we have the reference ID's, but if we have multiple hashmaps, we stack all reference in 1 list, so we need to add the offset per hashmap to the newly loaded reference ID's
			raise += refIDMin; // raise due to the memory compression method used in saving the hashmap database

			// Buffer file data
			bufferSize = bytes_currentRefID * numIDs;

			vector<SEQ_ID_t>* ptrVSIT = &el.second.DecompressedBuffer->vSeqIDs;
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


			size_t cPos = 0;
			size_t offset = el.second.DecompressedBuffer->vPos.size();
			el.second.DecompressedBuffer->vPos.resize(el.second.DecompressedBuffer->vPos.size() + totalNumbers);

			ptrNumRep = &vRepeations.front();
			ptroffsetPositions = &offsetPositions.front();
			for (size_t iPos = 0; iPos < numRepeations; iPos++)
			{
				fill(el.second.DecompressedBuffer->vPos.begin() + cPos + offset, el.second.DecompressedBuffer->vPos.begin() + cPos + offset + *ptrNumRep, *ptroffsetPositions);
				cPos += *ptrNumRep;

				ptrNumRep++;
				ptroffsetPositions++;
			}

			buffer_all++;
		}


	}


}

// ============================================================================
// void Hashmap::LoadHashmapPositionData(Display * display)
// Origin: MirAge/Hashmap.cpp, lines 3128-3162 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.cpp#L3128-L3162
// Declaration: MirAge/Hashmap.h, line 209
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Hashmap.h#L209
//     void LoadHashmapPositionData(Display* display);
// ============================================================================
void Hashmap::LoadHashmapPositionData(Display * display)
{


	if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode != Enum::Hashmap_MemoryUsageMode::High)
		throw new invalid_argument("LoadHashmapPositionData not supported in non-high hashmap loading mode");


	bool useFutures(true);

	vector<future<void>> future_LoadHashlistFromDisk;


	vector < vector<HASH_STREAMPOS>> vMatchedHashStreamPos;
	vMatchedHashStreamPos.resize(Hashmap::HashmapFileLocations.size());

	for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
	{
		if (useFutures)
			future_LoadHashlistFromDisk.emplace_back(std::async(launch::async, LoadHashlistFromDisk, iFileID, &Hashmap::Hashmap_Position_Data[iFileID]));
		else
			LoadHashlistFromDisk(iFileID, &Hashmap::Hashmap_Position_Data[iFileID]);
	}


	if (useFutures)
		Asynchronise::wait_for_futures(&future_LoadHashlistFromDisk);


	for (size_t iFileID = 0; iFileID < Hashmap::HashmapFileLocations.size(); iFileID++)
	{
		Hashmap::Hashmap_Position_Data[iFileID] = (char*)0;
		Hashmap::Hashmap_First_PosData_HashStreamPos[iFileID] = 0;
	}
}
