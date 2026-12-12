#include <ctime>
#include <filesystem>

const std::filesystem::path wavPath()
{
    // Prevention of the Integer-Overflow from 2038.
    static_assert(
        8 <= sizeof(std::time_t),
        "CSV timestamps require at least 64-bit time_t"
    );

    const std::filesystem::path dirPath =
        "./apps/wav-renderer/wav-evidences";
    std::filesystem::create_directories(dirPath);

    std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    char timestamp[16]; // "yyyymmdd_hhmmss"
    if (
        local == nullptr
        ||
        std::strftime(
            timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", local
        ) == 0
    ) {
        throw std::runtime_error("Cannot create timestamp");
    }

    std::string wavFileName = std::string(timestamp) + ".wav";
    return dirPath / wavFileName;
}  // wavPath
