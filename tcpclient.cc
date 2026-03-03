#include <iostream>
#include <string>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <signal.h>
//./client ip port
int main(int argc, char *argv[])
{
    signal(SIGPIPE, SIG_IGN);
    std::string ip = argv[1];
    uint16_t port = std::stoi(argv[2]);
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server;
    server.sin_port = htons(port);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(ip.c_str());
    int n1 = connect(sockfd, (const sockaddr *)&server, sizeof(server));
    if (n1<0)
    {
        std::cout << "connect error" << std::endl;
        exit(3);
    }
    while (1)
    {
        // 本来大佬这里好像还搞了一个断线重连的效果..我这里为了省时间就skip(狗头保命)
        std::string message;
        std::cout << "客户端来输入#: ";
        std::getline(std::cin, message);
        int n = write(sockfd, message.c_str(), message.size());
        if (n < 0)
        {
            std::cout << "write error" << std::endl;
            exit(1);
        }
        char inbuffer[4096];
        n = read(sockfd, inbuffer, sizeof(inbuffer));
        if (n < 0)
        {
            std::cout << "read error" << std::endl;
            exit(2);
        }
        inbuffer[n] = 0; // 这一步一定要有！
        std::cout << "服务器返回信息: " << inbuffer << std::endl;
    }
    close(sockfd);
}