#ifndef FILE_H
#define FILE_H

#include <cstdio>
#include <memory>

struct FileCloser {
    void operator()(FILE* file) const { fclose(file); }
};

// A FILE that closes itself on every way out of a function
using FilePtr = std::unique_ptr<FILE, FileCloser>;

#endif
