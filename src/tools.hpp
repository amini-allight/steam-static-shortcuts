#pragma once

#include "constants.hpp"

static string getFile(const filesystem::path& path)
{
    ifstream file(path);

    if (!file.good())
    {
        throw runtime_error("file '" + path.string() + "' not found");
    }

    return string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
}

static void setFile(const filesystem::path& path, const string& data)
{
    ofstream file(path);

    file << data;
}

static filesystem::path steamInstallPath()
{
    const char* steamInstallPathOverride = getenv("STEAM_INSTALL_PATH");

    filesystem::path steamInstallPath;

    if (steamInstallPathOverride)
    {
        steamInstallPath = steamInstallPathOverride;
    }
    else
    {
        steamInstallPath = filesystem::path(getenv("HOME")) / ".local/share/Steam";
    }

    return steamInstallPath;
}

static filesystem::path steamConfigPath()
{
    return steamInstallPath() / "userdata" / string(getenv("STEAM_USER_ID")) / "config";
}

static filesystem::path steamGridPath()
{
    return steamConfigPath() / "grid";
}

static filesystem::path iconInputPath(const filesystem::path& configPath, const string& id)
{
    return filesystem::absolute(configPath) / iconPath / (id + ".png");
}

static filesystem::path heroInputPath(const filesystem::path& configPath, const string& id)
{
    return filesystem::absolute(configPath) / heroPath / (id + ".png");
}

static filesystem::path gridInputPath(const filesystem::path& configPath, const string& id)
{
    return filesystem::absolute(configPath) / gridPath / (id + ".png");
}

static filesystem::path wideInputPath(const filesystem::path& configPath, const string& id)
{
    return filesystem::absolute(configPath) / widePath / (id + ".png");
}

static filesystem::path logoInputPath(const filesystem::path& configPath, const string& id)
{
    return filesystem::absolute(configPath) / logoPath / (id + ".png");
}

static filesystem::path heroOutputPath(unsigned appId)
{
    return steamGridPath() / (to_string(appId) + "_hero.png");
}

static filesystem::path logoOutputPath(unsigned appId)
{
    return steamGridPath() / (to_string(appId) + "_logo.png");
}

static filesystem::path gridOutputPath(unsigned appId)
{
    return steamGridPath() / (to_string(appId) + "p.png");
}

static filesystem::path wideOutputPath(unsigned appId)
{
    return steamGridPath() / (to_string(appId) + ".png");
}

template<typename... Args>
string format(const char* format, Args... args)
{
    int size = snprintf(nullptr, 0, format, args...) + 1;

    char* buffer = new char[size];

    snprintf(buffer, size, format, args...);

    string result(buffer);

    delete[] buffer;

    return result;
}

static string toLower(string s)
{
    for (char& c : s)
    {
        c = tolower(c);
    }

    return s;
}
