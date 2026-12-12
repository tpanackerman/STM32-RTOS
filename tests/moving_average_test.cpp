#include "dsp/filter.hpp"

#include <cstdio>

int main()
{
    MovingAverageFilter<3> filter;
    const std::array<std::int16_t, 7> samples = {6, -3, 9, -12, -8, 4, 4};
    const std::array<std::int16_t, 7> expected = {6, 1, 4, -2, -3, -5, 0};
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const int actual = filter.update(samples[i]);
        if (actual != expected[i]) {
            std::fprintf(stderr, "Sample %zu: expected %d, got %d\n", i, expected[i], actual);
            return 1;
        }
    }

    MovingAverageFilter<8> full_range;
    for (int i = 0; i < 8; ++i) {
        if (full_range.update(INT16_MAX) != INT16_MAX) {
            return 1;
        }
    }
    return full_range.update(INT16_MIN) == 24575 ? 0 : 1;
}
