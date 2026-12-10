// Archived code from MirAge/Display.cpp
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
// void Display::DisplayFlush()
// Origin: MirAge/Display.cpp, lines 21-24 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Display.cpp#L21-L24
// Declaration: MirAge/Display.h, line 53
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Display.h#L53
//     void DisplayFlush();
// ============================================================================
void Display::DisplayFlush()
{
	logToScreen->Flush();
}

// ============================================================================
// string Display::GetEstimatedTimeMessage(size_t startTime, size_t totalSize, size_t currentSize)
// Origin: MirAge/Display.cpp, lines 751-772 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Display.cpp#L751-L772
// Declaration: MirAge/Display.h, line 77
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Display.h#L77
//     string GetEstimatedTimeMessage(size_t startTime, size_t totalSize, size_t currentSize);
// ============================================================================
string Display::GetEstimatedTimeMessage(size_t startTime, size_t totalSize, size_t currentSize)
{
	string retVal = "";

	// Estimation of time
	double fEstimatedSeconds = GetEstimatedSeconds(startTime, totalSize, currentSize);

	if (fEstimatedSeconds > 0)
	{
		size_t estimatedMinutes = fEstimatedSeconds / 60.0;
		size_t estimatedHours = estimatedMinutes / 60.0;
		size_t estimatedSeconds = fEstimatedSeconds;

		estimatedMinutes -= estimatedHours * 60;
		fEstimatedSeconds -= 60 * estimatedHours * 60;
		fEstimatedSeconds -= estimatedMinutes * 60;

		retVal = " (time estimated: ~" + to_string(fEstimatedSeconds) + "s " + to_string(estimatedMinutes) + "m " + to_string(estimatedHours) + "h) ";
	}

	return retVal;
}
