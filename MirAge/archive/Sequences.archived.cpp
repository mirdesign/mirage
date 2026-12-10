// Archived code from MirAge/Sequences.cpp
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
// void Sequences::ResetReferenceSequences()
// Origin: MirAge/Sequences.cpp, lines 213-229 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.cpp#L213-L229
// Declaration: MirAge/Sequences.h, line 171
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.h#L171
//     void ResetReferenceSequences();
// ============================================================================
///
/// Empty sequence data and headers
///
void Sequences::ResetReferenceSequences()
{
	size_t preSize = referenceHeaders.size();

	vector<vector<char>>().swap(referenceSequences);


	for (auto rh : referenceHeaders)
		delete rh;
	vector<vector<char>*>().swap(referenceHeaders);

	referenceSequences.reserve(preSize);
	referenceHeaders.reserve(preSize);
}

// ============================================================================
// static void Trashcan_TReadFileFromMemArgs_Thread(pair<vector<vector<char>>, vector<vector<char>>>* trash)
// Origin: MirAge/Sequences.cpp, lines 275-281 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.cpp#L275-L281
// ============================================================================
///
/// Thrashcan method to delete data later
///
static void Trashcan_TReadFileFromMemArgs_Thread(pair<vector<vector<char>>, vector<vector<char>>>* trash)
{
	delete[] trash;
}

// ============================================================================
// void Sequences::TranslateUsingTaxonomyFile(vector<vector<char>>* listToTranslate)
// Origin: MirAge/Sequences.cpp, lines 1054-1072 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.cpp#L1054-L1072
// Declaration: MirAge/Sequences.h, line 163
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.h#L163
//     void TranslateUsingTaxonomyFile(vector<vector<char>>* listToTranslate);
// ============================================================================
///
/// Translate the sequences by using the taxonomy data
///
void Sequences::TranslateUsingTaxonomyFile(vector<vector<char>>* listToTranslate)
{
	for (size_t i = 0; i < listToTranslate->size(); i++)
	{
		string currentHeaderName = string((*listToTranslate)[i].begin() + 1, (*listToTranslate)[i].end()); // +1 to cut ">" away from fasta files
		string newHeaderName = TaxonomyTranslateTable->GetConfigurationSetting(currentHeaderName, false);
		replace(newHeaderName.begin(), newHeaderName.end(), *LogManager::Output_ColumnSeperator, '_'); // todo; check if this still works (changed to a static value)

		if (newHeaderName != "")
		{
			(*listToTranslate)[i].clear();
			(*listToTranslate)[i].shrink_to_fit();
			(*listToTranslate)[i].insert((*listToTranslate)[i].end(), newHeaderName.begin(), newHeaderName.end());
		}
	}
}

// ============================================================================
// struct Sequences::compareLen
// Origin: MirAge/Sequences.cpp, lines 1126-1132 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.cpp#L1126-L1132
// Declaration: MirAge/Sequences.h, line 176
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.h#L176
//     struct compareLen;
// ============================================================================
///
/// compare length of String. Used to sort lists based on length
struct Sequences::compareLen {
	bool operator()(const vector<char> first, const vector<char> second) {
		return first.size() < second.size();
	}
};

// ============================================================================
// void Sequences::GetLazyContent_HeadTail(vector<size_t>* reference_lazy_sizes, size_t refID, Enum::Position* head, Enum::Position* tail, Enum::HeadTailSequence* dest, size_t considerThreshold, vector<char>* tempRefSequence)
// Origin: MirAge/Sequences.cpp, lines 1340-1355 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.cpp#L1340-L1355
// Declaration: MirAge/Sequences.h, line 121
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.h#L121
//     static void GetLazyContent_HeadTail(vector<size_t>* reference_lazy_sizes, size_t refID, Enum::Position* head, Enum::Position* tail, Enum::HeadTailSequence* dest, size_t considerThreshold, vector<char>* tempRefSequence);
// ============================================================================
///
/// Get head an tail from buffer
///
void Sequences::GetLazyContent_HeadTail(vector<size_t>* reference_lazy_sizes, size_t refID, Enum::Position* head, Enum::Position* tail, Enum::HeadTailSequence* dest, size_t considerThreshold, vector<char>* tempRefSequence)
{
	HASH_STREAMPOS spToItems = 0;
	dest->SequenceLength = (*reference_lazy_sizes)[refID];

	// Get max length
	size_t numCharsHead = std::min<size_t>(head->Reference, considerThreshold);
	size_t numCharsTail = min(considerThreshold, dest->SequenceLength - tail->Reference);

	// Copy head and tail
	memcpy(dest->Head, tempRefSequence->data() + head->Reference - numCharsHead, numCharsHead);
	memcpy(dest->Tail, tempRefSequence->data() + tail->Reference, numCharsTail);
}

// ============================================================================
// void Sequences::GetLazyContent_HeadTail(vector<Enum::LazyData>* reference_Lazy, vector<size_t>* reference_lazy_sizes, size_t refID, Enum::Position* head, Enum::Position* tail, Enum::HeadTailSequence* dest, size_t considerThreshold, ifstream* s, vector< HASH_STREAMPOS>* refStreamPos, int hashmapID, hashmap_HeadTailBuffer* HashmapHeadTailBuffers, Enum::LazyData* ptrLazyData)
// Origin: MirAge/Sequences.cpp, lines 1367-1427 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.cpp#L1367-L1427
// Declaration: MirAge/Sequences.h, line 124
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Sequences.h#L124
//     static void GetLazyContent_HeadTail(vector<Enum::LazyData>* reference_Lazy, vector<size_t>* reference_lazy_sizes, size_t refID, Enum::Position* head, Enum::Position* tail, Enum::HeadTailSequence* dest, size_t considerThreshold, ifstream* s, vector< HASH_STREAMPOS>* refStreamPos, int hashmapID, hashmap_HeadTailBuffer* HashmapHeadTailBuffers, Enum::LazyData* ptrLazyData);
// ============================================================================
///
/// Get heads and tails
///
void Sequences::GetLazyContent_HeadTail(vector<Enum::LazyData>* reference_Lazy, vector<size_t>* reference_lazy_sizes, size_t refID, Enum::Position* head, Enum::Position* tail, Enum::HeadTailSequence* dest, size_t considerThreshold, ifstream* s, vector< HASH_STREAMPOS>* refStreamPos, int hashmapID, hashmap_HeadTailBuffer* HashmapHeadTailBuffers, Enum::LazyData* ptrLazyData)
{

	const bool useCache(false);

	HASH_STREAMPOS spToItems = 0;
	size_t numChars = 0;


	if (!s->is_open())
	{
		display->logWarningMessage << "\nERROR Could not get head/tail from hashmap:[" << Hashmap::HashmapFileLocations[hashmapID] << "]" << endl;
		display->logWarningMessage << strerror(errno) << endl;
		display->FlushWarning(true);
	}

	spToItems = (*refStreamPos)[refID];

	// Get Head
	size_t numCharsHead = std::min<size_t>(head->Reference, considerThreshold);

	spToItems += head->Reference;
	spToItems -= numCharsHead;

	if (useCache)
	{
		vMutex[hashmapID]->lock();
		hashmap_HeadTailBuffer::const_iterator foundInCache = HashmapHeadTailBuffers->find(spToItems);
		if (foundInCache != HashmapHeadTailBuffers->end())
		{
			vMutex[hashmapID]->unlock();
			*dest = foundInCache->second;
			return;
		}
		vMutex[hashmapID]->unlock();
	}

	dest->SequenceLength = (*reference_lazy_sizes)[refID];
	size_t numCharsTail = min(considerThreshold, dest->SequenceLength - tail->Reference);


	size_t bufferSize = numCharsHead + tail->Reference - head->Reference + numCharsTail;
	char* bufferChars = new char[bufferSize];
	s->seekg(spToItems);
	s->read(bufferChars, bufferSize);

	memcpy(dest->Head, bufferChars, numCharsHead);
	memcpy(dest->Tail, bufferChars + numCharsHead + tail->Reference - head->Reference, numCharsTail);


	if (useCache)
	{
		vMutex[hashmapID]->lock();
		(*HashmapHeadTailBuffers).insert({ spToItems ,*dest });

		vMutex[hashmapID]->unlock();
	}
}
