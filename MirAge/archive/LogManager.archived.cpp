// Archived code from MirAge/LogManager.cpp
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
// void LogManager::ClearFile()
// Origin: MirAge/LogManager.cpp, lines 55-80 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L55-L80
// Declaration: MirAge/LogManager.h, line 49
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L49
//     void ClearFile();
// ============================================================================
///
/// Clear content of the current logfile
///
void LogManager::ClearFile()
{
	if (IsDisabled())
		return;
	mutexLogObject.lock();

	out.close();
	out.open(logFile, ios::trunc);
	out.imbue(locale(""));

	if (!out.is_open())
	{
		cerr << "\nERROR with file destination:[" << logFile << "]" << endl;
		for (int i = 0; i < 5; i++)
		{
			cerr << "********************************************************" << endl;
		}
		cerr << "******************PROGRAM TERMINATED********************\n";
		exit(1);
	}
	mutexLogObject.unlock();

}

// ============================================================================
// void LogManager::LogLine(int LogMessage)
// Origin: MirAge/LogManager.cpp, lines 90-96 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L90-L96
// Declaration: MirAge/LogManager.h, line 46
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L46
//     void LogLine(int LogMessage);
// ============================================================================
///
/// Log line
///
void LogManager::LogLine(int LogMessage)
{
	this->Log(LogMessage, true);
}

// ============================================================================
// void LogManager::LogLine(float LogMessage)
// Origin: MirAge/LogManager.cpp, lines 98-104 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L98-L104
// Declaration: MirAge/LogManager.h, line 47
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L47
//     void LogLine(float LogMessage);
// ============================================================================
///
/// Log line
///
void LogManager::LogLine(float LogMessage)
{
	this->Log(LogMessage, true);
}

// ============================================================================
// void LogManager::LogLine(double LogMessage)
// Origin: MirAge/LogManager.cpp, lines 106-112 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L106-L112
// Declaration: MirAge/LogManager.h, line 48
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L48
//     void LogLine(double LogMessage);
// ============================================================================
///
/// Log line
///
void LogManager::LogLine(double LogMessage)
{
	this->Log(LogMessage, true);
}

// ============================================================================
// void LogManager::LogObject(T* logMessage, size_t size, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 166-212 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L166-L212
// Declaration: MirAge/LogManager.h, line 33
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L33
//     template<typename T>
//     void LogObject(T* logMessage, size_t size, bool newLine);
// ============================================================================
///
/// Log message
///
template<typename T>
void LogManager::LogObject(T* logMessage, size_t size, bool newLine)
{
	// Do not continue if current logmanager is disabled
	if (IsDisabled())
		return;
	mutexLogObject.lock();

	if (buffered)
	{
		// Store message in buffer
		if (newLine)
			bufferStream << logMessage << endl;
		else
			bufferStream << logMessage;
	}
	else
	{
		// Save message to stream
		int retryCount = 0;
		int retryMax = 100;
		bool logSucces(false);
		while (!logSucces)
		{
			retryCount++;
			try
			{
				out.write(logMessage, size);
				if (newLine)
					out << endl;

				logSucces = true;
			}
			catch (exception e) {
				if (retryCount >= retryMax)
				{
					mutexLogObject.unlock();
					throw e;
				}
			}
		}
	}
	mutexLogObject.unlock();
}

// ============================================================================
// void LogManager::Log(char* LogMessage, size_t size, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 228-234 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L228-L234
// Declaration: MirAge/LogManager.h, line 58
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L58
//     void Log(char* LogMessage, size_t size, bool newLine = false);
// ============================================================================
///
/// Log message
///
void LogManager::Log(char* LogMessage, size_t size, bool newLine)
{
	LogObject(LogMessage, size, newLine);
}

// ============================================================================
// void LogManager::Log(char LogMessage, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 236-244 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L236-L244
// Declaration: MirAge/LogManager.h, line 52
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L52
//     void Log(char LogMessage, bool newLine = false);
// ============================================================================
///
/// Log message
///
void LogManager::Log(char LogMessage, bool newLine)
{
	string s(1, LogMessage);

	LogObject(s, newLine);
}

// ============================================================================
// void LogManager::Log(uint32_t LogMessage, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 247-253 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L247-L253
// Declaration: MirAge/LogManager.h, line 53
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L53
//     void Log(uint32_t LogMessage, bool newLine = false);
// ============================================================================
///
/// Log message
///
void LogManager::Log(uint32_t LogMessage, bool newLine)
{
	LogObject(LogMessage, newLine);
}

// ============================================================================
// void LogManager::Log(uint64_t LogMessage, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 254-260 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L254-L260
// Declaration: MirAge/LogManager.h, line 54
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L54
//     void Log(uint64_t LogMessage, bool newLine = false);
// ============================================================================
///
/// Log message
///
void LogManager::Log(uint64_t LogMessage, bool newLine)
{
	LogObject(LogMessage, newLine);
}

// ============================================================================
// void LogManager::Log(int LogMessage, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 261-267 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L261-L267
// Declaration: MirAge/LogManager.h, line 55
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L55
//     void Log(int LogMessage, bool newLine = false);
// ============================================================================
///
/// Log message
///
void LogManager::Log(int LogMessage, bool newLine)
{
	LogObject(LogMessage, newLine);
}

// ============================================================================
// void LogManager::Log(float LogMessage, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 269-275 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L269-L275
// Declaration: MirAge/LogManager.h, line 56
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L56
//     void Log(float LogMessage, bool newLine = false);
// ============================================================================
///
/// Log message
///
void LogManager::Log(float LogMessage, bool newLine)
{
	out << LogMessage;
}

// ============================================================================
// void LogManager::Log(double LogMessage, bool newLine)
// Origin: MirAge/LogManager.cpp, lines 276-282 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.cpp#L276-L282
// Declaration: MirAge/LogManager.h, line 57
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogManager.h#L57
//     void Log(double LogMessage, bool newLine = false);
// ============================================================================
///
/// Log message
///
void LogManager::Log(double LogMessage, bool newLine)
{
	out << LogMessage;
}
