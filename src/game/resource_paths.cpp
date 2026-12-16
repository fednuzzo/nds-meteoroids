#include "resource_paths.h"

std::filesystem::path resourceDirectory(const std::filesystem::path& executableDirectory)
{
    // "…/Contents/MacOS/" and "…/Contents/MacOS" are the same folder.
    std::filesystem::path folder = executableDirectory;
    if (!folder.empty() && !folder.has_filename()) {
        folder = folder.parent_path();
    }
    const std::filesystem::path contents = folder.parent_path();
    if (folder.filename() == "MacOS" && contents.filename() == "Contents") {
        return contents / "Resources";
    }
    return executableDirectory;
}
