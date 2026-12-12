#include "GuiClient.hpp"
#include <exception>
#include <iostream>

int main() {
    try {
        GuiClient app;
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "Erreur fatale : " << e.what() << '\n';
        return 1;
    }
    return 0;
}