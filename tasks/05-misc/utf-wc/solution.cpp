#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    int total_chars = 0;
    int cyrillic_chars = 0;

    std::vector<unsigned char> bytes;
    int b;
    while ((b = std::cin.get()) != EOF) {
        bytes.push_back(static_cast<unsigned char>(b));
    }

    std::size_t i = 0;
    while (i < bytes.size()) {
        unsigned char b0 = bytes[i];
        std::size_t L = 1;
        if ((b0 & 0x80) == 0x00) {
            L = 1;
        } else if ((b0 & 0xE0) == 0xC0) {
            L = 2;
            if (i + 1 < bytes.size()) {
                unsigned char b1 = bytes[i + 1];
                std::uint32_t cp = ((b0 & 0x1Fu) << 6) | (b1 & 0x3Fu);
                if (cp == 0x0401 || cp == 0x0451 ||
                    (cp >= 0x0410 && cp <= 0x042F) ||
                    (cp >= 0x0430 && cp <= 0x044F)) {
                    ++cyrillic_chars;
                }
            }
        } else if ((b0 & 0xF0) == 0xE0) {
            L = 3;
        } else if ((b0 & 0xF8) == 0xF0) {
            L = 4;
        } else {
            L = 1;
        }

        ++total_chars;
        i += L;
    }

    std::cout << total_chars << ' ' << cyrillic_chars << std::endl;
}
