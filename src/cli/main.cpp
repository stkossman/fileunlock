#include "fileunlock/version.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    const std::string_view option = argc == 1 ? "--help" : argv[1];

    if (argc <= 2 && option == "--help") {
        std::cout << "Usage: fileunlock_cli [--help | --version]\n"
                     "  --help     Show this help message.\n"
                     "  --version  Show the FileUnlock version.\n";
        return EXIT_SUCCESS;
    }

    if (argc == 2 && option == "--version") {
        std::cout << "FileUnlock " << fileunlock::version() << '\n';
        return EXIT_SUCCESS;
    }

    std::cerr << "Invalid arguments. Run fileunlock_cli --help for usage.\n";
    return EXIT_FAILURE;
}
