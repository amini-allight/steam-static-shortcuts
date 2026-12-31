#include "shortcuts_file.hpp"

static void convertImageFormats(const filesystem::path& path)
{
    for (const filesystem::directory_entry& entry : filesystem::directory_iterator(path))
    {
        filesystem::path outPath = path / (entry.path().stem().string() + ".png");

        if (entry.path().extension() != ".png" && !filesystem::exists(outPath))
        {
            system(format("magick \"%s\" \"%s\"",
                (entry.path().string() + (toLower(entry.path().extension()) == ".ico" ? "[-1]" : "")).c_str(),
                outPath.c_str()
            ).c_str());
        }
    }
}

int main(int argc, char** argv)
{
    if (argc < 2 || argc > 3 || (argc == 3 && string(argv[2]) != "convert-images"))
    {
        cerr << "usage: " << argv[0] << " config-path [convert-images]" << endl;
        return 1;
    }

    filesystem::path configPath = argv[1];

    if (!filesystem::exists(configPath))
    {
        cerr << "config directory '" << configPath.string() << "' not found" << endl;
        return 1;
    }

    if (!filesystem::exists(configPath / definitionsPath))
    {
        cerr << "config file '" << (configPath / definitionsPath).string() << "' not found" << endl;
        return 1;
    }

    if (!getenv("HOME"))
    {
        cerr << "environment variable 'HOME' is not defined, this shouldn't happen" << endl;
        return 1;
    }

    if (!getenv("STEAM_USER_ID"))
    {
        cerr << "environment variable 'STEAM_USER_ID' must be defined" << endl;
        return 1;
    }

    if (!getenv("STEAM_INSTALL_PATH"))
    {
        cerr << "environment variable 'STEAM_INSTALL_PATH' is not defined, Steam install path will be assumed to be '" << steamInstallPath().string() << "'" << endl;
    }

    if (!filesystem::exists(steamInstallPath()))
    {
        cerr << "Steam install directory '" << steamInstallPath().string() << "' not found" << endl;
        return 1;
    }

    if (!filesystem::exists(steamConfigPath()))
    {
        cerr << "Steam user config directory '" << steamConfigPath().string() << "' not found" << endl;
        return 1;
    }

    YAML::Node root;

    try
    {
        root = YAML::LoadFile(configPath / definitionsPath);
    }
    catch (const exception& e)
    {
        cerr << "failed to parse config file '" << (configPath / definitionsPath).string() << "': " << e.what() << endl;
    }

    vector<Game> games;

    for (const YAML::Node& game : root)
    {
        games.push_back(Game::fromYaml(game));
    }

    ShortcutsFile file;

    if (filesystem::exists(steamConfigPath() / "shortcuts.vdf"))
    {
        size_t index = 0;

        file = ShortcutsFile::fromVdf(getFile(steamConfigPath() / "shortcuts.vdf"), &index);
    }

    int nextIndex = -1;
    set<unsigned> appIds;

    for (const auto& [ index, shortcut ] : file.shortcuts)
    {
        nextIndex = max(nextIndex, index);
        appIds.insert(shortcut.appid);
    }

    nextIndex++;

    map<string, int> gameIdToAppId;

    for (const Game& game : games)
    {
        if (game.reskin())
        {
            cout << "updating official app '" << game.appId << "' with artwork labeled '" << game.id << "'" << endl;
            gameIdToAppId[game.id] = game.appId;
            continue;
        }

        bool foundExisting = false;

        for (auto& [ index, shortcut ] : file.shortcuts)
        {
            if (shortcut.AppName != game.name)
            {
                continue;
            }

            cout << "updating existing entry for '" << game.name << "'" << endl;

            shortcut.update(game, configPath, appIds);

            foundExisting = true;
            gameIdToAppId[game.id] = shortcut.appid;
            break;
        }

        if (foundExisting)
        {
            continue;
        }

        cout << "creating new entry for '" << game.name << "'" << endl;

        Shortcut shortcut(game, configPath, appIds);

        file.shortcuts[nextIndex++] = shortcut;
        gameIdToAppId[game.id] = shortcut.appid;
    }

    if (argc == 3)
    {
        convertImageFormats(configPath / heroPath);
        convertImageFormats(configPath / gridPath);
        convertImageFormats(configPath / logoPath);
        convertImageFormats(configPath / iconPath);
        convertImageFormats(configPath / widePath);
    }

    if (!filesystem::exists(steamGridPath()))
    {
        filesystem::create_directory(steamGridPath());
    }

    for (const auto& [ gameId, appId ] : gameIdToAppId)
    {
        if (filesystem::path path = heroInputPath(configPath, gameId); filesystem::exists(path))
        {
            filesystem::copy(path, heroOutputPath(appId), filesystem::copy_options::overwrite_existing);
        }
        else
        {
            cerr << "hero for '" << gameId << "' is missing" << endl;
        }

        if (filesystem::path path = gridInputPath(configPath, gameId); filesystem::exists(path))
        {
            filesystem::copy(path, gridOutputPath(appId), filesystem::copy_options::overwrite_existing);
        }
        else
        {
            cerr << "grid for '" << gameId << "' is missing" << endl;
        }

        if (filesystem::path path = wideInputPath(configPath, gameId); filesystem::exists(path))
        {
            filesystem::copy(path, wideOutputPath(appId), filesystem::copy_options::overwrite_existing);
        }
        else
        {
            cerr << "wide for '" << gameId << "' is missing" << endl;
        }

        if (filesystem::path path = logoInputPath(configPath, gameId); filesystem::exists(path))
        {
            filesystem::copy(path, logoOutputPath(appId), filesystem::copy_options::overwrite_existing);
        }
        else
        {
            cerr << "logo for '" << gameId << "' is missing" << endl;
        }
    }

    setFile(steamConfigPath() / "shortcuts.vdf", file.toVdf());

    return 0;
}
