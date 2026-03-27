#include<iostream>
#include<thread>
#include<chrono>
#include<functional>
#include "cpp-httplib/httplib.h"

class download_file
{
private:
    //data

public:
    void download(const std::string& host,const std::string& path,
        const std::function<void(const std::string&,const std::string&)>& callback)
    {
        std::cout<<"thread id: "<<std::this_thread::get_id()<<std::endl;
        httplib::Client cli(host);
        auto res = cli.Get(path);
        if(res && res->status==200){
            callback(path,res->body);
        }
    };

    void start_download(const std::string& host,const std::string& path,
        const std::function<void(const std::string&,const std::string&)>& callback)
    {
        auto download_func=std::bind(&download_file::download,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3);
        std::thread t(download_func,host,path,callback);
        t.detach();
    }

};

int main(){
    auto d=download_file();
    auto word_count = [](const std::string& path,const std::string& result)->void{
        std::cout<<"File path: "<<path<<std::endl;
        std::cout<<"Download result: "<<result<<std::endl;
    };

    d.start_download("http://0.0.0.0:8000/novel1.txt","/novel1.txt",word_count);
    d.start_download("http://0.0.0.0:8000/novel2.txt","/novel2.txt",word_count);
    d.start_download("http://0.0.0.0:8000/novel3.txt","/novel3.txt",word_count);

    std::this_thread::sleep_for(std::chrono::seconds(5));
    return 0;
}