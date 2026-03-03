#pragma once
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>
#include <mutex>
extern std::vector<int> online_users;
extern std::mutex online_mutex;
class Task
{
public:
    Task(const int sockfd, const std::string &clientip, const uint16_t &clientport)
        : sockfd_(sockfd),
          clientip_(clientip),
          clientport_(clientport)
    {
    }

    void Run()
    {
        char buffer[4096];

        while (true)
        {
            ssize_t n = read(sockfd_, buffer, sizeof(buffer) - 1);

            if (n <= 0)
            {
                break;
            }

            buffer[n] = 0;

            std::string msg = "[" + clientip_ + ":" + std::to_string(clientport_) + "] " + buffer;

            std::cout << msg << std::endl;

            // 这里遍历vector然后广播给每一个
            std::lock_guard<std::mutex> lock(online_mutex);

            for (int fd : online_users)
            {
                if (fd != sockfd_) // 不发给自己
                {
                    write(fd, msg.c_str(), msg.size());
                }
            }
        }

        // 如果用户下线了就移除用户
        {
            std::lock_guard<std::mutex> lock(online_mutex);

            for (auto it = online_users.begin(); it != online_users.end(); ++it)
            {
                if (*it == sockfd_)
                {
                    online_users.erase(it);
                    break;
                }
            }
        }

        close(sockfd_);
    }

    void operator()()
    {
        Run();
    }

    Task()
    {
    }

    ~Task()
    {
    }

private:
    int sockfd_;
    std::string clientip_;
    uint16_t clientport_;
};