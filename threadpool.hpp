#pragma once
#include <iostream>
#include <pthread.h>
#include <queue>
#include <vector>
#include <string>
static const int defaultnum = 10;
struct Threadinfo
{
    pthread_t tid;
    std::string name;
};
template <class T>
class Threadpool
{
public:
    void Lock()
    {
        pthread_mutex_lock(&_mutex);
    }

    void Unlock()
    {
        pthread_mutex_unlock(&_mutex);
    }

    void Wakeup()
    {
        pthread_cond_signal(&_cond);
    }

    void ThreadSleep()
    {
        pthread_cond_wait(&_cond, &_mutex);
    }

    bool IsQueueEmpty()
    {
        return _task_queue.empty();
    }

public:
    Threadpool(int num = defaultnum)
        : _threads(num)
    {
        pthread_mutex_init(&_mutex, nullptr);
        pthread_cond_init(&_cond, nullptr);
    }

    ~Threadpool()
    {
        pthread_mutex_destroy(&_mutex);
        pthread_cond_destroy(&_cond);
    }

    static void *Handler(void *args)
    {
        Threadpool <T> *tp = static_cast<Threadpool <T> *>(args);
        // 要检测任务队列里面有没有任务，有任务就去处理，没有任务就睡眠
        while (1)
        {
            // 1.先检测有没有任务
            tp->Lock(); // 因为静态成员无法访问类内成员。
            while (tp->IsQueueEmpty())
            {
                // 没有任务就睡眠
                tp->ThreadSleep();
            }
            T t = tp->pop();
            tp->Unlock();
            // 2.处理任务，处理任务不能写在加锁之间？
            t();//这里因为是一个函数对象，所以能直接调用
        }
        return nullptr;
    }

    void Push(const T &t)
    {
        // 提供一个任务队列的push接口
        Lock();
        _task_queue.push(t);
        Wakeup();
        Unlock();
    }

    void Start()
    {
        int num = _threads.size();
        for (int i = 0; i < num; i++)
        {
            _threads[i].name = "thread" + std::to_string(i + 1);      // 给线程起名字
            pthread_create(&_threads[i].tid, nullptr, Handler, this); // 因为这里要直接传递对象
            pthread_detach(_threads[i].tid);
        }
    }

    static Threadpool<T>* GetInstance()
    {
        if (tp_==nullptr)
        {
            pthread_mutex_lock(&lock_);
            if (nullptr==tp_)
            {
                std::cout<<"create succeeed"<<std::endl;
                tp_=new Threadpool<T>();
            }
            pthread_mutex_unlock(&lock_);
        }
        return tp_;
    }

    T pop()
    {
        T t = _task_queue.front();
        _task_queue.pop();
        return t;
    }



private:
    std::vector<Threadinfo> _threads;
    std::queue<T> _task_queue;

    pthread_mutex_t _mutex; // 互斥锁，如果线程正在从任务队列拿任务，保证唯一性。
    pthread_cond_t _cond;   // 环境变量，决定醒来的时候

    static Threadpool<T> *tp_;
    static pthread_mutex_t lock_;//这是为何要第二把锁？
};