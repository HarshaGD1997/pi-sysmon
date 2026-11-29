#include <iostream>

int main(void){

	std::cout << "Hello" <<std::endl;
	std::cout << "int size : " <<  sizeof(int) << " " 
		  << "long size : " << sizeof(long) << " "
		  << "long long size : " << sizeof(long long) << " "
		  << "void * size : " << sizeof(void*) << std::endl;
	return 0;
}
