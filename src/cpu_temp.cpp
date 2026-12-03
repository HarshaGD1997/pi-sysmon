#include "cpu_temp.hpp"
#include <fstream>
#include <optional>

std::optional<double> read_cpu_temperature(){
    const char* const path = "/sys/class/thermal/thermal_zone0/temp";
    
    std::ifstream file(path);
    if(!file.is_open()){
        return std::nullopt;
    }
    
    double millidegrees = 0;
    if(!(file >> millidegrees)){
        return std::nullopt;
    }

    return millidegrees / 1000.0;
}
