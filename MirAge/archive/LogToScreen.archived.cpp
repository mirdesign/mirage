// Archived code from MirAge/LogToScreen.cpp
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
// void LogToScreen::Flush()
// Origin: MirAge/LogToScreen.cpp, lines 40-46 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogToScreen.cpp#L40-L46
// Declaration: MirAge/LogToScreen.h, line 28
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/LogToScreen.h#L28
//     void Flush();
// ============================================================================
///
/// Flush stream
///
void LogToScreen::Flush()
{
	cout.flush();
}
