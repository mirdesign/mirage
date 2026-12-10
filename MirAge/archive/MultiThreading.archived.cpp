// Archived code from MirAge/MultiThreading.cpp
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
// bool MultiThreading::IsGPUActive(int GPUID)
// Origin: MirAge/MultiThreading.cpp, lines 118-130 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/MultiThreading.cpp#L118-L130
// Declaration: MirAge/MultiThreading.h, line 46
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/MultiThreading.h#L46
//     bool IsGPUActive(int GPUID);
// ============================================================================
bool MultiThreading::IsGPUActive(int GPUID)
{
	if (!GPUsActive_NumberSet)
		throw runtime_error("GPUsActive array not set. Use SetGPUActive_NumberOfGPUs before using this method!");
	if (!(GPUID < GPUsActive_numberOfGPUs))
		throw runtime_error("GPUsActive array to small. Use SetGPUActive_NumberOfGPUs before using this method!");
	bool retVal = false;
	mutGPUsActive.lock();
	retVal = *(GPUsActive + GPUID);
	mutGPUsActive.unlock();

	return retVal;
}
