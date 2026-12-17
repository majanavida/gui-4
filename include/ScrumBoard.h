#ifndef SCRUM_BOARD_H
#define SCRUM_BOARD_H

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct Developer {
    int id;
    std::string name;
};

enum class TaskStatus {
    Assigned,
    InProgress,
    Blocked,
    Done
};

struct StatusName {
    TaskStatus status;
    std::string name;
};

const StatusName statusNames[] = {
    {TaskStatus::Assigned, "Assigned"},
    {TaskStatus::InProgress, "InProgress"},
    {TaskStatus::Blocked, "Blocked"},
    {TaskStatus::Done, "Done"}
};

std::string statusName(TaskStatus status);
bool isBlank(const std::string& text);

struct Task {
    int id;
    std::string title;
    int developerId;
    std::optional<TaskStatus> status;
};

class ScrumBoard {
    private:
        std::string name;
        std::vector<Developer> developers;
        std::vector<Task> tasks;
        int nextDeveloperId = 1;
        int nextTaskId = 1;

        Task* findTask(int taskId);

    public:
        explicit ScrumBoard(const std::string& boardName = "");

        int addDeveloper(const std::string& name);
        int addTask(const std::string& title);
        bool assignTask(int taskId, int developerId);
        bool changeTaskStatus(int taskId, TaskStatus status);

        bool saveToFile(const std::filesystem::path& path) const;
        void loadFromFile(const std::filesystem::path& path);

        const Developer* findDeveloper(int developerId) const;
        const std::string& getName() const;
        const std::vector<Developer>& getDevelopers() const;
        const std::vector<Task>& getTasks() const;
};

#endif
