#include <cstdlib>
#include <dlfcn.h>
#include <iomanip>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 2) {
        return 0;
    }

    const char* func_name = argv[1];

    void* handle = dlopen("libm.so.6", RTLD_LAZY);

    if (!handle) {
        return 1;
    }

    using func_t = double (*)(double);
    func_t func = reinterpret_cast<func_t>(dlsym(handle, func_name));
    if (!func) {
        dlclose(handle);
        return 1;
    }

    std::cout << std::setprecision(10);

    double x;
    while (std::cin >> x) {
        double res = func(x);
        std::cout << res << '\n';
    }

    dlclose(handle);
    return 0;
}
