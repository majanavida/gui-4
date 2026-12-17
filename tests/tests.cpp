#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>

#include "ScrumBoard.h"

TEST(ScrumBoardTest, CreatesBoardAndAddsItems) {
    ScrumBoard board;
    EXPECT_TRUE(board.getDevelopers().empty());
    EXPECT_TRUE(board.getTasks().empty());

    EXPECT_EQ(board.addDeveloper("Anna"), 1);
    EXPECT_EQ(board.addTask("Write tests"), 1);
    EXPECT_EQ(board.addDeveloper("Ivan"), 2);
    EXPECT_EQ(board.addTask("Fix bugs"), 2);

    const std::vector<Developer>& developers = board.getDevelopers();
    ASSERT_EQ(developers.size(), 2u);
    EXPECT_EQ(developers[1].id, 2);
    EXPECT_EQ(developers[1].name, "Ivan");

    const std::vector<Task>& tasks = board.getTasks();
    ASSERT_EQ(tasks.size(), 2u);
    EXPECT_EQ(tasks[1].id, 2);
    EXPECT_EQ(tasks[1].title, "Fix bugs");
    EXPECT_EQ(tasks[1].developerId, 0);
    EXPECT_FALSE(tasks[1].status.has_value());
}

TEST(ScrumBoardTest, RejectsBlankInput) {
    ScrumBoard board;
    EXPECT_EQ(board.addDeveloper(""), 0);
    EXPECT_EQ(board.addDeveloper(" \t"), 0);
    EXPECT_EQ(board.addTask(""), 0);
    EXPECT_EQ(board.addTask(" \t"), 0);
    EXPECT_TRUE(board.getDevelopers().empty());
    EXPECT_TRUE(board.getTasks().empty());

    EXPECT_EQ(board.addDeveloper("Anna"), 1);
    EXPECT_EQ(board.addTask("Write tests"), 1);
}

TEST(ScrumBoardTest, AssignsTaskAndChangesStatus) {
    ScrumBoard board;
    board.addDeveloper("Anna");
    int developerId = board.addDeveloper("Ivan");
    int taskId = board.addTask("Fix bugs");
    board.addTask("Write tests");

    ASSERT_TRUE(board.assignTask(taskId, developerId));
    const std::vector<Task>& tasks = board.getTasks();
    ASSERT_EQ(tasks.size(), 2u);
    EXPECT_EQ(tasks[0].developerId, developerId);
    EXPECT_EQ(tasks[0].status, TaskStatus::Assigned);

    for (TaskStatus status : {TaskStatus::InProgress, TaskStatus::Blocked,
                              TaskStatus::Done, TaskStatus::Assigned}) {
        EXPECT_TRUE(board.changeTaskStatus(taskId, status));
        EXPECT_EQ(tasks[0].status, status);
        EXPECT_EQ(tasks[0].developerId, developerId);
    }
    EXPECT_EQ(tasks[1].developerId, 0);
    EXPECT_FALSE(tasks[1].status.has_value());
}

TEST(ScrumBoardTest, RejectsInvalidOperations) {
    ScrumBoard board;
    int anna = board.addDeveloper("Anna");
    int ivan = board.addDeveloper("Ivan");
    int assigned = board.addTask("Write tests");
    int backlog = board.addTask("Fix bugs");
    ASSERT_TRUE(board.assignTask(assigned, anna));
    ASSERT_TRUE(board.changeTaskStatus(assigned, TaskStatus::InProgress));

    EXPECT_FALSE(board.assignTask(99, anna));
    EXPECT_FALSE(board.assignTask(backlog, 99));
    EXPECT_FALSE(board.assignTask(assigned, ivan));
    EXPECT_FALSE(board.changeTaskStatus(backlog, TaskStatus::Done));
    EXPECT_FALSE(board.changeTaskStatus(99, TaskStatus::Done));

    const std::vector<Task>& tasks = board.getTasks();
    ASSERT_EQ(tasks.size(), 2u);
    EXPECT_EQ(tasks[0].developerId, anna);
    EXPECT_EQ(tasks[0].status, TaskStatus::InProgress);
    EXPECT_EQ(tasks[1].developerId, 0);
    EXPECT_FALSE(tasks[1].status.has_value());
}

class ScrumBoardFileTest : public testing::Test {
protected:
    std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("gui-4 board-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");

    void TearDown() override {
        std::filesystem::remove(path);
    }
};

TEST_F(ScrumBoardFileTest, SavesAndLoadsEmptyBoard) {
    ScrumBoard empty;
    ASSERT_TRUE(empty.saveToFile(path));

    ScrumBoard board("Old board");
    board.addDeveloper("Anna");
    board.addTask("Write tests");
    board.loadFromFile(path);
    EXPECT_TRUE(board.getName().empty());
    EXPECT_TRUE(board.getDevelopers().empty());
    EXPECT_TRUE(board.getTasks().empty());
}

TEST_F(ScrumBoardFileTest, SavesAndLoadsBoard) {
    ScrumBoard original(u8"Спринт 2");
    int developerId = original.addDeveloper(u8"Анна");
    original.addTask("Write tests");
    int taskId = original.addTask("Fix bugs");
    ASSERT_TRUE(original.assignTask(taskId, developerId));
    ASSERT_TRUE(original.changeTaskStatus(taskId, TaskStatus::Done));
    ASSERT_TRUE(original.saveToFile(path));

    ScrumBoard board;
    board.addDeveloper("Old developer");
    board.addTask("Old task");
    board.loadFromFile(path);

    EXPECT_EQ(board.getName(), u8"Спринт 2");
    const std::vector<Developer>& developers = board.getDevelopers();
    ASSERT_EQ(developers.size(), 1u);
    EXPECT_EQ(developers[0].name, u8"Анна");
    EXPECT_EQ(developers[0].id, developerId);

    const std::vector<Task>& tasks = board.getTasks();
    ASSERT_EQ(tasks.size(), 2u);
    EXPECT_EQ(tasks[0].title, "Write tests");
    EXPECT_EQ(tasks[0].developerId, 0);
    EXPECT_FALSE(tasks[0].status.has_value());
    EXPECT_EQ(tasks[1].id, taskId);
    EXPECT_EQ(tasks[1].title, "Fix bugs");
    EXPECT_EQ(tasks[1].developerId, developerId);
    EXPECT_EQ(tasks[1].status, TaskStatus::Done);
}

TEST_F(ScrumBoardFileTest, LoadsBoardWithDifferentIds) {
    std::ofstream file(path);
    file << R"({
        "developers": [{"id": 7, "name": "Anna"}, {"id": 3, "name": "Ivan"}],
        "tasks": [
            {"id": 12, "title": "Design", "developerId": 7, "status": "Assigned"},
            {"id": 7, "title": "Code", "developerId": 3, "status": "InProgress"},
            {"id": 9, "title": "Test", "developerId": 7, "status": "Blocked"}
        ]
    })";
    file.close();

    ScrumBoard board;
    board.loadFromFile(path);

    const std::vector<Task>& tasks = board.getTasks();
    ASSERT_EQ(tasks.size(), 3u);
    EXPECT_EQ(tasks[0].id, 12);
    EXPECT_EQ(tasks[0].status, TaskStatus::Assigned);
    EXPECT_EQ(tasks[1].developerId, 3);
    EXPECT_EQ(tasks[1].status, TaskStatus::InProgress);
    EXPECT_EQ(tasks[2].status, TaskStatus::Blocked);
    EXPECT_EQ(board.addDeveloper("Pavel"), 8);
    EXPECT_EQ(board.addTask("New task"), 13);
}

TEST_F(ScrumBoardFileTest, RejectsInvalidSavePath) {
    ScrumBoard board;
    EXPECT_FALSE(board.saveToFile(path / "board.json"));
}
