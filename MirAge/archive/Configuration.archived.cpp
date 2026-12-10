// Archived code from MirAge/Configuration.cpp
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
// unsigned int FileRead(istream & is, vector <char> & buff)
// Origin: MirAge/Configuration.cpp, lines 71-77 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Configuration.cpp#L71-L77
// ============================================================================
///
/// Read the taxonomy file
///
unsigned int FileRead(istream & is, vector <char> & buff) {
	is.read(&buff[0], buff.size());
	return is.gcount();
}
