/*
 * Copyright (c) 2020 - 2026 ThorVG project. All rights reserved.

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */


#include "tvgArray.h"
#include "tvgTaskScheduler.h"

#ifdef THORVG_THREAD_SUPPORT
    #include <atomic>
    #include <thread>
#endif

/************************************************************************/
/* Internal Class Implementation                                        */
/************************************************************************/

namespace tvg
{

#ifdef THORVG_THREAD_SUPPORT

static thread_local uint32_t _tid = 0;  // 1 ~ n on the workers, 0 on the other threads

struct TaskQueue
{
    thread                   worker;
    Inlist<Task>             taskDeque;
    mutex                    mtx;
    condition_variable       ready;
    bool                     done = false;

    // try to get a task without waiting
    bool tryPop(Task** task)
    {
        unique_lock<mutex> lock{mtx, try_to_lock};
        if (!lock || taskDeque.empty()) return false;
        *task = taskDeque.front();
        return true;
    }

    // wait for an available task
    bool pop(Task** task)
    {
        unique_lock<mutex> lock{mtx};

        while (taskDeque.empty() && !done) {
            ready.wait(lock);
        }

        if (taskDeque.empty()) return false;

        *task = taskDeque.front();
        return true;
    }

    // try to enqueue a task without waiting
    bool tryPush(Task* task)
    {
        {
            unique_lock<mutex> lock{mtx, try_to_lock};
            if (!lock) return false;
            taskDeque.back(task);
        }
        ready.notify_one();
        return true;
    }

    // wait for the lock to enqueue a task
    void push(Task* task)
    {
        {
            lock_guard<mutex> lock{mtx};
            taskDeque.back(task);
        }
        ready.notify_one();
    }

    void complete()
    {
        {
            lock_guard<mutex> lock{mtx};
            done = true;
        }
        ready.notify_all();
    }
};

struct TaskSchedulerImpl
{
    Array<TaskQueue*>              taskQueues;
    atomic<uint32_t>               idx{0};

    TaskSchedulerImpl(uint32_t threadCnt)
    {
        taskQueues.reserve(threadCnt);

        for (uint32_t i = 0; i < threadCnt; ++i) {
            taskQueues.push(new TaskQueue);
        }
        for (uint32_t i = 0; i < threadCnt; ++i) {
            taskQueues[i]->worker = thread([&, i] { run(i); });
        }
    }

    ~TaskSchedulerImpl()
    {
        for (auto& p : taskQueues) {
            p->complete();
        }
        for (auto& p : taskQueues) {
            p->worker.join();
        }
        for (auto& p : taskQueues) {
            delete (p);
        }
    }

    void complete(Task* task)
    {
        lock_guard<mutex> lock(task->mtx);

        for (auto waiter : task->nexts) {
            bool runnable;
            {
                lock_guard<mutex> lock(waiter->mtx);
                runnable = (--waiter->deps == 0 && waiter->pending);
            }
            if (runnable) enqueue(waiter);
        }
        task->nexts.clear();
        task->ready = true;
        task->cv.notify_all();  // a loader can be shared, so can its waiters
    }

    void run(unsigned i)
    {
        Task* task;
        _tid = i + 1;

        // thread loop
        while (true) {
            auto success = false;
            // try to steal a task for load balancing
            for (uint32_t x = 0; x < taskQueues.count; ++x) {
                if (taskQueues[(i + x) % taskQueues.count]->tryPop(&task)) {
                    success = true;
                    break;
                }
            }
            if (!success && !taskQueues[i]->pop(&task)) break;
            task->run(_tid);
            complete(task);
        }
    }

    void enqueue(Task* task)
    {
        auto i = idx.fetch_add(1, memory_order_relaxed);
        for (uint32_t n = 0; n < taskQueues.count; ++n) {
            if (taskQueues[(i + n) % taskQueues.count]->tryPush(task)) return;
        }
        taskQueues[i % taskQueues.count]->push(task);
    }

    void request(Task* task)
    {
        if (taskQueues.empty()) task->run(0);  // sync
        else if (!task->prepare()) return;     // wait for the dependencies
        else if (_tid == 0) enqueue(task);     // async
        else {
            // a worker may wait for the task it requests. don't leave it in a queue nobody serves.
            task->run(_tid);
            complete(task);
        }
    }

    uint32_t threadCnt()
    {
        return taskQueues.count;
    }
};

#else //THORVG_THREAD_SUPPORT

struct TaskSchedulerImpl
{
    TaskSchedulerImpl(TVG_UNUSED uint32_t threadCnt) {}
    void request(Task* task) { task->run(0); }
    uint32_t threadCnt() { return 0; }
};

#endif //THORVG_THREAD_SUPPORT

}  // namespace tvg

/************************************************************************/
/* External Class Implementation                                        */
/************************************************************************/

static TaskSchedulerImpl* _inst = nullptr;

void TaskScheduler::init(uint32_t threads)
{
    if (_inst) return;
    _inst = new TaskSchedulerImpl(threads);
}


void TaskScheduler::term()
{
    delete(_inst);
    _inst = nullptr;
}


void TaskScheduler::request(Task* task)
{
    if (_inst) _inst->request(task);
}


uint32_t TaskScheduler::threads()
{
    return _inst ? _inst->threadCnt() : 0;
}
