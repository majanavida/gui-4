#include "BoardFiles.h"

#include <ftxui.hpp>


enum class Page {
    Main, Board, Create, Developer, Task, Load,
    AssignTask, AssignDeveloper, StatusTask, StatusValue
};

const std::vector<std::string> commands = {
    "Создать пустую доску", "Посмотреть доску", "Добавить разработчика",
    "Добавить задачу", "Назначить исполнителя", "Изменить статус задачи",
    "Сохранить доску", "Загрузить доску", "Выйти"
};

std::string taskLabel(const Task& task) {
    return "#" + std::to_string(task.id) + " " + task.title;
}

void addSection(const ScrumBoard& board, std::vector<std::string>& rows,
                const std::string& title, std::optional<TaskStatus> status) {
    rows.push_back(title);
    bool empty = true;
    for (const Task& task : board.getTasks()) {
        if (task.status != status) {
            continue;
        }
        std::string row = "  " + taskLabel(task);
        const Developer* developer = board.findDeveloper(task.developerId);
        if (developer != nullptr) {
            row += " — " + developer->name;
        }
        rows.push_back(row);
        empty = false;
    }
    if (empty) {
        rows.push_back("  (нет задач)");
    }
}

std::vector<std::string> boardRows(const ScrumBoard& board) {
    std::vector<std::string> rows;

    addSection(board, rows, "Backlog", std::nullopt);
    for (const StatusName& entry : statusNames) {
        addSection(board, rows, entry.name, entry.status);
    }
    return rows;
}


int main() {
    ScrumBoard board;
    std::filesystem::path boardPath;
    ftxui::App screen = ftxui::App::Fullscreen();

    Page page = Page::Main;
    int tab = 0;
    int selected = 0;
    int focused = 0;
    int mainSelection = 0;
    int taskId = 0;

    std::string heading;
    std::string message;
    std::string inputText;
    std::vector<std::string> choices = commands;
    std::vector<int> taskIds;
    std::vector<SavedBoard> savedBoards;

    auto showList = [&](Page next, const std::string& title, const std::vector<std::string>& items) {
        page = next;
        tab = 0;
        if (next == Page::Main) {
            selected = mainSelection;
        } else {
            selected = 0;
        }
        focused = selected;
        heading = title;
        message.clear();
        choices = items;
    };

    auto showMain = [&](const std::string& result = "") {
        showList(Page::Main, "", commands);
        message = result;
    };

    auto showInput = [&](Page next, const std::string& title) {
        page = next;
        tab = 1;
        heading = title;
        inputText.clear();
        message.clear();
    };

    auto showTasks = [&](Page next) {
        const bool showAssigned = next == Page::StatusTask;
        std::vector<std::string> items;
        taskIds.clear();
        for (const Task& task : board.getTasks()) {
            if (!showAssigned && task.status.has_value()) {
                continue;
            }
            if (showAssigned && !task.status.has_value()) {
                continue;
            }
            items.push_back(taskLabel(task));
            if (showAssigned) {
                items.back() += " — " + statusName(task.status.value());
            }
            taskIds.push_back(task.id);
        }

        if (items.empty()) {
            showMain(showAssigned ? "Нет назначенных задач." : "В Backlog нет задач.");
            return;
        }
        showList(next, showAssigned ? "Назначенные задачи" : "Задачи из Backlog", items);
    };

    auto runCommand = [&] {
        mainSelection = selected;
        switch (selected) {
            case 0: showInput(Page::Create, "Название доски"); break;
            case 1: showList(Page::Board, "Задачи доски", boardRows(board)); break;
            case 2: showInput(Page::Developer, "Имя разработчика"); break;
            case 3: showInput(Page::Task, "Название задачи"); break;
            case 4:
                if (board.getDevelopers().empty()) {
                    showMain("Сначала добавьте разработчика.");
                } else {
                    showTasks(Page::AssignTask);
                }
                break;
            case 5: showTasks(Page::StatusTask); break;
            case 6: {
                const std::string error = saveBoard(board, boardPath);
                if (error.empty()) {
                    showMain("Доска сохранена в " + boardPath.u8string() + ".");
                } else {
                    showMain(error);
                }
                break;
            }
            case 7: {
                savedBoards = findSavedBoards();
                if (savedBoards.empty()) {
                    showMain("Нет сохранённых досок.");
                    break;
                }
                std::vector<std::string> names;
                for (const SavedBoard& saved : savedBoards) {
                    names.push_back(saved.name);
                }
                showList(Page::Load, "Сохранённые доски", names);
                break;
            }
            case 8: screen.Exit(); break;
        }
    };

    auto submitInput = [&] {
        switch (page) {
            case Page::Create:
                if (isBlank(inputText)) {
                    message = "Введите название доски.";
                } else {
                    board = ScrumBoard(inputText);
                    boardPath.clear();
                    showMain("Создана доска «" + board.getName() + "».");
                }
                break;
            case Page::Developer: {
                const int id = board.addDeveloper(inputText);
                if (id == 0) {
                    message = "Введите имя разработчика.";
                } else {
                    showMain("Добавлен разработчик #" + std::to_string(id) + ".");
                }
                break;
            }
            case Page::Task: {
                const int id = board.addTask(inputText);
                if (id == 0) {
                    message = "Введите название задачи.";
                } else {
                    showMain("Добавлена задача #" + std::to_string(id) + " в Backlog.");
                }
                break;
            }
            default: break;
        }
    };

    auto submitMenu = [&] {
        switch (page) {
            case Page::Main:
                runCommand();
                break;
            case Page::Board:
                showMain();
                break;
            case Page::Load: {
                const SavedBoard& saved = savedBoards[selected];
                board.loadFromFile(saved.path);
                boardPath = saved.path;
                showMain("Загружена доска «" + boardName(board, boardPath) + "».");
                break;
            }
            case Page::AssignTask: {
                taskId = taskIds[selected];
                std::vector<std::string> developers;
                for (const Developer& developer : board.getDevelopers()) {
                    developers.push_back("#" + std::to_string(developer.id) + " " + developer.name);
                }
                showList(Page::AssignDeveloper, "Выберите исполнителя", developers);
                break;
            }
            case Page::AssignDeveloper: {
                const int developerId = board.getDevelopers()[selected].id;
                bool assigned = board.assignTask(taskId, developerId);
                if (assigned) {
                    showMain("Задача назначена.");
                } else {
                    showMain("Не удалось назначить задачу.");
                }
                break;
            }
            case Page::StatusTask: {
                taskId = taskIds[selected];
                std::vector<std::string> statuses;
                for (const StatusName& entry : statusNames) {
                    statuses.push_back(entry.name);
                }
                showList(Page::StatusValue, "Новый статус", statuses);
                break;
            }
            case Page::StatusValue: {
                TaskStatus status = statusNames[selected].status;
                bool changed = board.changeTaskStatus(taskId, status);
                if (changed) {
                    showMain("Статус изменён.");
                } else {
                    showMain("Не удалось изменить статус.");
                }
                break;
            }
            default: break;
        }
    };

    using namespace ftxui;

    MenuOption menuOptions;
    menuOptions.focused_entry = &focused;
    menuOptions.on_enter = submitMenu;

    InputOption inputOptions;
    inputOptions.multiline = false;
    inputOptions.on_enter = submitInput;

    Component menu = Menu(&choices, &selected, menuOptions);
    Component input = Input(&inputText, "", inputOptions);

    Component panels = Container::Tab({menu, input}, &tab);
    Component view = Renderer(panels, [&] {
        std::string name = boardName(board, boardPath);

        Elements content;
        content.push_back(text("Scrum-доска") | bold);
        content.push_back(text("Текущая доска — " + name));
        content.push_back(separator());
        if (!heading.empty()) {
            content.push_back(text(heading) | bold);
        }
        if (tab == 1) {
            content.push_back(input->Render() | border);
            content.push_back(filler());
        } else {
            content.push_back(menu->Render() | vscroll_indicator | frame | flex);
        }
        if (!message.empty()) {
            content.push_back(text(message));
        }
        content.push_back(separator());
        std::string help = tab == 1 ? "Enter — подтвердить" : "↑↓ — выбрать  ·  Enter — подтвердить";
        if (page != Page::Main) {
            help += "  ·  Esc — назад";
        }
        content.push_back(text(help) | dim);
        return vbox(content) | border;
    });

    view |= CatchEvent([&](Event event) {
        if (event == Event::Escape && page != Page::Main) {
            showMain();
            return true;
        }
        return tab == 0 && event != Event::ArrowUp && event != Event::ArrowDown && event != Event::Return;
    });

    screen.Loop(view);
}
