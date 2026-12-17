#include "BoardFiles.h"

#include <string>

namespace fs = std::filesystem;


const fs::path folder = "boards";

std::string filenameFromTitle(std::string title) {
    const std::string forbidden = "<>:\"/\\|?*";
    for (char& letter : title) {
        if (static_cast<unsigned char>(letter) < 32 || forbidden.find(letter) != std::string::npos) {
            letter = '_';
        }
    }
    return title + ".json";
}


std::string boardName(const ScrumBoard& board, const fs::path& path) {
    std::string name = board.getName();
    if (name.empty()) {
        name = path.stem().u8string();
    }
    if (name.empty()) {
        name = "Без названия";
    }
    return name;
}

std::vector<SavedBoard> findSavedBoards() {
    std::vector<SavedBoard> boards;

    if (!fs::exists(folder)) {
        return boards;
    }

    for (const fs::directory_entry& entry : fs::directory_iterator(folder)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        fs::path path = entry.path();
        if (path.extension() != ".json") {
            continue;
        }

        ScrumBoard board;
        board.loadFromFile(path);

        std::string name = boardName(board, path);
        SavedBoard saved = {path, name};
        boards.push_back(saved);
    }

    return boards;
}

std::string saveBoard(const ScrumBoard& board, fs::path& currentPath) {
    fs::create_directory(folder);

    fs::path path = currentPath;
    if (path.empty()) {
        std::string title = boardName(board, path);
        std::string filename = filenameFromTitle(title);
        path = folder / fs::u8path(filename);

        if (fs::exists(path)) {
            return "Файл с таким именем уже существует.";
        }
    }

    const bool saved = board.saveToFile(path);
    if (!saved) {
        return "Не удалось сохранить доску.";
    }

    currentPath = path;
    return "";
}
