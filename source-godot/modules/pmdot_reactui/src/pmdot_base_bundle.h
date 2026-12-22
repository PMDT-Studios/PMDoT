#ifndef PMDOT_BASE_BUNDLE_H
#define PMDOT_BASE_BUNDLE_H

#include <cstddef>
#include <cstring>

class PmdotBaseBundle {
public:
    static const char *get_code();
    static int get_length();
};

#endif
