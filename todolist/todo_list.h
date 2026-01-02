#pragma once
#ifndef TODO_LIST_H
#define TODO_LIST_H

#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <functional>
#include <filesystem>

namespace fs = std::filesystem;

// 任务优先级枚举
enum class Priority {
    LOW = 0,
    MEDIUM = 1,
    HIGH = 2,
    URGENT = 3
};

// 任务分类枚举
enum class Category {
    WORK = 0,
    STUDY = 1,
    LIFE = 2,
    OTHER = 3
};

// 任务状态枚举
enum class TaskStatus {
    PENDING = 0,
    IN_PROGRESS = 1,
    COMPLETED = 2
};

// 任务结构体
struct Task {
    int id;                     // 唯一标识符
    std::string title;         // 标题
    std::string description;   // 描述（可选）
    Priority priority;         // 优先级
    Category category;         // 分类
    TaskStatus status;         // 状态
    std::time_t created_at;    // 创建时间
    std::time_t updated_at;    // 更新时间
    std::time_t due_date;      // 截止时间（可选）

    // 构造函数
    Task(int id, const std::string& title);

    // 获取字符串表示
    std::string to_string() const;

    // 用于排序的比较函数
    static bool compare_by_priority(const Task& a, const Task& b);
    static bool compare_by_creation_time(const Task& a, const Task& b);
    static bool compare_by_due_date(const Task& a, const Task& b);

    // 状态检查
    bool is_completed() const;
    bool is_overdue() const;
};

// TODO List 主类
class TodoList {
private:
    std::vector<Task> tasks;
    std::string data_file_path;
    int next_id;

    // 文件操作
    bool save_to_file() const;
    bool load_from_file();

    // 辅助函数
    void sort_tasks(std::function<bool(const Task&, const Task&)> comparator);

public:
    // 构造函数/析构函数
    TodoList(const std::string& data_dir = ".todolist");
    ~TodoList();

    // 核心CRUD操作
    int add_task(const std::string& title,
        const std::string& description = "",
        Priority priority = Priority::MEDIUM,
        Category category = Category::OTHER,
        std::time_t due_date = 0);

    bool remove_task(int task_id);
    bool update_task_status(int task_id, TaskStatus new_status);
    bool update_task_priority(int task_id, Priority new_priority);
    bool update_task_category(int task_id, Category new_category);

    // 查询操作
    const Task* get_task(int task_id) const;
    std::vector<Task> get_tasks_by_status(TaskStatus status) const;
    std::vector<Task> get_tasks_by_category(Category category) const;
    std::vector<Task> get_tasks_by_priority(Priority priority) const;
    std::vector<Task> get_all_tasks() const;

    // 批量操作
    bool mark_all_completed();
    bool remove_completed_tasks();

    // 排序功能
    void sort_by_priority();
    void sort_by_creation_time();
    void sort_by_due_date();

    // 统计信息
    int get_task_count() const;
    int get_completed_count() const;
    int get_pending_count() const;
    int get_overdue_count() const;

    // 搜索功能
    std::vector<Task> search_by_title(const std::string& keyword) const;
    std::vector<Task> search_by_description(const std::string& keyword) const;

    // 导入导出
    bool export_to_csv(const std::string& file_path) const;
    bool import_from_csv(const std::string& file_path);

    // 清空所有任务
    void clear_all();
};

// 命令行界面类
class TodoListCLI {
private:
    TodoList todo_list;

    // 显示相关
    void display_menu() const;
    void display_tasks(const std::vector<Task>& tasks, const std::string& title = "任务列表") const;
    void display_task_detail(const Task& task) const;
    void display_statistics() const;

    // 输入处理
    std::string get_input(const std::string& prompt) const;
    int get_int_input(const std::string& prompt, int min, int max) const;

    // 操作处理
    void handle_add_task();
    void handle_list_tasks();
    void handle_view_task();
    void handle_update_task();
    void handle_delete_task();
    void handle_search_tasks();
    void handle_sort_tasks();
    void handle_export_tasks();
    void handle_import_tasks();
    void handle_statistics();

public:
    // 运行主循环
    void run();

    // 批处理模式（用于脚本）
    void run_batch(const std::vector<std::string>& args);
};

#endif // TODO_LIST_H