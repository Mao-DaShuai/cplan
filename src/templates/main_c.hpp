#pragma once
#include <string_view>

namespace cplan::templates {

constexpr std::string_view MAIN_C_TEMPLATE = R"(#include <stdio.h>

int main(void) {
    printf("Hello, {{PROJECT_NAME}}!\n");
    return 0;
}
)";

} // namespace cplan::templates
