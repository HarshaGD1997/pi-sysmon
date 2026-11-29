#include <array>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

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

int main(){
			
	const char* const path = "/proc/stat"; // Represent fixed file path

	constexpr std::array<std::string_view, 10> field_names = {
		"user",
		"nice",
		"system",
		"idle",
		"iowait",
		"irq",
		"softirq",
		"steal",
		"guest",
		"guest_nice"
	};

	std::ifstream file(path);

	if(!file.is_open()){
		std::cerr << "Failed to open file : " << path << "\n";
		return EXIT_FAILURE;
	}

	std::string line;
	
	while(std::getline(file, line)){
		std::istringstream iss(line);

		std::string label;
		iss >> label;

		if(!is_cpu_label(label)){
			continue;
		}

		std::cout << label << "\n";

		for(const auto& field : field_names){
			unsigned long long value = 0;
			if(!(iss >> value)){
				break;
			}
			std::cout << " " << field << " : " << value << "\n";
		}

	}

	return EXIT_SUCCESS;
}

