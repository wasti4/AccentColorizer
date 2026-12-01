#pragma once

#include <optional>
#include <string_view>
#include <vector>

enum class RunMode { Watch, ApplyOnce, Restore, Check, Help };

struct CommandOptions
{
    RunMode mode = RunMode::Watch;
    bool progress = false;
};

inline std::optional<CommandOptions> ParseCommandOptions(const std::vector<std::wstring_view>& args)
{
    CommandOptions options;
    for (const auto arg : args)
    {
        if (arg == L"--progress" && !options.progress)
        {
            options.progress = true;
            continue;
        }
        if (options.mode != RunMode::Watch)
            return std::nullopt;

        if (arg == L"--apply-once")
            options.mode = RunMode::ApplyOnce;
        else if (arg == L"--restore")
            options.mode = RunMode::Restore;
        else if (arg == L"--check")
            options.mode = RunMode::Check;
        else if (arg == L"--help" || arg == L"-h")
            options.mode = RunMode::Help;
        else
            return std::nullopt;
    }

    if (options.progress && options.mode != RunMode::Watch && options.mode != RunMode::ApplyOnce)
        return std::nullopt;
    return options;
}
