#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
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
    // guest and guest_nice are applicable only during virtualization.
    unsigned long long working_time() const{
        return user + nice + system + irq + softirq + steal;
    }
};

bool is_cpu_label(const std::string& label){

    if(label.compare(0,3, "cpu") != 0){
        return false;
    }
    for (std::size_t i=3; i < label.size(); ++i){
        if(!std::isdigit(static_cast<unsigned char>(label[i]))){
            return false;
        }
    }

    return true;
}

std::vector<CpuTime> read_cpu_times() {

    std::vector<CpuTime> result;
    std::ifstream file("/proc/stat");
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
        iss >> t.user >> t.nice >> t.system >> t.idle >> t.iowait >> t.irq >> t.softirq >> t.steal
            >> t.guest >> t.guest_nice;

        result.push_back(std::move(t));
    }

    return result;
}

void print_cpu_time(const CpuTime& t){

    std::cout << t.label << "\n";
    std::cout << "user : " << t.user << "\n";
    std::cout << "nice : "  << t.nice << "\n";
    std::cout << "system : " << t.system << "\n";
    std::cout << "idle : " << t.idle << "\n";
    std::cout << "iowait : " << t.iowait << "\n";
    std::cout << "irq : " << t.irq << "\n";
    std::cout << "softirq : " << t.softirq << "\n";
    std::cout << "steal : " << t.steal << "\n";
    std::cout << "guest : " << t.guest << "\n";
    std::cout << "guest nice : " << t.guest_nice << "\n";
    std::cout << "idle time : " <<  t.idle_time() << "\n";
    std::cout << "working time : " << t.working_time() << "\n";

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

    return 100.0 * static_cast<double>(d_work) / static_cast<double>(d_total);

}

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

    return EXIT_SUCCESS;

}

