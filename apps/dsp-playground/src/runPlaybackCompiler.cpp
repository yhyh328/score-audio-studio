#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string quoteShellArgument(const std::string& val)
{
#ifdef _WIN32
    return "\"" + val + "\"";
#endif
    std::string res = "'";
    for (const char chr : val) {
        if (chr == '\'') {
            res += "'\\''";
        } else {
            res += chr;
        }
    }
    res += "'";
    return res;
}

}  // namespace

const std::vector<std::uint8_t> runPlaybackCompiler(
    const std::string& jsonScorePath,
    const double sampleRate
) {
    if (sampleRate <= 0.0
        ||
        !std::isfinite(sampleRate)) {
        throw std::invalid_argument(
            "Sample rate must be a positive number: "
            +
            std::to_string(sampleRate)
        );
    }
    const std::string command =
        "node "
        +
        quoteShellArgument(
            PLAYBACK_EMITTER_PATH
        )
        +
        " "
        +
        quoteShellArgument(
            jsonScorePath
        )
        +
        " "
        +
        quoteShellArgument(
            std::to_string(sampleRate)
        );
#ifdef _WIN32
    FILE* process = _popen(
        command.c_str(), "rb"
    );
#else
    FILE* process = popen(
        command.c_str(), "r"
    );
#endif
    if (process == nullptr) {
        throw std::runtime_error(
            "Failed to get playback buffer."
        );
    }
    std::vector<std::uint8_t> buffer;
    std::array<std::uint8_t, 256> chunk;
    while (true) {
        const std::size_t count = std::fread(
            chunk.data(),
            1,
            chunk.size(),
            process
        );
        buffer.insert(
            buffer.end(),
            chunk.begin(),
            chunk.begin() +
                static_cast<std::ptrdiff_t>(count)
        );
        if (count < chunk.size()) {
            if (std::ferror(process) != 0) {
                pclose(process);
                throw std::runtime_error(
                    "Failed to read playback buffer."
                );
            }
            break;
        }
    }
#ifdef _WIN32
    const int status = _pclose(process);
#else
    const int status = pclose(process);
#endif
    if (status != 0) {
        throw std::runtime_error(
            "Playback compiler failed"
        );
    }
    return buffer;
}  // runPlaybackcompiler
