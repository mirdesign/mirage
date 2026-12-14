#include "Hashmap.h"
#include "HashmapGlobals.h"
#include <random>
#include<numeric>

///
/// Resize precalculation result vector
///
void vector_Resize_vSaveHashmapPreCalculates(vector<Hashmap::SaveHashmapPreCalculates>* toResize, size_t size)
{
	toResize->resize(size);
}

// Save hashmap and reference information directly to storage.
// Do not buffer, since large hashmap takes up twice the memory.
//	/*
//	..
//	11 HASH 1
//	12 StreampPos to Num of RefID's (23)
//	13 HASH 2
//	14 StreampPos to Num of RefID's (28)
//	15 HASH_STREAMPOS to end of TOC Sequences (19)
//	16 HASH_STREAMPOS to sequence 1 (33)
//	17 HASH_STREAMPOS to sequence 2 (39)
//	18 HASH_STREAMPOS to sequence 3 (44)
//	19 HASH_STREAMPOS to end of TOC Headers (23)
//	20 HASH_STREAMPOS to header 1 (48)
//	21 HASH_STREAMPOS to header 2 (52)
//	22 HASH_STREAMPOS to header 3 (54)
//	23 Num of RefID's 1 (2)   <--------------------- spOffsetPrediction pointing to this position
//	24 RefID
//	25 POS
//	26 RefID
//	27 POS
//	28 Num of RefID's 2 (2)
//	29 RefID
//	30 POS
//	31 RefID
//	32 POS
//	33 Sequence 1 # Chars    <--------------------- (After TOC refID:) spOffsetPrediction pointing to this position
//	34 Sequence 1 Char 1
//	35 Sequence 1 Char 2
//	36 Sequence 1 Char 3
//	37 Sequence 1 Char 4
//	38 Sequence 1 Char 5
//	39 Sequence 2 # Chars
//	40 Sequence 2 Char 1
//	41 Sequence 2 Char 2
//	42 Sequence 2 Char 3
//	43 Sequence 2 Char 4
//	44 Sequence 3 # Chars
//	45 Sequence 3 Char 1
//	46 Sequence 3 Char 2
//	47 Sequence 3 Char 3
//	48 Header 1 # Chars
//	49 Header 1 Char 1
//	50 Header 1 Char 2
//	51 Header 1 Char 3
//	52 Header 1 # Chars
//	53 Header 2 Char 1
//	54 Header 2 Char 2
//	55 Header 3 # Chars
//	56 Header 3 Char 1
//	57 Header 3 Char 2
//
//	*/

int countBits(size_t n)
{
	int count = 0;
	// While loop will run until we get n = 0
	while (n)
	{
		count++;
		// We are shifting n to right by 1 
		// place as explained above
		n = n >> 1;
	}
	return count;
}

void transform_and_swap_async(vector<size_t>::iterator _First, vector<size_t>::iterator _Last, vector<SEQ_ID_t>* _Dest, vector<SEQ_ID_t>* v)
{
	transform(_First, _Last, _Dest->begin(), [&](size_t i) { return  (*v)[i]; });
	_Dest->swap(*v);
}

void SortAndCorrectPairVector(vector<vector<Hashmap::PosID>*> ToSort, size_t firstRefID)
{
	size_t index = 0;
	for (vector<Hashmap::PosID>* v : ToSort)
	{
		sort(v->begin(), v->end(), [&](Hashmap::PosID i, Hashmap::PosID j) { return i.Pos < j.Pos; });

		// Lower the ID if we use a high firstID value
		// This is used when saving parts of the hashmap due to memory limits
		if (firstRefID > 0)
			for (size_t i = 0; i < v[index].size(); i++)
				v[index][i].ID = v[index][i].ID - firstRefID;
	}
}

pair<SEQ_ID_t, SEQ_ID_t> GetMinMax_FromID(vector<Hashmap::PosID>* v)
{
	if (v->size() == 0)
		throw invalid_argument("GetMinMax_FromID requires at least 1 item");

	SEQ_POS_t minV = (*v)[0].ID;
	SEQ_POS_t maxV = minV;
	for (auto i : *v)
	{
		minV = min(minV, i.ID);
		maxV = max(maxV, i.ID);
	}

	return { minV, maxV };
}

void GetSaveHashmapPreCalculates(vector<pair<Hashmap::HashPosIDGroup*, Hashmap::SaveHashmapPreCalculates*>> toPreCalculate)
{
	for (pair<Hashmap::HashPosIDGroup*, Hashmap::SaveHashmapPreCalculates*> tPC : toPreCalculate)
	{
		Hashmap::HashPosIDGroup* itr = get<0>(tPC);
		Hashmap::SaveHashmapPreCalculates* vSHPC = get<1>(tPC);
		vSHPC->numSeconds = ((itr)->PosIDs.size());
		auto resultRefID = GetMinMax_FromID(&itr->PosIDs);
		vSHPC->refIDMin = resultRefID.first;
		SEQ_ID_t refIDMax = resultRefID.second;


		vSHPC->refPOSMin = (itr)->PosIDs[0].Pos;
		SEQ_ID_t refPOSMax = (itr)->PosIDs[vSHPC->numSeconds - 1].Pos;


		SEQ_ID_t refID_Dif = refIDMax - vSHPC->refIDMin;
		SEQ_ID_t refPOS_Dif = refPOSMax - vSHPC->refPOSMin;

		for (auto& element : (itr)->PosIDs)
			element.Pos -= vSHPC->refPOSMin;

		vSHPC->bytes_currentRefID = ((countBits(refID_Dif) - 1) / 8) + 1;
		vSHPC->bytes_currentRefPOS = ((countBits(refPOS_Dif) - 1) / 8) + 1;





		vSHPC->bytes_currentRef_PosOffset = ((countBits(max(vSHPC->refIDMin, vSHPC->refPOSMin)) - 1) / 8) + 1;


		vSHPC->bytes_currentRef_NumSeconds = ((countBits(vSHPC->numSeconds) - 1) / 8) + 1;

		vSHPC->spOffsetPrediction = 0;
		vSHPC->spOffsetPrediction += 1; // bytes_currentRef_PosOffset
		vSHPC->spOffsetPrediction += 1; // bytes_currentRefID
		vSHPC->spOffsetPrediction += 1; // bytes_currentRefPOS
		vSHPC->spOffsetPrediction += 1; // bytes_currentRef_NumSeconds
		vSHPC->spOffsetPrediction += vSHPC->bytes_currentRef_PosOffset; // refIDMin
		vSHPC->spOffsetPrediction += vSHPC->bytes_currentRef_PosOffset; // refIDMin
		vSHPC->spOffsetPrediction += vSHPC->bytes_currentRef_NumSeconds; // numSeconds
		vSHPC->spOffsetPrediction += (vSHPC->bytes_currentRefID * (itr)->PosIDs.size()); // refIDMin
		vSHPC->spOffsetPrediction += 1; // bytes_PosNumberRepeation


		// Precalculate compression and required space
		SEQ_POS_t vPosSize = (itr)->PosIDs.size();
		SEQ_POS_t prevPos = ((itr)->PosIDs)[0].Pos;
		SEQ_ID_t prevIPos = 0;
		SEQ_ID_t cntRepeation = 0;

		vSHPC->bytes_PosNumberRepeation = ((countBits(vPosSize) - 1) / 8) + 1;



		vSHPC->vRepeations_offsetPositions.reserve(vPosSize);

		for (SEQ_ID_t iPos = 1; iPos <= vPosSize; iPos++)
		{
			if (iPos == vPosSize || prevPos != ((itr)->PosIDs)[iPos].Pos)
			{
				cntRepeation++;
				vSHPC->vRepeations_offsetPositions.emplace_back(iPos - prevIPos, prevPos);

				if (iPos == vPosSize)
					break;

				prevPos = ((itr)->PosIDs)[iPos].Pos;
				prevIPos = iPos;
			}
		}

		vSHPC->vRepeations_offsetPositions.shrink_to_fit(); // clean up unused reserved space

		vSHPC->spOffsetPrediction += vSHPC->bytes_currentRefPOS; // num
		vSHPC->spOffsetPrediction += cntRepeation * vSHPC->bytes_PosNumberRepeation; // prevPos
		vSHPC->spOffsetPrediction += cntRepeation * vSHPC->bytes_currentRefPOS; // prevPos
	}
}
// Save hashmap and reference information directly to storage.
// Do not buffer, since large hashmap takes up twice the memory.
string Hashmap::SaveHashmapTableV3(string outPath, char* SourceFileLocation, size_t firstRefID_InCurrentHashMap, size_t lastRefID_InCurrentHashMap)
{
	if (lastRefID_InCurrentHashMap < lastRefID_InCurrentHashMap)
		exit(1); // todo; provide good error


	size_t startTimeLoading = time(NULL);
	size_t startIntermediates = time(NULL);



	string hashmapFileName(outPath +
		(outPath[outPath.size() - 1] == '\\' || outPath[outPath.size() - 1] == '/' ? "" : "/") +
		logFileManager->GetLogFilePrefix() +
		(SaveHashMapOutput_Prefix > 0 ? GetHashmapFileName(SourceFileLocation, SaveHashMapOutput_Prefix) : GetHashmapFileName(SourceFileLocation)));



	if ((files->file_exist(&hashmapFileName[0])))
		files->fileExistError(&hashmapFileName[0], "Could not save hashmap file. Destination file already exist.");
	display->DisplayTitle("Saving hashmap database:", false);

	// Is no range given?
	// Provide the full range instead
	if (lastRefID_InCurrentHashMap == 0)
		lastRefID_InCurrentHashMap = sequences->referenceSequences.size();

	// Precalculate dynamic byte sized variables
	//
	// Determine required bits for ref sequences + headers
	//
	// Sequences
	SEQ_POS_t maxReferenceSequenceSize = 0;
	size_t referencesSequences_TotalChars = 0;

	for (auto itr = sequences->referenceSequences.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceSequences.begin() + lastRefID_InCurrentHashMap; ++itr) // lastRefID_InCurrentHashMap + 1 so we match up with the !=
	{
		referencesSequences_TotalChars += itr->size();
		if (itr->size() > maxReferenceSequenceSize)
			maxReferenceSequenceSize = itr->size();
	}


	// Headers
	SEQ_POS_t maxReferenceHeaderSize = 0;
	size_t referencesHeaders_TotalChars = 0;
	for (auto itr = sequences->referenceHeaders.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceHeaders.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		referencesHeaders_TotalChars += (*itr)->size();
		if ((*itr)->size() > maxReferenceHeaderSize)
			maxReferenceHeaderSize = (*itr)->size();
	}
	BYTE_CNT writeSequenceBitsSize = ((countBits(maxReferenceSequenceSize) - 1) / 8) + 1;
	BYTE_CNT writeHeaderBitsSize = ((countBits(maxReferenceHeaderSize) - 1) / 8) + 1;



	bool EnableFragmentedDatabase(false);
	EnableFragmentedDatabase = (*ConsiderThreshold < 20);
	size_t maxNumPosIDPerHash = 0;
	size_t thresholdNumPosIDPerHash = 0;

	vector<size_t> posIDSizes;
	posIDSizes.reserve(vHashmap->size());
	int percentFragment = 30;
	if (EnableFragmentedDatabase)
	{
		for (auto itr = vHashmap->begin(); itr != vHashmap->end(); ++itr)
		{
			// todo; remove this IF
			posIDSizes.emplace_back(itr->PosIDs.size());
			maxNumPosIDPerHash = max(maxNumPosIDPerHash, itr->PosIDs.size());
		}



		sort(posIDSizes.begin(), posIDSizes.end());
		size_t numPosIDSizes_Unique = posIDSizes.size();



		size_t fragmentID = (numPosIDSizes_Unique / 100.0) * percentFragment;
		thresholdNumPosIDPerHash = posIDSizes[fragmentID];



		thresholdNumPosIDPerHash = min((size_t)20, thresholdNumPosIDPerHash);
	}
	vector<size_t>().swap(posIDSizes);


	size_t numHash = (vHashmap->size());

	size_t maxNumReferenceIDsPerHash = 0;


	vector<SaveHashmapPreCalculates> vSaveHashmapPreCalculates;
	future<void> future_Resize_vSaveHashmapPreCalculates = std::async(launch::async, vector_Resize_vSaveHashmapPreCalculates, &(vSaveHashmapPreCalculates), numHash);




	vector<vector<Hashmap::HashPosIDGroup>::iterator>* vReferenceHashMapPaired_Iterators = new vector<vector<Hashmap::HashPosIDGroup>::iterator>(); //todo , delete this (...why?)
	vReferenceHashMapPaired_Iterators->reserve(numHash);
	for (auto itr = vHashmap->begin(); itr != vHashmap->end(); ++itr)
	{
		if (EnableFragmentedDatabase)
			if (itr->PosIDs.size() > thresholdNumPosIDPerHash)
				continue;
		vReferenceHashMapPaired_Iterators->emplace_back(itr);
		maxNumReferenceIDsPerHash = max(maxNumReferenceIDsPerHash, itr->PosIDs.size());
	}

	if (EnableFragmentedDatabase)
		numHash = vReferenceHashMapPaired_Iterators->size();

	BYTE_CNT bytes_numRefIDsPerHash = ((countBits(maxNumReferenceIDsPerHash) - 1) / 8) + 1;



	//
	// END Determine required bits for ref sequences + headers
	//



	startIntermediates = time(NULL);


	std::ofstream outFileHashmap;


	outFileHashmap.open(hashmapFileName, std::ios::out | ios::binary);

	if (!outFileHashmap)
		files->fileNotExistError(&hashmapFileName[0], "Could not create hashmap file.");


	size_t numRefSeq = (lastRefID_InCurrentHashMap - firstRefID_InCurrentHashMap);
	BYTE_CNT bytes_streampos = sizeof(HASH_STREAMPOS);

	outFileHashmap.write((char*)(&hashmapIndicatorMessage[0]), sizeof(char) * hashmapIndicatorMessage.length());
	outFileHashmap.write((char*)(&numHash), sizeof(size_t));
	outFileHashmap.write((char*)(&hashmapVersion), sizeof(int32_t)); // Version
	outFileHashmap.write((char*)(&HASH_Supported_Bytes), sizeof(int32_t)); // Bits
	outFileHashmap.write((char*)(&*ConsiderThreshold), sizeof(int32_t)); // Threshold
	outFileHashmap.write((char*)(&bytes_streampos), 1); // Bits
	outFileHashmap.write((char*)(&bytes_numRefIDsPerHash), 1);
	outFileHashmap.write((char*)(&writeSequenceBitsSize), 1);
	outFileHashmap.write((char*)(&writeHeaderBitsSize), 1);




	HASH_STREAMPOS spOffsetPrediction = outFileHashmap.tellp();

	spOffsetPrediction += (numHash * HASH_Supported_Bytes); // TOC HASH
	spOffsetPrediction += (numHash * bytes_streampos); // TOC HASH_STREAMPOS to List of RefIDs
	spOffsetPrediction += bytes_streampos; // TOC Sequences Size
	spOffsetPrediction += HASH_Supported_Bytes; // All reference sequences number
	spOffsetPrediction += (numRefSeq * bytes_streampos); // TOC HASH_STREAMPOS to List of Reference sequences (RefID + RefPos)
	spOffsetPrediction += bytes_streampos; // TOC Headers Size
	spOffsetPrediction += (numRefSeq * bytes_streampos); // TOC HASH_STREAMPOS to List of Reference headers
	spOffsetPrediction += HASH_Supported_Bytes; // All reference sequences number

	spOffsetPrediction += HASH_Supported_Bytes; // Number of TaxID's writtin once
	spOffsetPrediction += numRefSeq * sizeof(int32_t); // All NCBITaxIDs 
	spOffsetPrediction += numRefSeq * HASH_Supported_Bytes; // All reference sequences sizes
	spOffsetPrediction += numRefSeq * HASH_Supported_Bytes; // All reference headers sizes




	HASH_STREAMPOS spOffsetPrediction_StartSequences = spOffsetPrediction;


	spOffsetPrediction += referencesSequences_TotalChars * sizeof(char); // All reference sequences 
	spOffsetPrediction += referencesHeaders_TotalChars * sizeof(char); // All reference headers 

	/*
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


	///
	/// TOC HASHES + RefID and Position TOC
	///
	// Write Hashes + stream position of the actual reference IDs




	// Multithread sort the hashmap
	vector<future<void>> futures;
	vector<vector<PosID>*> ToSort;
	size_t numCores = (size_t)max((unsigned int)1, thread::hardware_concurrency());
	int max_thread = numCores;
	int max_tosort = 400;
	ToSort.reserve(max_tosort);
	futures.reserve(numHash / max_tosort);

	for (vector<Hashmap::HashPosIDGroup>::iterator itr : *vReferenceHashMapPaired_Iterators)
	{

		Asynchronise::wait_for_futures_on_full_vector(&futures, max_thread);
		ToSort.emplace_back(&(itr->PosIDs));

		if (ToSort.size() > max_tosort)
		{
			futures.push_back(std::async(launch::async, SortAndCorrectPairVector, ToSort, firstRefID_InCurrentHashMap));
			vector<vector<PosID>*>().swap(ToSort);
			ToSort.reserve(max_tosort);
		}
	}

	futures.push_back(std::async(launch::async, SortAndCorrectPairVector, ToSort, firstRefID_InCurrentHashMap));
	Asynchronise::wait_for_futures(&futures);

	vector<future<void>>().swap(futures);
	vector<vector<PosID>*>().swap(ToSort);


	startIntermediates = time(NULL);

	// Write the hashes and location to the ID's + Positions

	vector<pair<Hashmap::HashPosIDGroup*, SaveHashmapPreCalculates*>> ToPreCalculate;
	future_Resize_vSaveHashmapPreCalculates.wait();
	size_t vSHPC_Cnt = 0;



	size_t i = 0;
	while (true)
	{
		if (i >= vReferenceHashMapPaired_Iterators->size())
			break;

		SaveHashmapPreCalculates* vSHPC = &vSaveHashmapPreCalculates[vSHPC_Cnt++];
		ToPreCalculate.emplace_back(&(*(*vReferenceHashMapPaired_Iterators)[i]), vSHPC);
		i++;


		if (ToPreCalculate.size() >= max_tosort)
		{
			Asynchronise::wait_for_futures_on_full_vector(&futures, max_thread);

			futures.push_back(std::async(launch::async, GetSaveHashmapPreCalculates, ToPreCalculate));

			size_t sizeToPreCalculate = ToPreCalculate.size();

			ToPreCalculate.clear();
			ToPreCalculate.shrink_to_fit();
			ToPreCalculate.reserve(sizeToPreCalculate);
		}
	}

	futures.push_back(std::async(launch::async, GetSaveHashmapPreCalculates, ToPreCalculate));

	Asynchronise::wait_for_futures(&futures);
	vector<future<void>>().swap(futures);
	ToPreCalculate.clear();
	ToPreCalculate.shrink_to_fit();










	////////////////
	/////////////// START WRITING DATA
	////////////////



	startIntermediates = time(NULL);




	// Write Hashes + Streampos to ID's + POS
	size_t byteBufferHash_Size = vReferenceHashMapPaired_Iterators->size();
	byteBufferHash_Size = byteBufferHash_Size * (HASH_Supported_Bytes + bytes_streampos);



	byte* byteBufferHash = new byte[byteBufferHash_Size];
	byte* byteBufferHashStart = byteBufferHash;
	vSHPC_Cnt = 0;

	for (vector<Hashmap::HashPosIDGroup>::iterator itr : *vReferenceHashMapPaired_Iterators)
	{
		SaveHashmapPreCalculates* vSHPC = &vSaveHashmapPreCalculates[vSHPC_Cnt++];

		if (spOffsetPrediction > Enum::HASH_STREAMPOS_MAX)
		{
			display->logWarningMessage << "Couldn't save hashmap file!" << endl;
			display->logWarningMessage << "Required file size to large for 32 bit. " << endl;
			display->logWarningMessage << "Please switch to 64 bit version." << endl;
			display->FlushWarning(true);
		}

		memcpy(byteBufferHash, &itr->hash, HASH_Supported_Bytes);
		byteBufferHash += HASH_Supported_Bytes;

		memcpy(byteBufferHash, &spOffsetPrediction, bytes_streampos);
		byteBufferHash += bytes_streampos;





		spOffsetPrediction += vSHPC->spOffsetPrediction;
	}
	outFileHashmap.write((char*)byteBufferHashStart, byteBufferHash_Size);

	delete[] byteBufferHashStart;




	// Write NCBI Tax
	outFileHashmap.write((char*)(&numRefSeq), HASH_Supported_Bytes); // Write the number of references.
	byteBufferHash_Size = numRefSeq * sizeof(int32_t);
	byteBufferHash = new byte[byteBufferHash_Size];
	byteBufferHashStart = byteBufferHash;
	for (vector<int32_t>::const_iterator itr = sequences->NCBITaxIDs.begin() + firstRefID_InCurrentHashMap; itr != sequences->NCBITaxIDs.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		int32_t v = *itr;
		memcpy(byteBufferHash, &v, sizeof(int32_t));
		byteBufferHash += sizeof(int32_t);
	}

	outFileHashmap.write((char*)byteBufferHashStart, byteBufferHash_Size);

	delete[] byteBufferHashStart;


	///
	/// Reference sequences + header TOC
	/// 

	// Write end of reference sequences TOC
	HASH_STREAMPOS spAfterToc = outFileHashmap.tellp();
	spAfterToc += 1 * bytes_streampos; // for the spAfterToc write itself
	spAfterToc += 1 * HASH_Supported_Bytes; // for the spAfterToc write itself
	spAfterToc += numRefSeq * HASH_Supported_Bytes; // TOC sequences sizes
	spAfterToc += numRefSeq * bytes_streampos; // TOC sequences

	outFileHashmap.write((char*)(&spAfterToc), bytes_streampos); // Write the first position after the TOC, instead of the number of references. This due to 32 or 64 bit of size_t.
	outFileHashmap.write((char*)(&numRefSeq), HASH_Supported_Bytes); // Write the number of references.



	// Write Size per sequence
	for (auto itr = sequences->referenceSequences.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceSequences.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		size_t numItems = itr->size();
		outFileHashmap.write((char*)(&numItems), HASH_Supported_Bytes);
	}



	// Write Streampos to Sequence
	for (auto itr = sequences->referenceSequences.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceSequences.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		if (spOffsetPrediction_StartSequences > Enum::HASH_STREAMPOS_MAX)
		{
			display->logWarningMessage << "Couldn't save hashmap file!" << endl;
			display->logWarningMessage << "File size to large. " << endl;
			display->logWarningMessage << "Please switch to 64 bit version." << endl;
			display->FlushWarning(true);
		}
		outFileHashmap.write((char*)(&spOffsetPrediction_StartSequences), bytes_streampos);
		spOffsetPrediction_StartSequences += itr->size() * sizeof(char); // The chars of current sequence

	}









	// Write end of reference header TOC
	spAfterToc = outFileHashmap.tellp();
	spAfterToc += 1 * bytes_streampos; // for the spAfterToc write itself
	spAfterToc += 1 * HASH_Supported_Bytes; // for the spAfterToc write itself
	spAfterToc += numRefSeq * HASH_Supported_Bytes; // TOC header sizes
	spAfterToc += numRefSeq * bytes_streampos; // TOC header
	outFileHashmap.write((char*)(&spAfterToc), bytes_streampos); // Write the first position after the TOC, instead of the number of references. This due to 32 or 64 bit of size_t.
	outFileHashmap.write((char*)(&numRefSeq), HASH_Supported_Bytes); // Write the first position after the TOC, instead of the number of references. This due to 32 or 64 bit of size_t.


	// Write size per header
	 // todo: memcpy the sizes first to a buffer and then directly write the buffer
	for (auto itr = sequences->referenceHeaders.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceHeaders.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		size_t numItems = (*itr)->size();
		outFileHashmap.write((char*)(&numItems), HASH_Supported_Bytes);
	}

	// Write Streampos to Headers
	for (auto itr = sequences->referenceHeaders.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceHeaders.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		if (spOffsetPrediction_StartSequences > Enum::HASH_STREAMPOS_MAX)
		{
			display->logWarningMessage << "Couldn't save hashmap file!" << endl;
			display->logWarningMessage << "File size to large. " << endl;
			display->logWarningMessage << "Please switch to 64 bit version." << endl;
			display->FlushWarning(true);
		}

		// todo: memcpy the spOffsetPrediction_StartSequences first to a buffer and then directly write the buffer
		outFileHashmap.write((char*)(&spOffsetPrediction_StartSequences), bytes_streampos);
		spOffsetPrediction_StartSequences += (*itr)->size() * sizeof(char); // The chars of current header

	}








	startIntermediates = time(NULL);




	///
	// Write the real data
	///


	// Write sequences
	for (auto itr = sequences->referenceSequences.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceSequences.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		size_t numItems = itr->size();
		// todo: buffer
		outFileHashmap.write((char *)itr->data(), numItems);
	}


	// Write headers
	for (auto itr = sequences->referenceHeaders.begin() + firstRefID_InCurrentHashMap; itr != sequences->referenceHeaders.begin() + lastRefID_InCurrentHashMap; ++itr)
	{
		size_t numItems = (*itr)->size();
		// todo: buffer
		outFileHashmap.write((char *)(*itr)->data(), (*itr)->size());
	}


	startIntermediates = time(NULL);




	int cnt = 0;

	size_t infoTime = startTimeLoading - (Display::ProgressLoading_ShowEvery_Second + 1);
	// Write RefID's and positions
	int previousProgressLength;




	size_t byteBufferSize_Previous = 0;
	byte* byteBuffer = new byte[byteBufferSize_Previous];
	byte* byteBufferStart = byteBuffer;


	for (vector<Hashmap::HashPosIDGroup>::iterator itr : *vReferenceHashMapPaired_Iterators)
	{


		SaveHashmapPreCalculates* vSHPC = &vSaveHashmapPreCalculates[cnt];



		cnt++;



		vector<Hashmap::PosID>* cHashPosID = &itr->PosIDs;
		const SEQ_ID_t refIDMin = vSHPC->refIDMin;


		transform(cHashPosID->begin(), cHashPosID->end(), cHashPosID->begin(), [&](Hashmap::PosID& item) { item.ID -= refIDMin; return item;	});








		if (vSHPC->bytes_currentRef_PosOffset > UINT32_MAX ||
			vSHPC->bytes_currentRefID > UINT32_MAX ||
			vSHPC->bytes_currentRefPOS > UINT32_MAX ||
			bytes_numRefIDsPerHash > UINT32_MAX ||
			vSHPC->bytes_currentRef_NumSeconds > UINT32_MAX)

		{
			display->logWarningMessage << "Too many bits required for writing the hashmap database.";
			display->FlushWarning(true);
		}

		if (vSHPC->bytes_currentRef_PosOffset == 0 ||
			vSHPC->bytes_currentRefID == 0 ||
			vSHPC->bytes_currentRefPOS == 0 ||
			bytes_numRefIDsPerHash == 0 ||
			vSHPC->bytes_currentRef_NumSeconds == 0)

		{
			display->logWarningMessage << "No bits are used, unable to continue.";
			display->FlushWarning(true);
		}


		///
		/// Precalculate repeations (so we can reserve byteBuffer)
		///
		////vector<pair<SEQ_POS_t, SEQ_POS_t>> vRepeations_offsetPositions;
		////vector<SEQ_POS_t> offsetPositions;
		size_t numRep = vSHPC->vRepeations_offsetPositions.size();






		size_t byteBufferSize = 0;
		byteBufferSize += 4; // bytesSizes
		byteBufferSize += vSHPC->bytes_currentRef_PosOffset; // bytesSizes
		byteBufferSize += vSHPC->bytes_currentRef_PosOffset; // refIDMin
		byteBufferSize += vSHPC->bytes_currentRef_NumSeconds; // refPOSMin
		byteBufferSize += vSHPC->bytes_currentRefID * vSHPC->numSeconds; // numSeconds
		byteBufferSize += 1; // bytes_PosNumberRepeation
		byteBufferSize += vSHPC->bytes_currentRefPOS; // numRep
		byteBufferSize += numRep * vSHPC->bytes_PosNumberRepeation; // numRep
		byteBufferSize += numRep * vSHPC->bytes_currentRefPOS; // numRep



		if (byteBufferSize > byteBufferSize_Previous)
		{
			delete[] byteBufferStart;
			byteBuffer = new byte[byteBufferSize];
			byteBufferStart = byteBuffer;
			byteBufferSize_Previous = byteBufferSize;

			if (!byteBuffer)
			{
				display->logWarningMessage << "Buffer could not be created (out of memory), buffer size requested: " << byteBufferSize;
				display->FlushWarning(true);
			}

		}
		else
			byteBuffer = byteBufferStart; // reuse buffer


		memcpy(byteBuffer, (&vSHPC->bytes_currentRef_PosOffset), 1);
		byteBuffer += 1;
		memcpy(byteBuffer, (&vSHPC->bytes_currentRefID), 1);
		byteBuffer += 1;
		memcpy(byteBuffer, (&vSHPC->bytes_currentRefPOS), 1);
		byteBuffer += 1;
		memcpy(byteBuffer, (&vSHPC->bytes_currentRef_NumSeconds), 1);
		byteBuffer += 1;

		//// todo: could bring these 4 to 1 byte.. only need 2 bits for 32 bit sizes



		memcpy(byteBuffer, (&vSHPC->refIDMin), vSHPC->bytes_currentRef_PosOffset); // offset
		byteBuffer += vSHPC->bytes_currentRef_PosOffset;
		memcpy(byteBuffer, (&vSHPC->refPOSMin), vSHPC->bytes_currentRef_PosOffset);
		byteBuffer += vSHPC->bytes_currentRef_PosOffset;
		memcpy(byteBuffer, (&vSHPC->numSeconds), vSHPC->bytes_currentRef_NumSeconds);
		byteBuffer += vSHPC->bytes_currentRef_NumSeconds;






		Hashmap::PosID* ptrPID = &cHashPosID->front();
		for (size_t iRefID = 0; iRefID < vSHPC->numSeconds; iRefID++)
		{

			memcpy(byteBuffer, (&ptrPID->ID), vSHPC->bytes_currentRefID); // RefID's
			byteBuffer += vSHPC->bytes_currentRefID;
			ptrPID++;
		}








		memcpy(byteBuffer, (&vSHPC->bytes_PosNumberRepeation), 1);
		byteBuffer += 1;
		memcpy(byteBuffer, (&numRep), vSHPC->bytes_currentRefPOS);
		byteBuffer += vSHPC->bytes_currentRefPOS;



		pair<SEQ_ID_t, SEQ_ID_t>* p = &vSHPC->vRepeations_offsetPositions.front();

		for (size_t iPos = 0; iPos < numRep; iPos++)
		{

			memcpy(byteBuffer, (&p->first), vSHPC->bytes_PosNumberRepeation);
			byteBuffer += vSHPC->bytes_PosNumberRepeation;
			memcpy(byteBuffer, (&p->second), vSHPC->bytes_currentRefPOS);
			byteBuffer += vSHPC->bytes_currentRefPOS;

			p++;

		}



		outFileHashmap.write((char*)byteBufferStart, byteBufferSize);




	}

	delete vReferenceHashMapPaired_Iterators;
	delete[] byteBufferStart;
	vSaveHashmapPreCalculates.clear();
	vSaveHashmapPreCalculates.shrink_to_fit();



	vector<Hashmap::HashPosIDGroup>().swap(*vHashmap);
	startIntermediates = time(NULL);

	outFileHashmap.close();
	display->DisplayValue("Done", true);

	return hashmapFileName;
}

