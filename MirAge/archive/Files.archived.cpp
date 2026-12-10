// Archived code from MirAge/Files.cpp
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
// bool Files::folder_exist(char *folderName)
// Origin: MirAge/Files.cpp, lines 14-26 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Files.cpp#L14-L26
// Declaration: MirAge/Files.h, line 37
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Files.h#L37
//     bool folder_exist(char *folderName);
// ============================================================================
///
/// Checks whether a folder exists by using the stat function to retrieve information about the specified path.
///
bool Files::folder_exist(char *folderName)
{
	struct stat info;

	if (stat(folderName, &info) == 0)
		if (info.st_mode & S_IFDIR)
			return true;

	return false;
}

// ============================================================================
// const string Files::GetFileExtention(char *fileName)
// Origin: MirAge/Files.cpp, lines 61-73 (commit 9c82353)
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Files.cpp#L61-L73
// Declaration: MirAge/Files.h, line 32
// https://github.com/mirdesign/mirage/blob/9c8235306a19728780d9f084143ea0478e011c5e/MirAge/Files.h#L32
//     const string GetFileExtention(char *fileName);
// ============================================================================
///
/// Return the file extension of the given file name. If the file does not exist, an error is raised.
///
const string Files::GetFileExtention(char *fileName)
{
	if (!file_exist(fileName))
		fileNotExistError(fileName, "Could not get file extention.");

	char *ext = strrchr(fileName, '.');
	if (ext == NULL)
		return "";
	return string(ext);
}
