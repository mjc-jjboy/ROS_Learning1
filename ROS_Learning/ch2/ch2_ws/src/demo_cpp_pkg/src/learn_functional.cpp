#include <iostream>
#include <functional>
#include <algorithm>

void save_with_free_func(const std::string& filename)
{
  std::cout << "Saving with free function: " << filename << std::endl;
}

class FileSaver
{
private:
  // data members

public:
  FileSaver() = default;
  ~FileSaver() = default;

  void save_with_member_func(const std::string& filename)
  {
    std::cout << "Saving with member function: " << filename << std::endl;
  }
};

int main()
{
  auto save_with_lambda = [](const std::string& filename) {
    std::cout << "Saving with lambda function: " << filename << std::endl;
  };

  // using a lambda function
  // save_with_lambda("file0.txt");

  // Using a free function
  // save_with_free_func("file1.txt");

  // Using a member function
  FileSaver saver;
  // saver.save_with_member_func("file2.txt");

  // using std::function to store a free function
  std::function<void(const std::string&)> save_func_free = save_with_free_func;

  // Using std::function to store a lambda function
  std::function<void(const std::string&)> save_func = save_with_lambda;

  // using std::function to store a member function
  std::function<void(const std::string&)> save_member_func =
      std::bind(&FileSaver::save_with_member_func, &saver, std::placeholders::_1);

  // Call the functions through std::function
  save_func_free("file1.txt");
  save_func("file0.txt");
  save_member_func("file2.txt");

  return 0;
}