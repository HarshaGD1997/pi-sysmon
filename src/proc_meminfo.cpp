#include "proc_meminfo.hpp"
#include <fstream>
#include <optional>
#include <string>
#include <sstream>

unsigned long long MemInfo::used_kb () const{
    if(available_kb > total_kb){
        return 0;
    }
    return total_kb - available_kb;
}

double MemInfo::used_percentage() const{
    if(total_kb == 0){
        return 0.0;
    }
    return static_cast<double>(used_kb()) / static_cast<double>(total_kb) * 100.0;
}

std::optional<MemInfo> read_memory_info(){
    const char* const path = "/proc/meminfo"; 
    std::ifstream file(path);
    if(!file.is_open()){
        return std::nullopt;
    }

    MemInfo info;
    bool found_total = false;
    bool found_available = false;

    std::string line;
    while(std::getline(file, line)){
        std::istringstream iss(line);
        std::string name;
        unsigned long long value = 0;

        if(!(iss >> name >> value)){
            continue;
        }

        if(name == "MemTotal:"){
            info.total_kb = value;
            found_total = true;
        }
        else if(name == "MemAvailable:"){
            info.available_kb = value;
            found_available = true;
        }
    }

    if(!found_total || !found_available || info.total_kb == 0){
        return std::nullopt;
    }

    return info;

}

