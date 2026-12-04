#include "proc_stat.hpp"
#include "cpu_temp.hpp"
#include "proc_meminfo.hpp"
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <optional>
#include <thread>
#include <vector>

int main(){
    std::vector<CpuTime> before = read_cpu_times();
    if(before.empty()){
        std::cerr << "Error with reading cpu times (before)\n";
        return EXIT_FAILURE;
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));

    std::vector<CpuTime> after = read_cpu_times();
    if(after.empty()){
        std::cerr << "Error with reading cpu times (after)\n";
        return EXIT_FAILURE;
    }

    if(before.size() != after.size()){
        std::cerr << "CPU count changed between the readings\n";
        return EXIT_FAILURE;
    }

    for(std::size_t i=0; i<before.size(); i++){
        const CpuTime& a = before[i];
        const CpuTime& b = after[i];

        if(a.label != b.label){
            continue;
        }

        double pct = cpu_percentage(a,b);
        std::cout << std::left << std::setw(5) << a.label << " : "
                  << std::right << std::fixed << std::setprecision(1)
                  << std::setw(5) << pct << " %\n";

    }

    const std::optional<double> temp = read_cpu_temperature();
    if(temp == std::nullopt){
        std::cerr << "Error with reading the temperature\n";
    }
    else{
        std::cout << "temp  : " << std::fixed << std::setprecision(1) << std::setw(5) << *temp << " C\n";
    }

    std::optional<MemInfo> mem = read_memory_info();
    if(mem == std::nullopt){
        std::cerr << "Error with reading memory info\n";
    }
    else{
        const double kib_per_gib = 1024.0 * 1024.0;
        std::cout << "Mem   : " << std::fixed << std::setprecision(1)
            << std::setw(5) << mem->used_percentage() << " % ("
            << static_cast<double>(mem->used_kb()) / kib_per_gib << " / "
            << static_cast<double>(mem->total_kb) / kib_per_gib << " GiB)\n";

    }

    return EXIT_SUCCESS;

}
