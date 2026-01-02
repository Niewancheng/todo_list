#include "todo_list.h"
#include <iostream>
#include <vector>

int main(int argc, char* argv[]) {
    TodoListCLI cli;

    if (argc > 1) {
        // 批处理模式
        std::vector<std::string> args;
        for (int i = 1; i < argc; ++i) {
            args.push_back(argv[i]);
        }
        cli.run_batch(args);
    }
    else {
        // 交互模式
        cli.run();
    }

    return 0;
}