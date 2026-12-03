#include "proc_stat.hpp"
#include <cctype>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

namespace{
bool is_cpu_label(const std::string& label){
    if(label.compare(0,3,"cpu") != 0){
        return false;
    }

    for(std::size_t i=3; i<label.size(); i++){
        if(!std::isdigit(static_cast<unsigned char>(label[i]))){
            return false;
        }
    }
    return true;
}
}  // namespace

void print_cpu_time(const CpuTime& t){
    std::cout << t.label << "\n";
    std::cout << "user : " << t.user << "\n";
    std::cout << "nice : " << t.nice << "\n";
    std::cout << "system : " << t.system << "\n";
    std::cout << "idle : " << t.idle << "\n";
    std::cout << "iowait : " << t.iowait << "\n";
    std::cout << "irq : " << t.irq << "\n";
    std::cout << "softirq : " << t.softirq << "\n";
    std::cout << "steal : " << t.steal << "\n";
    std::cout << "guest : " << t.guest << "\n";
    std::cout << "guest_nice : " << t.guest_nice << "\n";
    std::cout << "idle time : " << t.idle_time() << "\n";
    std::cout << "working time : " << t.working_time() << "\n";
}

std::vector<CpuTime> read_cpu_times(){
    const char* const path = "/proc/stat";
    std::vector<CpuTime> result;
    std::ifstream file(path);

    if(!file.is_open()){
        return {};
    }

    std::string line;
    while(std::getline(file, line)){
        std::istringstream iss(line);
        std::string label;
        iss >> label;
        if(!is_cpu_label(label)){
            continue;
        }

        CpuTime t;
        t.label = label;
        iss >> t.user >> t.nice >> t.system >> t.idle >> t.iowait >> t.irq >> t.softirq >> t.steal >>  t.guest >> t.guest_nice;

        result.push_back(std::move(t));
    }
    return result;
}

double cpu_percentage(const CpuTime& a, const CpuTime& b){
    if(b.working_time() < a.working_time() || b.idle_time() < a.idle_time()){
        return 0.0;
    }

    unsigned long long d_work = b.working_time() - a.working_time();
    unsigned long long d_idle = b.idle_time() - a.idle_time();
    unsigned long long d_total = d_work + d_idle;

    if(d_total == 0){
        return 0.0;
    }

    return 100 * static_cast<double>(d_work) / static_cast<double>(d_total);

}
