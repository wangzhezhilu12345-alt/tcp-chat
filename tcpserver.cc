#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string>
#include <string.h>
#include "threadpool.hpp"
#include "Task.hpp"
#include <vector>
#include <mutex>
#include <signal.h>
#include <vector>
#include <mutex>
std::vector<int> online_users;
std::mutex online_mutex;
// 还是实现一下服务器自定一个接口，

// class ThreadData
// {
// public:
//     ThreadData(int fd,const std::string &ip,const uint16_t port)
//     :_sockfd(fd),
//     _clientip(ip),
//     _port(port)
//     {}
// public:

//     int _sockfd;
//     std::string _clientip;
//     uint16_t _port;
// };

// static void *Route(void *args)
// {
//     // 成员函数内部有this指针，所以变成静态全员
//     pthread_detach(pthread_self()); // 线程设置分离状态
//     ThreadData *td = static_cast<ThreadData *>(args);
//     Service(td->_sockfd, td->_clientip, td->_port);//这里是复用单进程的代码
//     delete td;
//     return nullptr;
// }

template <class T>
Threadpool<T> *Threadpool<T>::tp_ = nullptr;

template <class T>
pthread_mutex_t Threadpool<T>::lock_ = PTHREAD_MUTEX_INITIALIZER;

Threadpool<Task> *t1 = Threadpool<Task>::GetInstance();

//./server port 记得自己声明服务器的ip和port
int main(int argc, char *argv[])
{
    signal(SIGPIPE, SIG_IGN);
    t1->Start();
    // 老规矩，先把套接字什么的都整上来
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    uint16_t port = std::stoi(argv[1]);
    struct sockaddr_in local;
    local.sin_addr.s_addr = htonl(INADDR_ANY); // 服务器监听本机所有ip
    local.sin_family = AF_INET;
    local.sin_port = htons(port);

    socklen_t len = sizeof(local);
    int n = bind(sockfd, (const sockaddr *)&local, len);

    if (n < 0)
    {
        exit(1);
        std::cout << "bind error" << std::endl;
    }

    //------注意了！tcp和打电话一样，你这边要listen

    int ac = listen(sockfd, 10);
    if (ac < 0)
    {
        std::cout << "监听失败了喵" << std::endl;
        exit(2);
    }
    //-----------以上，服务器就已经完成了初始化

    while (1)
    {
        sockaddr_in client;
        memset(&client, 0, sizeof(client));
        socklen_t len = sizeof(client); // 这个无所谓了
        int realsockfd = accept(sockfd, (sockaddr *)&client, &len);
        {
            std::lock_guard<std::mutex> lock(online_mutex);
            online_users.push_back(realsockfd);
        }
        char clientip[64];
        inet_ntop(AF_INET, &client.sin_addr, clientip, sizeof(clientip));
        uint16_t clientport = ntohs(client.sin_port);

        // 接下来我会讲解多个版本的写法
        // v1用单进程，即直接传给他你的realsockfd
        //  size_t n = read(sockfd, buffer, sizeof(buffer));
        //  buffer[n]=0;
        //  std::string tmp=buffer;
        //  tmp="echo string is : "+tmp;
        //   write(sockfd,tmp.c_str(),sizeof(buffer));

        // v2 我们想到用多进程,因为这样只能服务一个客户,无法做大做强。
        // pid_t id=fork();
        // if (id>0)
        //{
        //    子进程留下readlsockfd
        //      然后注意让孙子进程去处理，如果子进程处理，父进程一直在等待，浪费时间，要么就是提前结束成为僵尸进程了。
        //        if (fork()>0) exit(0);
        //       复用上面的代码
        //       close(sockfd);
        //       exit(0)
        // }
        // else
        //{
        //
        //     父进程关闭readlsockfd,因为不需要了，只要sockfd继续accept即可
        //     pid_t r=waitpid(id,nullptr,0);
        //     close(realsockfd);
        //     exit(0);
        // }

        // v3，那我们就很自然能想到多线程这种方法，我这里也简单写一个demo
        //  ThreadData * td=new ThreadData(sockfd,clientip,clientport);
        //      pthread_t tid;
        //      那只要简单实现一个route函数即可。
        //      pthread_create(&tid,nullptr,Route,td);

        // v4废话了那么多，终于可以上线程池了。
        Task t(realsockfd, clientip, clientport); // 创建一个任务。
        t1->Push(t);                              // 放进任务队列，线程池会自己去处理的。
    }
}