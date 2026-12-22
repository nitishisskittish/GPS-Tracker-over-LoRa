#pragma once

#include <cstddef>

// Custom object to store construted sentences from the GPS data stream. Using Strings to store the sentences, alongside all the very useful string functions, used up too much storage.
struct NmeaLine
{
    char text[84]{};
    std::size_t len{0};
};
