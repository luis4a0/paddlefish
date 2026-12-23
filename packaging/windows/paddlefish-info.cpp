// paddlefish-info.cpp - Minimal entry-point executable for the MSIX package.
// Prints version information and exits. Required because an MSIX package must
// declare at least one Application with an Executable EntryPoint; paddlefish
// itself is a library with no application binary of its own.
#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    std::puts("Paddlefish 0.9.13 - lightweight C++ PDF creation library");
    std::puts("https://github.com/luis4a0/paddlefish");
    return EXIT_SUCCESS;
}
