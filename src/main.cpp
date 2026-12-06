#include <exception>
#include <iostream>

#include "ui/App.hpp"

int main() {
    try {
        bingo::App app;
        return app.run();
    } catch (const std::exception& error) {
        std::cerr << "Bingo stopped because of an error: " << error.what() << '\n';
    } catch (...) {
        std::cerr << "Bingo stopped because of an unknown error.\n";
    }
    return 1;
}
