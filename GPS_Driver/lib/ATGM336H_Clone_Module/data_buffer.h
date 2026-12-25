// ═════════════════════════════════════════════════════════════════════════════
// Ring Buffer Implementation
// ═════════════════════════════════════════════════════════════════════════════

#pragma once
#include <Arduino.h>
#include <cstddef>

// ═════════════════════════════════════════════════════════════════════════════
// Template Class Definition
// ═════════════════════════════════════════════════════════════════════════════

template <typename T, std::size_t max_length>
class data_buffer
{
    T data[max_length];
    std::size_t read_index{0};
    std::size_t write_index{0};
    volatile std::size_t fill{0};

    // Allows for write/read index to wrap around back to 0 when incremented past max_length
    static void wrap_around(std::size_t &i)
    {
        if (i + 1 >= max_length)
        {
            i = 0;
        }
        else
        {
            i++;
        }
    }

public:
    bool full() const
    {
        return fill >= max_length;
    }

    bool empty() const
    {
        return fill == 0;
    }

    bool push(const T &val)
    {
        if (full())
        {
            return false;
        }
        data[write_index] = val;
        wrap_around(write_index);
        fill++;
        return true;
    }

    bool pop(T &val)
    {
        if (empty())
        {
            return false;
        }
        val = data[read_index];
        wrap_around(read_index);

        __disable_irq();
        fill--;
        __enable_irq();

        return true;
    }

    void clear()
    {
        __disable_irq();
        write_index = 0;
        read_index = 0;
        fill = 0;
        __enable_irq();
    }
};