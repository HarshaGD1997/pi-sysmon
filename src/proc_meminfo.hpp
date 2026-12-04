#ifndef PROC_MEMINFO_HPP
#define PROC_MEMINFO_HPP
#include <optional>

struct MemInfo{
    unsigned long long total_kb = 0;
    unsigned long long available_kb = 0;

    unsigned long long used_kb () const;
    double used_percentage() const;

};

std::optional<MemInfo> read_memory_info();



#endif
