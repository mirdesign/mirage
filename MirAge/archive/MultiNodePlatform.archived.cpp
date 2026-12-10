// Archived code from MirAge/MultiNodePlatform.cpp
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
// void MultiNodePlatform::SummarizePercentageOfAllNodes()
// Origin: MirAge/MultiNodePlatform.cpp, lines 348-417 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/MultiNodePlatform.cpp#L348-L417
// Declaration: MirAge/MultiNodePlatform.h, line 69
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/MultiNodePlatform.h#L69
//     void SummarizePercentageOfAllNodes();
// ============================================================================
///
/// Calculate overall percentage scores using the final data file
///
void MultiNodePlatform::SummarizePercentageOfAllNodes()
{
	cout << "[" << Node_Current_Index << "] Calculate percentages of all log files from all " << Node_Total << " nodes..." << endl;
	cout << "[" << Node_Current_Index << "] Get data from: " << GetLogFilePath(this->LOG_FILE_APPEND_PATH_FINAL) << endl;

	vector<string> fileContent = GetFileContent(GetLogFilePath(this->LOG_FILE_APPEND_PATH_FINAL));
	vector<string> InFile;
	vector<int> counts;

	for (string &refFound : fileContent)
	{
		string headerName = GetHeaderNameFromLogFileLine(refFound);

		bool bFound(false);
		int index = 0;
		for (string &refInFile : InFile)
		{
			if (headerName == refInFile)
			{
				bFound = true;
				break;
			}
			index++;
		}

		if (!bFound)
		{
			InFile.push_back(headerName);
			counts.push_back(1);
		}
		else
		{
			counts[index] = counts[index] + 1;
		}
	}

	cout << "[" << Node_Current_Index << "] Calculate percentage and write data to: " << GetLogFilePath(this->LOG_FILE_APPEND_PATH_PERCENTAGE_OVERVIEW) << endl;

	try
	{
		ofstream outfile;
		while (!outfile.is_open())
		{
			outfile.open(GetLogFilePath(this->LOG_FILE_APPEND_PATH_PERCENTAGE_OVERVIEW));
			this_thread::sleep_for(chrono::milliseconds(MultiNodePlatform_WaitingAllNodesReady_OpenFileTimeoutSleep));
		}

		int index = 0;
		for (string &refInFile : InFile)
		{
			double percentage = (100.0 / fileContent.size()) * counts[index];
			outfile << refInFile;
			outfile << Log_Seperator;
			outfile << percentage;
			outfile << "%";
			outfile << endl;
			index++;
		}

		outfile.close();
	}
	catch (exception ex)
	{
		display->logWarningMessage << "[" << Node_Current_Index << "] Failed to write 'node ready' file: " << GetLogFilePath(this->LOG_FILE_APPEND_PATH_PERCENTAGE_OVERVIEW) << endl;
		display->FlushWarning();
	}
}
