#ifndef SCRUM_BOARD_H
#define SCRUM_BOARD_H

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// один разработчик на скрам доске
struct Developer {
    int id;
    std::string name;
};

// возможные статусы задач на скрам доске
enum class TaskStatus {
    Assigned,
    InProgress,
    Blocked,
    Done
};

// одна задача на скрам доске
struct Task {
    int id;
    std::string title;
    int developerId;
    std::optional<TaskStatus> status;
};

// центральный класс модели данных проекта, представляющий одну скрам доску
class ScrumBoard {
    // внутренние поля класса
    private:
        std::string name;
        std::vector<Developer> developers;
        std::vector<Task> tasks;
        int nextDeveloperId = 1;
        int nextTaskId = 1;
        // внутренние методы класса
        bool hasDeveloper(int developerId) const;
        Task* findTask(int taskId);

    // публичные методы класса
    public:
        ScrumBoard() = default;
        explicit ScrumBoard(const std::string& name);

        int addDeveloper(const std::string& name);
        int addTask(const std::string& title);
        bool assignTask(int taskId, int developerId);
        bool changeTaskStatus(int taskId, TaskStatus status);

        bool saveToFile(const std::filesystem::path& path) const;
        bool loadFromFile(const std::filesystem::path& path);

        const std::string& getName() const;
        const std::vector<Developer>& getDevelopers() const;
        const std::vector<Task>& getTasks() const;
};

#endif
