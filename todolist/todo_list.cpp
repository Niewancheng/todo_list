#include "todo_list.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <cstring>
#include <ctime>

// ==================== Task 实现 ====================

Task::Task(int id, const std::string& title)
    : id(id), title(title), description(""),
    priority(Priority::MEDIUM), category(Category::OTHER),
    status(TaskStatus::PENDING), due_date(0) {

    std::time_t now = std::time(nullptr);
    created_at = now;
    updated_at = now;
}

std::string Task::to_string() const {
    std::ostringstream oss;
    oss << "[" << id << "] ";

    // 状态前缀
    switch (status) {
    case TaskStatus::COMPLETED: oss << "✓ "; break;
    case TaskStatus::IN_PROGRESS: oss << "⏳ "; break;
    default: oss << "□ "; break;
    }

    oss << title;

    // 优先级后缀
    switch (priority) {
    case Priority::URGENT: oss << " ⚡"; break;
    case Priority::HIGH: oss << " ↑"; break;
    case Priority::LOW: oss << " ↓"; break;
    default: break;
    }

    // 分类后缀
    switch (category) {
    case Category::WORK: oss << " [工作]"; break;
    case Category::STUDY: oss << " [学习]"; break;
    case Category::LIFE: oss << " [生活]"; break;
    default: break;
    }

    // 逾期标记
    if (is_overdue()) {
        oss << " ⚠️逾期";
    }

    return oss.str();
}

bool Task::compare_by_priority(const Task& a, const Task& b) {
    if (static_cast<int>(a.priority) != static_cast<int>(b.priority)) {
        return static_cast<int>(a.priority) > static_cast<int>(b.priority);
    }
    return a.created_at < b.created_at;
}

bool Task::compare_by_creation_time(const Task& a, const Task& b) {
    return a.created_at < b.created_at;
}

bool Task::compare_by_due_date(const Task& a, const Task& b) {
    if (a.due_date == 0 && b.due_date == 0) return a.created_at < b.created_at;
    if (a.due_date == 0) return false;
    if (b.due_date == 0) return true;
    return a.due_date < b.due_date;
}

bool Task::is_completed() const {
    return status == TaskStatus::COMPLETED;
}

bool Task::is_overdue() const {
    if (due_date == 0 || is_completed()) return false;
    std::time_t now = std::time(nullptr);
    return due_date < now;
}

// ==================== TodoList 实现 ====================

TodoList::TodoList(const std::string& data_dir) : next_id(1) {
    // 创建数据目录
    fs::path dir_path(data_dir);
    if (!fs::exists(dir_path)) {
        fs::create_directory(dir_path);
    }

    // 设置数据文件路径
    data_file_path = (dir_path / "tasks.dat").string();

    // 加载现有数据
    load_from_file();
}

TodoList::~TodoList() {
    save_to_file();
}

int TodoList::add_task(const std::string& title,
    const std::string& description,
    Priority priority,
    Category category,
    std::time_t due_date) {

    if (title.empty()) {
        return -1; // 标题不能为空
    }

    Task task(next_id++, title);
    task.description = description;
    task.priority = priority;
    task.category = category;
    task.due_date = due_date;

    tasks.push_back(task);
    save_to_file();

    return task.id;
}

bool TodoList::remove_task(int task_id) {
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [task_id](const Task& t) { return t.id == task_id; });

    if (it != tasks.end()) {
        tasks.erase(it);
        save_to_file();
        return true;
    }

    return false;
}

bool TodoList::update_task_status(int task_id, TaskStatus new_status) {
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [task_id](const Task& t) { return t.id == task_id; });

    if (it != tasks.end()) {
        it->status = new_status;
        it->updated_at = std::time(nullptr);
        save_to_file();
        return true;
    }

    return false;
}

bool TodoList::update_task_priority(int task_id, Priority new_priority) {
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [task_id](const Task& t) { return t.id == task_id; });

    if (it != tasks.end()) {
        it->priority = new_priority;
        it->updated_at = std::time(nullptr);
        save_to_file();
        return true;
    }

    return false;
}

bool TodoList::update_task_category(int task_id, Category new_category) {
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [task_id](const Task& t) { return t.id == task_id; });

    if (it != tasks.end()) {
        it->category = new_category;
        it->updated_at = std::time(nullptr);
        save_to_file();
        return true;
    }

    return false;
}

const Task* TodoList::get_task(int task_id) const {
    auto it = std::find_if(tasks.begin(), tasks.end(),
        [task_id](const Task& t) { return t.id == task_id; });

    return (it != tasks.end()) ? &(*it) : nullptr;
}

std::vector<Task> TodoList::get_tasks_by_status(TaskStatus status) const {
    std::vector<Task> result;
    std::copy_if(tasks.begin(), tasks.end(), std::back_inserter(result),
        [status](const Task& t) { return t.status == status; });
    return result;
}

std::vector<Task> TodoList::get_tasks_by_category(Category category) const {
    std::vector<Task> result;
    std::copy_if(tasks.begin(), tasks.end(), std::back_inserter(result),
        [category](const Task& t) { return t.category == category; });
    return result;
}

std::vector<Task> TodoList::get_tasks_by_priority(Priority priority) const {
    std::vector<Task> result;
    std::copy_if(tasks.begin(), tasks.end(), std::back_inserter(result),
        [priority](const Task& t) { return t.priority == priority; });
    return result;
}

std::vector<Task> TodoList::get_all_tasks() const {
    return tasks;
}

bool TodoList::mark_all_completed() {
    bool changed = false;
    for (auto& task : tasks) {
        if (task.status != TaskStatus::COMPLETED) {
            task.status = TaskStatus::COMPLETED;
            task.updated_at = std::time(nullptr);
            changed = true;
        }
    }

    if (changed) save_to_file();
    return changed;
}

bool TodoList::remove_completed_tasks() {
    auto new_end = std::remove_if(tasks.begin(), tasks.end(),
        [](const Task& t) { return t.is_completed(); });

    bool changed = (new_end != tasks.end());
    tasks.erase(new_end, tasks.end());

    if (changed) save_to_file();
    return changed;
}

void TodoList::sort_tasks(std::function<bool(const Task&, const Task&)> comparator) {
    std::sort(tasks.begin(), tasks.end(), comparator);
}

void TodoList::sort_by_priority() {
    sort_tasks(Task::compare_by_priority);
}

void TodoList::sort_by_creation_time() {
    sort_tasks(Task::compare_by_creation_time);
}

void TodoList::sort_by_due_date() {
    sort_tasks(Task::compare_by_due_date);
}

int TodoList::get_task_count() const {
    return static_cast<int>(tasks.size());
}

int TodoList::get_completed_count() const {
    return static_cast<int>(std::count_if(tasks.begin(), tasks.end(),
        [](const Task& t) { return t.is_completed(); }));
}

int TodoList::get_pending_count() const {
    return get_task_count() - get_completed_count();
}

int TodoList::get_overdue_count() const {
    return static_cast<int>(std::count_if(tasks.begin(), tasks.end(),
        [](const Task& t) { return t.is_overdue(); }));
}

std::vector<Task> TodoList::search_by_title(const std::string& keyword) const {
    std::vector<Task> result;
    std::string lower_keyword = keyword;
    std::transform(lower_keyword.begin(), lower_keyword.end(),
        lower_keyword.begin(), ::tolower);

    std::copy_if(tasks.begin(), tasks.end(), std::back_inserter(result),
        [&lower_keyword](const Task& t) {
            std::string lower_title = t.title;
            std::transform(lower_title.begin(), lower_title.end(),
                lower_title.begin(), ::tolower);
            return lower_title.find(lower_keyword) != std::string::npos;
        });

    return result;
}

std::vector<Task> TodoList::search_by_description(const std::string& keyword) const {
    std::vector<Task> result;
    std::string lower_keyword = keyword;
    std::transform(lower_keyword.begin(), lower_keyword.end(),
        lower_keyword.begin(), ::tolower);

    std::copy_if(tasks.begin(), tasks.end(), std::back_inserter(result),
        [&lower_keyword](const Task& t) {
            std::string lower_desc = t.description;
            std::transform(lower_desc.begin(), lower_desc.end(),
                lower_desc.begin(), ::tolower);
            return lower_desc.find(lower_keyword) != std::string::npos;
        });

    return result;
}

bool TodoList::save_to_file() const {
    std::ofstream file(data_file_path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    // 保存next_id
    file.write(reinterpret_cast<const char*>(&next_id), sizeof(next_id));

    // 保存任务数量
    size_t task_count = tasks.size();
    file.write(reinterpret_cast<const char*>(&task_count), sizeof(task_count));

    // 保存每个任务
    for (const auto& task : tasks) {
        file.write(reinterpret_cast<const char*>(&task.id), sizeof(task.id));

        // 保存字符串长度和数据
        size_t title_len = task.title.size();
        file.write(reinterpret_cast<const char*>(&title_len), sizeof(title_len));
        file.write(task.title.c_str(), title_len);

        size_t desc_len = task.description.size();
        file.write(reinterpret_cast<const char*>(&desc_len), sizeof(desc_len));
        file.write(task.description.c_str(), desc_len);

        file.write(reinterpret_cast<const char*>(&task.priority), sizeof(task.priority));
        file.write(reinterpret_cast<const char*>(&task.category), sizeof(task.category));
        file.write(reinterpret_cast<const char*>(&task.status), sizeof(task.status));
        file.write(reinterpret_cast<const char*>(&task.created_at), sizeof(task.created_at));
        file.write(reinterpret_cast<const char*>(&task.updated_at), sizeof(task.updated_at));
        file.write(reinterpret_cast<const char*>(&task.due_date), sizeof(task.due_date));
    }

    return file.good();
}

bool TodoList::load_from_file() {
    std::ifstream file(data_file_path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    // 清空现有任务
    tasks.clear();

    // 读取next_id
    file.read(reinterpret_cast<char*>(&next_id), sizeof(next_id));

    // 读取任务数量
    size_t task_count;
    file.read(reinterpret_cast<char*>(&task_count), sizeof(task_count));

    // 读取每个任务
    for (size_t i = 0; i < task_count; ++i) {
        Task task(0, "");

        file.read(reinterpret_cast<char*>(&task.id), sizeof(task.id));

        size_t title_len;
        file.read(reinterpret_cast<char*>(&title_len), sizeof(title_len));
        char* title_buf = new char[title_len + 1];
        file.read(title_buf, title_len);
        title_buf[title_len] = '\0';
        task.title = title_buf;
        delete[] title_buf;

        size_t desc_len;
        file.read(reinterpret_cast<char*>(&desc_len), sizeof(desc_len));
        char* desc_buf = new char[desc_len + 1];
        file.read(desc_buf, desc_len);
        desc_buf[desc_len] = '\0';
        task.description = desc_buf;
        delete[] desc_buf;

        file.read(reinterpret_cast<char*>(&task.priority), sizeof(task.priority));
        file.read(reinterpret_cast<char*>(&task.category), sizeof(task.category));
        file.read(reinterpret_cast<char*>(&task.status), sizeof(task.status));
        file.read(reinterpret_cast<char*>(&task.created_at), sizeof(task.created_at));
        file.read(reinterpret_cast<char*>(&task.updated_at), sizeof(task.updated_at));
        file.read(reinterpret_cast<char*>(&task.due_date), sizeof(task.due_date));

        tasks.push_back(task);
    }

    return file.good();
}

bool TodoList::export_to_csv(const std::string& file_path) const {
    std::ofstream file(file_path);
    if (!file.is_open()) {
        return false;
    }

    // 写入CSV头部
    file << "ID,Title,Description,Priority,Category,Status,Created,Updated,DueDate\n";

    // 写入任务数据
    for (const auto& task : tasks) {
        file << task.id << ","
            << "\"" << task.title << "\","
            << "\"" << task.description << "\",";

        switch (task.priority) {
        case Priority::LOW: file << "LOW"; break;
        case Priority::MEDIUM: file << "MEDIUM"; break;
        case Priority::HIGH: file << "HIGH"; break;
        case Priority::URGENT: file << "URGENT"; break;
        }
        file << ",";

        switch (task.category) {
        case Category::WORK: file << "WORK"; break;
        case Category::STUDY: file << "STUDY"; break;
        case Category::LIFE: file << "LIFE"; break;
        case Category::OTHER: file << "OTHER"; break;
        }
        file << ",";

        switch (task.status) {
        case TaskStatus::PENDING: file << "PENDING"; break;
        case TaskStatus::IN_PROGRESS: file << "IN_PROGRESS"; break;
        case TaskStatus::COMPLETED: file << "COMPLETED"; break;
        }
        file << ",";

        file << task.created_at << ","
            << task.updated_at << ","
            << task.due_date << "\n";
    }

    return file.good();
}

bool TodoList::import_from_csv(const std::string& file_path) {
    // 注意：这里简化为简单实现，实际应用中需要更健壮的CSV解析
    return false; // 为简洁省略完整实现
}

void TodoList::clear_all() {
    tasks.clear();
    save_to_file();
}

// ==================== TodoListCLI 实现 ====================

std::string TodoListCLI::get_input(const std::string& prompt) const {
    std::cout << prompt << ": ";
    std::string input;
    std::getline(std::cin, input);
    return input;
}

int TodoListCLI::get_int_input(const std::string& prompt, int min, int max) const {
    int value;
    while (true) {
        std::cout << prompt << " [" << min << "-" << max << "]: ";
        std::string input;
        std::getline(std::cin, input);

        try {
            value = std::stoi(input);
            if (value >= min && value <= max) {
                return value;
            }
        }
        catch (...) {
            // 转换失败，继续循环
        }

        std::cout << "无效输入，请重试。\n";
    }
}

void TodoListCLI::display_menu() const {
    std::cout << "\n=== TODO List 管理系统 ===\n";
    std::cout << "1. 添加任务\n";
    std::cout << "2. 查看所有任务\n";
    std::cout << "3. 查看任务详情\n";
    std::cout << "4. 更新任务状态\n";
    std::cout << "5. 删除任务\n";
    std::cout << "6. 搜索任务\n";
    std::cout << "7. 排序任务\n";
    std::cout << "8. 导出任务\n";
    std::cout << "9. 查看统计\n";
    std::cout << "0. 退出\n";
    std::cout << "=========================\n";
}

void TodoListCLI::display_tasks(const std::vector<Task>& tasks, const std::string& title) const {
    if (tasks.empty()) {
        std::cout << "\n" << title << " (空)\n";
        return;
    }

    std::cout << "\n" << title << " (" << tasks.size() << " 项):\n";
    for (const auto& task : tasks) {
        std::cout << "  " << task.to_string() << "\n";
    }
}

void TodoListCLI::display_task_detail(const Task& task) const {
    std::cout << "\n=== 任务详情 ===\n";
    std::cout << "ID: " << task.id << "\n";
    std::cout << "标题: " << task.title << "\n";

    if (!task.description.empty()) {
        std::cout << "描述: " << task.description << "\n";
    }

    std::cout << "状态: ";
    switch (task.status) {
    case TaskStatus::PENDING: std::cout << "待完成"; break;
    case TaskStatus::IN_PROGRESS: std::cout << "进行中"; break;
    case TaskStatus::COMPLETED: std::cout << "已完成"; break;
    }
    std::cout << "\n";

    std::cout << "优先级: ";
    switch (task.priority) {
    case Priority::LOW: std::cout << "低"; break;
    case Priority::MEDIUM: std::cout << "中"; break;
    case Priority::HIGH: std::cout << "高"; break;
    case Priority::URGENT: std::cout << "紧急"; break;
    }
    std::cout << "\n";

    std::cout << "分类: ";
    switch (task.category) {
    case Category::WORK: std::cout << "工作"; break;
    case Category::STUDY: std::cout << "学习"; break;
    case Category::LIFE: std::cout << "生活"; break;
    case Category::OTHER: std::cout << "其他"; break;
    }
    std::cout << "\n";

    char created_time[64];
    std::strftime(created_time, sizeof(created_time), "%Y-%m-%d %H:%M:%S",
        std::localtime(&task.created_at));
    std::cout << "创建时间: " << created_time << "\n";

    char updated_time[64];
    std::strftime(updated_time, sizeof(updated_time), "%Y-%m-%d %H:%M:%S",
        std::localtime(&task.updated_at));
    std::cout << "更新时间: " << updated_time << "\n";

    if (task.due_date != 0) {
        char due_time[64];
        std::strftime(due_time, sizeof(due_time), "%Y-%m-%d %H:%M:%S",
            std::localtime(&task.due_date));
        std::cout << "截止时间: " << due_time << "\n";
    }

    if (task.is_overdue()) {
        std::cout << "⚠️ 此任务已逾期！\n";
    }
}

void TodoListCLI::display_statistics() const {
    int total = todo_list.get_task_count();
    int completed = todo_list.get_completed_count();
    int pending = todo_list.get_pending_count();
    int overdue = todo_list.get_overdue_count();

    std::cout << "\n=== 统计信息 ===\n";
    std::cout << "总任务数: " << total << "\n";
    std::cout << "已完成: " << completed << " ("
        << (total > 0 ? (completed * 100 / total) : 0) << "%)\n";
    std::cout << "待完成: " << pending << " ("
        << (total > 0 ? (pending * 100 / total) : 0) << "%)\n";
    std::cout << "逾期任务: " << overdue << "\n";
}

void TodoListCLI::handle_add_task() {
    std::cout << "\n=== 添加新任务 ===\n";

    std::string title = get_input("请输入任务标题");
    if (title.empty()) {
        std::cout << "标题不能为空！\n";
        return;
    }

    std::string description = get_input("请输入任务描述（可选）");

    std::cout << "\n选择优先级:\n";
    std::cout << "1. 低\n2. 中\n3. 高\n4. 紧急\n";
    int priority_choice = get_int_input("请选择优先级", 1, 4);
    Priority priority = static_cast<Priority>(priority_choice - 1);

    std::cout << "\n选择分类:\n";
    std::cout << "1. 工作\n2. 学习\n3. 生活\n4. 其他\n";
    int category_choice = get_int_input("请选择分类", 1, 4);
    Category category = static_cast<Category>(category_choice - 1);

    // 询问截止时间（简化处理）
    std::time_t due_date = 0;
    std::string due_input = get_input("请输入截止时间（格式：YYYY-MM-DD，留空表示无截止时间）");
    if (!due_input.empty()) {
        // 简化的时间解析，实际应用中需要更健壮的实现
        std::tm tm = {};
        std::istringstream ss(due_input);
        ss >> std::get_time(&tm, "%Y-%m-%d");
        if (!ss.fail()) {
            due_date = std::mktime(&tm);
        }
    }

    int task_id = todo_list.add_task(title, description, priority, category, due_date);
    if (task_id > 0) {
        std::cout << "任务添加成功！任务ID: " << task_id << "\n";
    }
    else {
        std::cout << "任务添加失败！\n";
    }
}

void TodoListCLI::handle_list_tasks() {
    auto all_tasks = todo_list.get_all_tasks();
    display_tasks(all_tasks, "所有任务");
}

void TodoListCLI::handle_view_task() {
    int task_id = get_int_input("请输入要查看的任务ID", 1, 9999);
    const Task* task = todo_list.get_task(task_id);

    if (task) {
        display_task_detail(*task);
    }
    else {
        std::cout << "找不到ID为 " << task_id << " 的任务。\n";
    }
}

void TodoListCLI::handle_update_task() {
    int task_id = get_int_input("请输入要更新的任务ID", 1, 9999);
    const Task* task = todo_list.get_task(task_id);

    if (!task) {
        std::cout << "找不到ID为 " << task_id << " 的任务。\n";
        return;
    }

    std::cout << "\n=== 更新任务 ===\n";
    std::cout << "1. 标记为完成\n";
    std::cout << "2. 标记为进行中\n";
    std::cout << "3. 标记为待完成\n";
    std::cout << "4. 修改优先级\n";
    std::cout << "5. 修改分类\n";
    int choice = get_int_input("请选择操作", 1, 5);

    switch (choice) {
    case 1:
        if (todo_list.update_task_status(task_id, TaskStatus::COMPLETED)) {
            std::cout << "任务已标记为完成！\n";
        }
        break;
    case 2:
        if (todo_list.update_task_status(task_id, TaskStatus::IN_PROGRESS)) {
            std::cout << "任务已标记为进行中！\n";
        }
        break;
    case 3:
        if (todo_list.update_task_status(task_id, TaskStatus::PENDING)) {
            std::cout << "任务已标记为待完成！\n";
        }
        break;
    case 4:
        std::cout << "\n选择新优先级:\n";
        std::cout << "1. 低\n2. 中\n3. 高\n4. 紧急\n";
        int priority_choice = get_int_input("请选择优先级", 1, 4);
        Priority new_priority = static_cast<Priority>(priority_choice - 1);

        if (todo_list.update_task_priority(task_id, new_priority)) {
            std::cout << "优先级更新成功！\n";
        }
        break;
    case 5:
        std::cout << "\n选择新分类:\n";
        std::cout << "1. 工作\n2. 学习\n3. 生活\n4. 其他\n";
        int category_choice = get_int_input("请选择分类", 1, 4);
        Category new_category = static_cast<Category>(category_choice - 1);

        if (todo_list.update_task_category(task_id, new_category)) {
            std::cout << "分类更新成功！\n";
        }
        break;
    }
}

void TodoListCLI::handle_delete_task() {
    int task_id = get_int_input("请输入要删除的任务ID", 1, 9999);

    std::cout << "确定要删除任务 " << task_id << " 吗？(y/n): ";
    std::string confirm;
    std::getline(std::cin, confirm);

    if (confirm == "y" || confirm == "Y") {
        if (todo_list.remove_task(task_id)) {
            std::cout << "任务删除成功！\n";
        }
        else {
            std::cout << "找不到该任务。\n";
        }
    }
}

void TodoListCLI::handle_search_tasks() {
    std::cout << "\n=== 搜索任务 ===\n";
    std::cout << "1. 按标题搜索\n";
    std::cout << "2. 按描述搜索\n";
    int choice = get_int_input("请选择搜索方式", 1, 2);

    std::string keyword = get_input("请输入搜索关键词");
    std::vector<Task> results;

    if (choice == 1) {
        results = todo_list.search_by_title(keyword);
    }
    else {
        results = todo_list.search_by_description(keyword);
    }

    display_tasks(results, "搜索结果");
}

void TodoListCLI::handle_sort_tasks() {
    std::cout << "\n=== 排序任务 ===\n";
    std::cout << "1. 按优先级排序\n";
    std::cout << "2. 按创建时间排序\n";
    std::cout << "3. 按截止时间排序\n";
    int choice = get_int_input("请选择排序方式", 1, 3);

    switch (choice) {
    case 1:
        todo_list.sort_by_priority();
        std::cout << "已按优先级排序。\n";
        break;
    case 2:
        todo_list.sort_by_creation_time();
        std::cout << "已按创建时间排序。\n";
        break;
    case 3:
        todo_list.sort_by_due_date();
        std::cout << "已按截止时间排序。\n";
        break;
    }

    auto all_tasks = todo_list.get_all_tasks();
    display_tasks(all_tasks, "排序后的任务列表");
}

void TodoListCLI::handle_export_tasks() {
    std::string file_path = get_input("请输入导出文件路径（如：tasks.csv）");
    if (todo_list.export_to_csv(file_path)) {
        std::cout << "任务导出成功！\n";
    }
    else {
        std::cout << "导出失败！\n";
    }
}

void TodoListCLI::handle_import_tasks() {
    std::string file_path = get_input("请输入要导入的文件路径");
    // 此处简化，实际需要实现import_from_csv
    std::cout << "导入功能暂未实现。\n";
}

void TodoListCLI::handle_statistics() {
    display_statistics();
}

void TodoListCLI::run() {
    std::cout << "欢迎使用 TODO List 命令行工具！\n";

    while (true) {
        display_menu();
        int choice = get_int_input("请选择操作", 0, 9);

        switch (choice) {
        case 0:
            std::cout << "感谢使用，再见！\n";
            return;
        case 1:
            handle_add_task();
            break;
        case 2:
            handle_list_tasks();
            break;
        case 3:
            handle_view_task();
            break;
        case 4:
            handle_update_task();
            break;
        case 5:
            handle_delete_task();
            break;
        case 6:
            handle_search_tasks();
            break;
        case 7:
            handle_sort_tasks();
            break;
        case 8:
            handle_export_tasks();
            break;
        case 9:
            handle_statistics();
            break;
        }
    }
}

void TodoListCLI::run_batch(const std::vector<std::string>& args) {
    // 批处理模式，可以通过命令行参数执行操作
    if (args.empty()) {
        std::cout << "批处理模式需要参数。\n";
        return;
    }

    std::string command = args[0];
    // 这里可以实现批处理命令，如：
    // todo add "任务标题"
    // todo list
    // 为简洁起见，这里不展开
}