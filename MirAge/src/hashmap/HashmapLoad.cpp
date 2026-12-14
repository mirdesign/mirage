#include "Hashmap.h"
#include "HashmapGlobals.h"
#include <random>
#include<numeric>

///
/// Read Fasta(q) Sequences from a file.
///	Fills header list if list is provided.
/// 
void Hashmap::ReadHashmapFile_Future(size_t startTime, vector<string> FileLocation, int i, vector<SEQ_ID_t> * referenceHashStreamPos, vector<Enum::LazyData> * referenceSequences_Lazy, vector<SEQ_ID_t> * referenceSequenceSizes, vector<Enum::LazyData> * referenceHeaders_Lazy, vector<SEQ_ID_t> * referenceHeadersHashStreamPos, vector<SEQ_ID_t> * referenceHeaderSizes, atomic_size_t* sizeLoaded)
{
	// Initialise
	ifstream infile;
	
	// Set custom buffer for filestream
	char* LocalIFStreamBuffer;
	size_t LocalIFStreamBufferSize = 4096;
	LocalIFStreamBuffer = new char[LocalIFStreamBufferSize];
	infile.rdbuf()->pubsetbuf(LocalIFStreamBuffer, LocalIFStreamBufferSize);

	try
	{
		startTime = time(NULL);

		// Display progress
		string multipleHashmapCountMessage = "";
		if (FileLocation.size() > 1)
			multipleHashmapCountMessage = " (" + to_string(i + 1) + "/" + to_string(FileLocation.size()) + ")";
		display->DisplayTitleAndValue("Loading hashmap" + multipleHashmapCountMessage + ":", FileLocation[i]);
		
		// Open hashmap file
		infile.open(FileLocation[i], ios::in | ios::binary);
		if (!infile.is_open())
			display->DisplayValue("Loading hashmap failed.");

		// Get start and end of the file
		streampos spStart = infile.tellg();
		infile.seekg(0, std::ios::end);
		streampos spEnd = infile.tellg();
		infile.seekg(spStart);

		// Initialise stream hashmap
		Hashmap::HashmapSettings* currentHashmapSettings = &(*Hashmap::MultipleHashmaps_Settings)[i];
		Hashmap::referenceHashMap_Lazy->at(i) = new hashmap_streams();

		// Load hashmap from file
		streampos First_PosData_HashStreamPos = 0;
		try
		{
			LoadHashMapFromHashmapDB(&infile, &sequences->NCBITaxIDs, (*Hashmap::referenceHashMap_Lazy)[i], currentHashmapSettings, spEnd, &First_PosData_HashStreamPos);

			// Remember the first position of data for current hashmap
			Hashmap::Hashmap_First_PosData_HashStreamPos.emplace_back(First_PosData_HashStreamPos);
		}
		catch (exception e)
		{
			// Clean up and show error
			infile.close();
			delete[] LocalIFStreamBuffer;
			display->DisplayValue("Loading hashmap failed.");

			// Continue program if required by the configuration
			if (Hashmap_Load_Hashmap_Skip_On_Failure)
			{
				display->DisplayValue("Skip and continue. (This can be turned off in the settings)");
				return;
			}

			display->logWarningMessage << "Couldn't read hashmap file!" << endl;
			display->FlushWarning(true);
		}

		// Remember reference ID offset of the current database. If we use multiple databases, reference ID's are stacked. Now we know each start per database.
		if (i > 0)
			(*MultipleHashmaps_SequenceOffset)[i] = loaded_TotalNumberOfReferences;


		display->DisplayTitle("Pre-Load reference sequences:");

		// Preload reference sequences
		size_t referenceHashStreamPos_size_before = referenceHashStreamPos->size();
		size_t loadedReferences = 0;
		if (Use_Experimental_LazyLoading)
		{
			LoadReferenceDataFromHashmapDB_SuperLazy(&infile, referenceSequences_Lazy, referenceHashStreamPos, referenceSequenceSizes, &loadedReferences, i, currentHashmapSettings->writeSequenceBitsSize);
			loaded_TotalNumberOfReferences += loadedReferences;
		}

		display->DisplayValue("Done", true);


		// Load complete reference sequences into memory if required by configuration
		if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode != Enum::Hashmap_MemoryUsageMode::Low && Analyser::SpeedMode != Enum::Analysis_Modes::UltraFast)
		{
			size_t startGetRefSeqs = time(NULL);
			display->DisplayTitle("Load reference sequences:");

			// Initialise
			streampos spBefore = infile.tellg();
			Hashmap::referenceSequences_First_HashStreamPos.emplace_back((*referenceHashStreamPos)[referenceHashStreamPos_size_before]);
			infile.seekg(Hashmap::referenceSequences_First_HashStreamPos.back());
			size_t numChars = (referenceHashStreamPos->back() + referenceSequenceSizes->back()) - Hashmap::referenceSequences_First_HashStreamPos.back();

			// Load from disk
			LoadReferenceDataFromHashmapDB(&infile, &sequences->referenceSequences_Buffer, numChars);
			infile.seekg(spBefore); // Reset position to beginning of the data
			display->DisplayValue("Done", true);
		}
	
		sequences->referenceSequences.resize(loaded_TotalNumberOfReferences, vector<char>());


		// Load reference headers from database
		sequences->referenceHeaders.resize(loaded_TotalNumberOfReferences, nullptr);
		for (auto rh : sequences->referenceHeaders)
			rh = new vector<char>();

		display->DisplayTitle("Load reference headers:");
		if (Use_Experimental_LazyLoading)
		{
			size_t loadedReferences = 0;
			LoadReferenceDataFromHashmapDB_SuperLazy(&infile, referenceHeaders_Lazy, referenceHeadersHashStreamPos, referenceHeaderSizes, &loadedReferences, i, currentHashmapSettings->writeHeaderBitsSize);

			Sequences::sp_ReferenceHeader_AfterLastChar = infile.tellg();
		}
		display->DisplayValue("Done", true);


		*sizeLoaded += infile.tellg();
		*sizeLoaded -= spStart;


		// Load complete positioning data into memory (the analysis uses it for High and Extreme)
		if (Hashmap::Hashmap_Load_Reference_Memory_UsageMode >= Enum::Hashmap_MemoryUsageMode::High)
		{
			size_t byte_size = spEnd - First_PosData_HashStreamPos;
			infile.seekg(First_PosData_HashStreamPos);
			Hashmap::Hashmap_Position_Data[i] = new char[byte_size];
			infile.read(Hashmap::Hashmap_Position_Data[i], byte_size);
		}

		// Clean up
		infile.close();
		delete[] LocalIFStreamBuffer;

		display->DisplayTitleAndValue("Total load time:", display->GetTimeMessage(time(NULL) - startTime));
	}
	catch (exception &ex) {

		infile.close();
		delete[] LocalIFStreamBuffer;

		display->logWarningMessage << "Couldn't read hashmap file!" << endl;
		display->logWarningMessage << "File location: " << FileLocation[i] << endl;
		display->logWarningMessage << "Error: " << ex.what() << endl;
		display->FlushWarning(true);
	}
}

///
/// Read hashmap files
///
bool Hashmap::ReadHashmapFile(vector<string> FileLocation, vector<vector<char>> *referenceSequences, vector<vector<char>*> *referenceHeaders, vector<Enum::LazyData> *referenceSequences_Lazy, vector<HASH_STREAMPOS> *referenceHashStreamPos, vector<HASH_STREAMPOS> *referenceHeadersHashStreamPos, vector<SEQ_ID_t>* referenceHeaderSizes, vector<SEQ_ID_t>* referenceSequenceSizes, vector<Enum::LazyData> *referenceHeaders_Lazy)
{
	bool sdebug(true);
	size_t startTime = time(NULL);

	Use_Experimental_LazyLoading |= FileLocation.size() > 1; // Set lazy loading ON if we use multiple hashmap databases

	// Check if all files exist
	for (int i = 0; i < FileLocation.size(); i++)
		if (!(files->file_exist(&FileLocation[i][0])))
			files->fileNotExistError(&FileLocation[i][0], "Could not read sequences hashmap file");

	// Initialise
	Hashmap::HashmapFileLocations = FileLocation;
	Hashmap::HashmapFileLocations_IFStream.resize(FileLocation.size(), new ifstream());
	Hashmap::MultipleHashmaps_Settings->resize(FileLocation.size());
	Hashmap::referenceHashMap_Lazy->resize(FileLocation.size());
	Hashmap::referenceHashMapPositions_Lazy->resize(FileLocation.size());
	Hashmap::MatchedHashStreamPos_Cache.resize(FileLocation.size());
	Hashmap_Position_Data.resize(FileLocation.size());
	MultipleHashmaps_SequenceOffset->resize(FileLocation.size());
	size_t numReferences = 0;

	// Add total from potential previously loaded hashmaps
	if (Hashmap::Use_Experimental_LazyLoading)
		numReferences = loaded_TotalNumberOfReferences;
	else
		numReferences = referenceSequences->size();

	(*MultipleHashmaps_SequenceOffset)[0] = numReferences;

	// Read each hashmap file 
	atomic_size_t sizeLoaded(0);
	for (int i = 0; i < FileLocation.size(); i++)
		ReadHashmapFile_Future(startTime, FileLocation, i, referenceHashStreamPos, referenceSequences_Lazy, referenceSequenceSizes, referenceHeaders_Lazy, referenceHeadersHashStreamPos, referenceHeaderSizes, &sizeLoaded);

	// Did we at least load 1 file?
	if (sizeLoaded == 0)
	{
		display->logWarningMessage << "Couldn't read at least 1 hashmap file." << endl;
		display->logWarningMessage << "Program is closing." << endl;
		display->FlushWarning(true);
	}

	display->DisplayTitle("Finish loading:");
	Asynchronise::wait_for_futures(&_future_Fill_refHashMap_Lazy);
	display->DisplayValue("Done", true);
	display->DisplayTitleAndValue("Grand Total load time:", display->GetTimeMessage(time(NULL) - startTime));
	return true;
}

///
/// Transform thread results into 1 vector
///
void Fill_refHashMap_Lazy(hashmap_streams* refHashMap_Lazy, pair<HASH_t, Enum::HASH_STREAMPOS_INFO>* fromStart, pair<HASH_t, Enum::HASH_STREAMPOS_INFO>*  toEnd)
{
	refHashMap_Lazy->rehash(toEnd - fromStart);
	refHashMap_Lazy->insert(fromStart, toEnd);
	delete[] fromStart;
}

///
/// Load hashmap from database
///
void Hashmap::LoadHashMapFromHashmapDB(ifstream* infile, vector<int32_t>* NCBITaxIDs, hashmap_streams* refHashMap_Lazy, Hashmap::HashmapSettings* hashmapSettings, streampos spEnd, streampos* First_PosData_HashStreamPos)
{
	// Get length
	HASH_STREAMPOS lenFile = infile->seekg(0, infile->end).tellg();
	infile->seekg(0, infile->beg);

	// Read out special hashmap identicator
	string inHashmapIndicatorMessage(hashmapIndicatorMessage.length(), ' ');
	try
	{
		infile->read((char*)&inHashmapIndicatorMessage[0], sizeof(char) * hashmapIndicatorMessage.length());
	}
	catch (exception e)
	{
		// Do nothing, below check will provide a nice error message.
	}

	if (inHashmapIndicatorMessage != hashmapIndicatorMessage)
	{
		display->logWarningMessage << "Unable to load hashmap data. File does not seem to be a valid MirAge hashmap database." << endl;
		display->logWarningMessage << "Indicator message expected: " << hashmapIndicatorMessage << endl;
		display->logWarningMessage << "Indicator message found: " << inHashmapIndicatorMessage << endl;
		display->FlushWarning(true);
	}

	// Read out number of hashes
	size_t loaded_Hashes;
	infile->read((char*)&loaded_Hashes, sizeof(size_t));

	// Read out version number of used hashmap save method
	int32_t loaded_HashmapVersion;
	infile->read((char*)&loaded_HashmapVersion, sizeof(int32_t));

	if (loaded_HashmapVersion != hashmapVersion)
	{
		display->logWarningMessage << "Unable to load hashmap data." << endl;
		display->logWarningMessage << "Unsupported hashmap version used." << endl;
		display->logWarningMessage << "Loaded hashmap version : '" << loaded_HashmapVersion << "'." << endl;
		display->logWarningMessage << "Supported: '" << hashmapVersion << "'" << endl;
		display->FlushWarning(true);
	}

	infile->read((char*)&LoadedBytes, sizeof(int32_t));
	if (LoadedBytes != HASH_Supported_Bytes)
	{
		display->logWarningMessage << "Unable to load hashmap data." << endl;
		display->logWarningMessage << "Unsupported hashmap bit size used." << endl;
		display->logWarningMessage << "Loaded hashmap bit size : '" << LoadedBytes * 8 << "'." << endl;
		display->logWarningMessage << "Supported: '" << HASH_Supported_Bytes * 8 << "'" << endl;
		display->logWarningMessage << "Use another database or try to compile for the correct bit size using '-D__HASHxx__' where 'xx' is the bitsize required." << endl;
		display->FlushWarning(true);
	}

	// Read out threshold used building the hashmap
	infile->read((char*)&loaded_Threshold, sizeof(int32_t));
	if (*ConsiderThreshold < loaded_Threshold)
	{
		display->logWarningMessage << "Threshold in configurationfile (" << *ConsiderThreshold << ") is less as used during the build of the hashmap (" << loaded_Threshold << ")." << endl;
		display->logWarningMessage << "You may find unexpected results. Therefore, this program will exit." << endl;
		display->logWarningMessage << "Increase your threshold if you want to use this hashmap database." << endl;
		display->FlushWarning(true);
	}
	else if (*ConsiderThreshold > loaded_Threshold)
	{
		display->logWarningMessage << "Threshold in configurationfile is higher (" << *ConsiderThreshold << ") as used during the build of the hashmap (" << loaded_Threshold << ")." << endl;
		display->logWarningMessage << "Create a hashmap using a threshold closer or equal to your current threshold will speed up the search." << endl;
		display->FlushWarning();
	}

	// Read used byte sizes
	infile->read((char*)&hashmapSettings->bytes_streampos, 1);
	infile->read((char*)&hashmapSettings->bytes_numRefIDsPerHash, 1);
	infile->read((char*)&hashmapSettings->writeSequenceBitsSize, 1);
	infile->read((char*)&hashmapSettings->writeHeaderBitsSize, 1);

	Sequences::SizeOfSequence_Bytes = hashmapSettings->writeSequenceBitsSize;
	Sequences::SizeOfHeader_Bytes = hashmapSettings->writeHeaderBitsSize;

	int previousProgressLength = -1;
	size_t startTimeLoading = time(NULL);
	size_t infoTime = time(NULL) - (Display::ProgressLoading_ShowEvery_Second + 1);


	display->DisplayTitle("Load hashmap (Lazy): ", false);
	display->ShowLoadingProgress(0, loaded_Hashes, &previousProgressLength, startTimeLoading, &infoTime);

	int savedToDbase = 0;

	// Load only partial by randomization, if required by configuration
	mt19937 rng(random_device{}());
	uniform_int_distribution<std::mt19937::result_type> generateRandom(0, 99);
	bool useRandomGenerator = Hashmap::Hashmap_Load_Hashmap_Percentage != 100;
	size_t loaded_Hashes_ByPercentage = loaded_Hashes;

	if (useRandomGenerator)
		loaded_Hashes_ByPercentage = (loaded_Hashes / 100.0) * (Hashmap::Hashmap_Load_Hashmap_Percentage + 5);

	size_t LoadingProcess_FinalAmount = loaded_Hashes * 2;
	display->ShowLoadingProgress(0, LoadingProcess_FinalAmount, &previousProgressLength, startTimeLoading, &infoTime);


	// Initialise streampositions
	pair<HASH_t, Enum::HASH_STREAMPOS_INFO>* bufferedPairs = new pair<HASH_t, Enum::HASH_STREAMPOS_INFO>[loaded_Hashes_ByPercentage];
	pair<HASH_t, Enum::HASH_STREAMPOS_INFO>* bufferedPairsStart = bufferedPairs;
	pair<HASH_t, Enum::HASH_STREAMPOS_INFO>* bufferedPairsPrev = bufferedPairs;

	// Calculate required buffer size
	size_t counter = 0;
	size_t bufferSize = 0;
	bufferSize += loaded_Hashes * LoadedBytes;
	bufferSize += loaded_Hashes * hashmapSettings->bytes_streampos;

	// Create buffer
	byte* buffer = new byte[bufferSize];
	byte* bufferStart = buffer;

	// Read all data into buffer
	infile->read((char*)buffer, bufferSize);

	// Convert buffer to hashes
	for (size_t i = 0; i < loaded_Hashes; i++)
	{
		// Load only partial by randomization, if required by configuration
		if (useRandomGenerator && generateRandom(rng) >= Hashmap::Hashmap_Load_Hashmap_Percentage)
			continue;

		display->ShowLoadingProgress(i, LoadingProcess_FinalAmount, &previousProgressLength, startTimeLoading, &infoTime);

		// Copy hash from buffer
		memcpy(&bufferedPairs->first, buffer, LoadedBytes);
		buffer += LoadedBytes;
		memcpy(&bufferedPairs->second.StreamPos, buffer, hashmapSettings->bytes_streampos);
		buffer += hashmapSettings->bytes_streampos;

		// Calculate buffersize
		bufferedPairsPrev->second.BufferSize = bufferedPairs->second.StreamPos - bufferedPairsPrev->second.StreamPos;

		// Remember first stream position
		if (i == 0)
			*First_PosData_HashStreamPos = bufferedPairs->second.StreamPos;

		// Walk to next part of the buffer
		bufferedPairsPrev = bufferedPairs;
		bufferedPairs++;
	}

	// Calculate buffersize of the last loaded hash: its data runs until the end of the position data
	if (bufferedPairs != bufferedPairsStart)
		bufferedPairsPrev->second.BufferSize = ((HASH_STREAMPOS)spEnd) - bufferedPairsPrev->second.StreamPos;


	delete[] bufferStart;

	// Save all buffered pairs into hashmap, async
	_future_Fill_refHashMap_Lazy.push_back(std::async(launch::async, Fill_refHashMap_Lazy, refHashMap_Lazy, bufferedPairsStart, bufferedPairs));

	// Read all NCBITaxIDs
	size_t numberItems = 0;
	infile->read((char*)&numberItems, LoadedBytes);
	size_t offsetRefStrPos;
	offsetRefStrPos = NCBITaxIDs->size();
	NCBITaxIDs->resize(offsetRefStrPos + (numberItems));
	infile->read((char*)(NCBITaxIDs->data() + (offsetRefStrPos)), sizeof(int32_t) * (numberItems));


	display->EraseChars(previousProgressLength);

	display->DisplayValue("Done", true);
	display->DisplayTitleAndValue("\t- Hashmap sequences:", to_string(loaded_Hashes));
	display->DisplayTitleAndValue("\t- Hashmap version:", to_string(loaded_HashmapVersion));
	display->DisplayTitleAndValue("\t- Hashmap BIT size:", to_string(LoadedBytes * 8));
	display->DisplayTitleAndValue("\t- Hashmap threshold:", to_string(loaded_Threshold));
	display->DisplayTitleAndValue("\t- Hashmap % loaded:", to_string(Hashmap::Hashmap_Load_Hashmap_Percentage) + (Hashmap::Hashmap_Load_Hashmap_Percentage < 100 ? " !!" : ""));
}

///
/// Load reference data from disk into new buffer
///
bool Hashmap::LoadReferenceDataFromHashmapDB(ifstream* infile, vector<char*>* dest, size_t numChars)
{
	dest->emplace_back(new char[numChars]);
	infile->read(dest->back(), numChars);
	return true;
}

///
/// Load reference data, positions only
bool Hashmap::LoadReferenceDataFromHashmapDB_SuperLazy(ifstream* infile, vector<Enum::LazyData>* dest, vector<HASH_STREAMPOS>* destReferenceStreamPos, vector<SEQ_ID_t>* destSizes, size_t* numberItems, int hashmapID, BYTE_CNT BytesToReadData)
{
	// Skip sequences list
	HASH_STREAMPOS spGoto;
	infile->read((char*)&spGoto, LoadedBytes);
	infile->read((char*)numberItems, LoadedBytes);

	size_t offsetRefStrPos;

	// Read all sizes per reference
	offsetRefStrPos = destSizes->size();
	destSizes->resize(offsetRefStrPos + (*numberItems));
	infile->read((char*)(destSizes->data() + (offsetRefStrPos)), LoadedBytes * (*numberItems));

	// Save current position
	Enum::LazyData newVal;
	newVal.StartPosition = infile->tellg();
	newVal.HashmapID = hashmapID;
	newVal.BytesToReadLength = BytesToReadData;
	dest->push_back(move(newVal));


	// Read all streampositions per reference
	offsetRefStrPos = destReferenceStreamPos->size();
	destReferenceStreamPos->resize(offsetRefStrPos + (*numberItems));
	infile->read((char*)(destReferenceStreamPos->data() + (offsetRefStrPos)), LoadedBytes * (*numberItems));

	//  Reset position to where we were at start of this method
	infile->seekg(spGoto);

	return true;
}

