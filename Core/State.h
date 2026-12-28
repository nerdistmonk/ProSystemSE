#ifndef STATE_H
#define STATE_H

#include <cstring>

// Copies fields into or out of a save state. A writer with no buffer just counts.
struct StateWriter {
    unsigned char* out;
    unsigned int size;
    template <typename T> void operator()(const T& field) {
        if (out) std::memcpy(out + size, &field, sizeof(T));
        size += sizeof(T);
    }
};

struct StateReader {
    const unsigned char* in;
    template <typename T> void operator()(T& field) {
        std::memcpy(&field, in, sizeof(T));
        in += sizeof(T);
    }
};

#endif
