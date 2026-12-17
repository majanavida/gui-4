#include "ScrumBoard.h"

#include <algorithm>
#include <fstream>

#include <nlohmann/json.hpp>

using nlohmann::json;

std::string statusName(TaskStatus status) {
    for (const StatusName& entry : statusNames) {
        if (entry.status == status) {
            return entry.name;
        }
    }
    return "";
}

bool isBlank(const std::string& text) {
    return text.find_first_not_of(" \t\n\r\f\v") == std::string::npos;
}

ScrumBoard::ScrumBoard(const std::string& boardName) : name(boardName) {}

int ScrumBoard::addDeveloper(const std::string& name) {
    if (isBlank(name)) {
        return 0;
    }

    Developer developer = {nextDeveloperId, name};
    developers.push_back(developer);
    return nextDeveloperId++;
}

int ScrumBoard::addTask(const std::string& title) {
    if (isBlank(title)) {
        return 0;
    }

    Task task = {nextTaskId, title, 0, std::nullopt};
    tasks.push_back(task);
    return nextTaskId++;
}

Task* ScrumBoard::findTask(int taskId) {
    for (Task& task : tasks) {
        if (task.id == taskId) {
            return &task;
        }
    }
    return nullptr;
}

const Developer* ScrumBoard::findDeveloper(int developerId) const {
    for (const Developer& developer : developers) {
        if (developer.id == developerId) {
            return &developer;
        }
    }
    return nullptr;
}

bool ScrumBoard::assignTask(int taskId, int developerId) {
    Task* task = findTask(taskId);
    if (task == nullptr || task->status.has_value() || findDeveloper(developerId) == nullptr) {
        return false;
    }

    task->developerId = developerId;
    task->status = TaskStatus::Assigned;
    return true;
}

bool ScrumBoard::changeTaskStatus(int taskId, TaskStatus status) {
    Task* task = findTask(taskId);
    if (task == nullptr || !task->status.has_value()) {
        return false;
    }

    task->status = status;
    return true;
}

bool ScrumBoard::saveToFile(const std::filesystem::path& path) const {
    json data;
    data["developers"] = json::array();
    data["tasks"] = json::array();
    if (!name.empty()) {
        data["name"] = name;
    }

    for (const Developer& developer : developers) {
        json item;
        item["id"] = developer.id;
        item["name"] = developer.name;
        data["developers"].push_back(item);
    }

    for (const Task& task : tasks) {
        json item;
        item["id"] = task.id;
        item["title"] = task.title;
        item["developerId"] = task.developerId;

        if (task.status.has_value()) {
            TaskStatus status = task.status.value();
            item["status"] = statusName(status);
        } else {
            item["status"] = nullptr;
        }

        data["tasks"].push_back(item);
    }

    std::string text = data.dump(2);

    std::ofstream file(path);
    file << text << '\n';
    file.close();
    return file.good();
}

void ScrumBoard::loadFromFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    const json data = json::parse(file);

    ScrumBoard board;
    if (data.contains("name")) {
        board.name = data["name"].get<std::string>();
    }

    for (const json& item : data["developers"]) {
        Developer developer;
        developer.id = item["id"].get<int>();
        developer.name = item["name"].get<std::string>();

        board.developers.push_back(developer);
        board.nextDeveloperId = std::max(board.nextDeveloperId, developer.id + 1);
    }

    for (const json& item : data["tasks"]) {
        Task task;
        task.id = item["id"].get<int>();
        task.title = item["title"].get<std::string>();
        task.developerId = item["developerId"].get<int>();

        if (!item["status"].is_null()) {
            std::string label = item["status"].get<std::string>();

            for (const StatusName& entry : statusNames) {
                if (entry.name == label) {
                    task.status = entry.status;
                    break;
                }
            }
        }

        board.tasks.push_back(task);
        board.nextTaskId = std::max(board.nextTaskId, task.id + 1);
    }

    *this = board;
}

const std::string& ScrumBoard::getName() const {
    return name;
}

const std::vector<Developer>& ScrumBoard::getDevelopers() const {
    return developers;
}

const std::vector<Task>& ScrumBoard::getTasks() const {
    return tasks;
}
