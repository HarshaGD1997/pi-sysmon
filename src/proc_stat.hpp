#ifndef PROC_STAT_HPP
#define PROC_STAT_HPP

#include <string>
#include <vector>

struct CpuTime{
    std::string label;
    unsigned long long user = 0;
    unsigned long long nice = 0;
    unsigned long long system = 0;
    unsigned long long idle = 0;
    unsigned long long iowait = 0;
    unsigned long long irq = 0;
    unsigned long long softirq = 0;
    unsigned long long steal = 0;
    unsigned long long guest = 0;
    unsigned long long guest_nice = 0;

    unsigned long long idle_time() const{
        return idle + iowait;
    }

    // guest and guest_nice are left out: they are already included in user and nice.
    unsigned long long working_time() const{
        return user + nice + system + irq + softirq + steal;
    }

};

std::vector<CpuTime> read_cpu_times();
double cpu_percentage(const CpuTime& a, const CpuTime& b);
void print_cpu_time(const CpuTime& t);

#endif
