#pragma OPENCL EXTENSION cl_khr_fp64 : enable

#define LOCAL_DATA_rowhit_SIZE 6000 // Same as the maximum query length used by the host for OpenCL

__kernel void  GetHighestMatrixScore(__global const char* seqQuerys,
	__global const unsigned int* seqLengthQuery,
	__global const unsigned int* seqStartingPointsQuerys,
	__global float* Scores,
	__global const unsigned int* ConsiderThreshold,
	__global const unsigned int* seqNumAgainstPerQuery, __global const unsigned int* seqPosAgainstPerQuery,
	__global const unsigned int* referenceHashPositionListsPerQuery, __global const unsigned int* referenceHashPositionListsSizesPerQuery,
	__global const unsigned int* referenceHashRefPositionsPerQuery,
	__global const unsigned int* referenceHashRefPositionsPerQuery_LastPositionInRange,
	__global const unsigned int* referenceHashQueryPositionsPerQuery,
	__global const unsigned int* referenceHashQueryPositionsPerQuery_LastPositionInRange,

	__global const unsigned int* referenceCharsPerHash_Size,
	__global const char* referenceCharsPerHash_Head,
	__global const char* referenceCharsPerHash_Tail,
	__global const unsigned int* referenceCharsPerHash_Head_Size,
	__global const unsigned int* referenceCharsPerHash_Tail_Size)
{

	const ulong CONSTANT_THRESHOLD = (*ConsiderThreshold);

	const ulong queryID = get_global_id(0);
	const ulong threadID = get_global_id(1);
	const ulong scoreID = (queryID * get_global_size(1)) + threadID;


	//// Thread gate, because we run 1 thread per 'against' sequence and the longest list of 'against' sequences sets the number of threads for each query
	if (threadID >= seqNumAgainstPerQuery[queryID])
		return;



	ulong hashmapPositionsList = *(referenceHashPositionListsPerQuery + seqPosAgainstPerQuery[queryID] + threadID);
	ulong hashmapPositionsListSize = *(referenceHashPositionListsSizesPerQuery + seqPosAgainstPerQuery[queryID] + threadID);



	const ulong querySize = seqLengthQuery[queryID];

	if (querySize < CONSTANT_THRESHOLD)
		return;



	// To remember which nucleotide hit against a reference nucleotide
	bool rowHitCurrent[LOCAL_DATA_rowhit_SIZE]; // using local mem saves 1000 mb with 2000 sequences of global memory. This way we can upscale the number of sequences drasticly
	for (ulong i = 0; i < querySize; i++)
		rowHitCurrent[i] = false;



	__global const char* dataQuery = seqQuerys + seqStartingPointsQuerys[queryID];

	ulong diagonalRepeatedTotalScore = 0; // diagnonalScoreHighest_RepeatedTotalScore_RC[2]
	ulong diagonalTotalConcidered = 0; // diagnonalScoreHighest_RepeatedTotalScore_RC[4]



	for (ulong cHashmapPositionsList = 0; cHashmapPositionsList < hashmapPositionsListSize; cHashmapPositionsList++)
	{

		ulong rowStart = *(referenceHashQueryPositionsPerQuery + hashmapPositionsList + cHashmapPositionsList);
		ulong rowEnd = *(referenceHashQueryPositionsPerQuery_LastPositionInRange + hashmapPositionsList + cHashmapPositionsList);
		ulong row = rowEnd;
		ulong cntReferencePos = *(referenceHashRefPositionsPerQuery_LastPositionInRange + hashmapPositionsList + cHashmapPositionsList);


		// prevent miscalculations
		if (rowStart > rowEnd)
			continue;



		// The middle part
		ulong numHashMatch = rowEnd - rowStart; // This range has been found as 1 succesive region of hashes in the hashmap



		// The right part
		__global const unsigned int* refSize = (referenceCharsPerHash_Size + hashmapPositionsList + cHashmapPositionsList);
		__global const unsigned int* tailSize = (referenceCharsPerHash_Tail_Size + hashmapPositionsList + cHashmapPositionsList);
		ulong index = 0;

		__global const char* rightPartReferenceStart = (referenceCharsPerHash_Tail + (hashmapPositionsList * CONSTANT_THRESHOLD) + (cHashmapPositionsList * CONSTANT_THRESHOLD));
		__global const char* leftPartReferenceStart = (referenceCharsPerHash_Head + (hashmapPositionsList * CONSTANT_THRESHOLD) + (cHashmapPositionsList * CONSTANT_THRESHOLD));



		while (true)
		{
			if (row >= querySize || cntReferencePos >= *refSize || index >= *tailSize)
				break;

			if (*(dataQuery + row) != *(rightPartReferenceStart + index))
			{
				break;
			}

			index++;
			row++;
			cntReferencePos++;
		}


		ulong numMatched = index;


		// The left part

		ulong numMatchedReverse = 0;

		if (rowStart > 0)
		{
			row = rowStart - 1;

			cntReferencePos = *(referenceHashRefPositionsPerQuery + hashmapPositionsList + cHashmapPositionsList);

			ulong rowReverse = 1;

			__global const unsigned int* headSize = (referenceCharsPerHash_Head_Size + hashmapPositionsList + cHashmapPositionsList);



			if (*headSize > 0)
			{
				index = (*headSize) - 1;


				while (true)
				{

					if (*(dataQuery + row) != *(leftPartReferenceStart + index))
					{
						numMatchedReverse += rowReverse - 1;
						break;
					}

					if (row == 0 || cntReferencePos == 0 || index == 0)
					{
						numMatchedReverse += rowReverse;
						break;
					}

					cntReferencePos--;
					row--;
					index--;

					rowReverse++;
				}
			}
		}


		// Sum up
		ulong totalMatched = numMatched + numMatchedReverse + numHashMatch;
		if (totalMatched >= CONSTANT_THRESHOLD)
		{
			// from rowStart till end
			diagonalTotalConcidered += totalMatched;
			for (ulong i = rowStart - numMatchedReverse; i < rowStart - numMatchedReverse + totalMatched; i++)
				rowHitCurrent[i] = true;
			diagonalRepeatedTotalScore += (totalMatched * (totalMatched + 1)) / 2;
		}

	}



	// Save score
	if (diagonalTotalConcidered > 0)
	{

		ulong rowHitsFlat = 0;
		for (ulong i = 0; i < querySize; i++)
			if (rowHitCurrent[i])
				rowHitsFlat++;

		float percentageMatch = (100.0 / (float)querySize) * (float)rowHitsFlat;

		float score = (float)diagonalRepeatedTotalScore / (float)diagonalTotalConcidered;
		Scores[scoreID] = ((score / 100.0) * percentageMatch); // The relative score is calculated by the host, same as for the CPU
	}
	else
	{
		Scores[scoreID] = -2;
	}

}
