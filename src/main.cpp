#include "cpu_temp.hpp"
#include "proc_meminfo.hpp"
#include "proc_stat.hpp"
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace {

volatile std::sig_atomic_t keep_running = 1;

void handle_signal(int /*signum*/){
    keep_running = 0;
}

void print_cpu(const std::vector<CpuTime>& before, const std::vector<CpuTime>& after){
    for(std::size_t i = 0; i < before.size(); i++){
        const CpuTime& a = before[i];
        const CpuTime& b = after[i];

        if(a.label != b.label){
            continue;
        }

        const double pct = cpu_percentage(a, b);
        std::cout << std::left << std::setw(5) << a.label << " : "
                  << std::right << std::fixed << std::setprecision(1)
                  << std::setw(5) << pct << " %\n";
    }
}

void print_temperature(){
    const std::optional<double> temp = read_cpu_temperature();
    if(!temp){
        std::cout << "temp  :   n/a\n";
        return;
    }
    std::cout << "temp  : " << std::fixed << std::setprecision(1)
              << std::setw(5) << *temp << " C\n";
}

void print_memory(){
    const std::optional<MemInfo> mem = read_memory_info();
    if(!mem){
        std::cout << "mem   :   n/a\n";
        return;
    }
    const double kib_per_gib = 1024.0 * 1024.0;
    std::cout << "mem   : " << std::fixed << std::setprecision(1)
              << std::setw(5) << mem->used_percentage() << " % ("
              << static_cast<double>(mem->used_kb()) / kib_per_gib << " / "
              << static_cast<double>(mem->total_kb) / kib_per_gib << " GiB)\n";
}

}

int main(){
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    std::vector<CpuTime> previous = read_cpu_times();
    if(previous.empty()){
        std::cerr << "Error with reading cpu times\n";
        return EXIT_FAILURE;
    }

    while(keep_running){
        std::this_thread::sleep_for(std::chrono::seconds(1));

        std::vector<CpuTime> current = read_cpu_times();
        if(current.empty()){
            std::cerr << "Error with reading cpu times\n";
            return EXIT_FAILURE;
        }

        if(current.size() != previous.size()){
            previous = std::move(current);
            continue;
        }

        std::cout << "\033[2J\033[H";
        print_cpu(previous, current);
        print_temperature();
        print_memory();
        std::cout << "\nPress Ctrl+C to stop\n" << std::flush;

        previous = std::move(current);
    }

    std::cout << "\nStopped\n";
    return EXIT_SUCCESS;
}
