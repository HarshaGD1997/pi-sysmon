#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

int main(){
			
	const char* const path = "/proc/stat"; // Represent fixed file path

	std::ifstream file(path);

	if(!file.is_open()){
		std::cerr << "Failed to open file : " << path << "\n";
		return EXIT_FAILURE;
	}

	std::string line;
	
	while(std::getline(file, line)){
		
		if(line.compare(0, 3, "cpu") == 0){	
			std::cout << line << "\n";
		}
	}

	return EXIT_SUCCESS;
}

