#include <iostream>

void sig_test_size();
void sig_test_op();
void sig_test_list();
void sig_test_json();
void sig_file_test();

int main()
{
    std::cout << "Running SIG tests" << std::endl;

    sig_test_size();
    sig_test_op();
    sig_test_list();
    sig_test_json();
    sig_file_test();

    std::cout << "Completed SIG tests" << std::endl;
    return 0;
}

