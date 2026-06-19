#pragma once
#include <string_view>

namespace cplan::templates {

constexpr std::string_view MAIN_CPP_TEMPLATE = R"(#include <iostream>

int main() {
    std::cout << "Hello, {{PROJECT_NAME}}!" << std::endl;
    return 0;
}
)";

} // namespace cplan::templates
