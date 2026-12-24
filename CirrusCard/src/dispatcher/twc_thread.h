/*
 * twc_thread.h -- pthread wrapper with two single-producer/single-consumer pointer queues.
 *
 * Reconstructed from dispatcher.arm (6.15.0.5692). Class name, method names and the
 * file name come from the assert strings ("twc_thread.cpp", "int twc_thread::send_to_thread
 * (void*, bool)", ...) and from the RTTI name "10twc_thread". Member names are INFERRED
 * except to_thread_size / from_thread_size / id, which appear in the asserts.
 *
 * Layout (ARM EABI, g++ 4.3.3), checked in layout_check.cpp:
 *   +0 vptr  +4 name  +8 to_thread_size  +12 to_thread  +16 to_rd  +20 to_wr  +24 to_sem
 *   +40 from_thread_size  +44 from_thread  +48 from_rd  +52 from_wr  +56 from_sem
 *   +72 id  +76 setup_arg  +80 running      (dsize 81: derived classes start at +81/+82/+84)
 * vtable 0x15AC0: [0] setup 0x11280, [1] call_in_loop (pure), [2] cleanup 0x10E98.
 * There is no virtual destructor (the vtable has none; owners delete the derived type).
 */
#ifndef TWC_THREAD_H
#define TWC_THREAD_H

#include <pthread.h>
#include <semaphore.h>
#include <string>

class twc_thread
{
public:
    /* name: thread name for the log; priority: SCHED_RR priority (see the constructor for
     * why it has no effect); setup_arg: passed to setup(); to_/from_thread_size: queue
     * capacities (one slot is kept free, so the rings hold size+1 entries). */
    twc_thread(const std::string &name, int priority, void *setup_arg,
               unsigned to_thread_size, unsigned from_thread_size);
    ~twc_thread();

    virtual int setup(void *arg);
    virtual void call_in_loop() = 0;
    virtual void cleanup();                         /* 0x10E98, empty, not overridden */

    int send_to_thread(void *msg, bool wait);       /* other thread -> this thread */
    void *recv_to_thread(bool wait);                /* called by this thread */
    int send_from_thread(void *msg, bool wait);     /* this thread -> other thread */
    void *recv_from_thread(bool wait);              /* called by the other thread */

    bool stopped();                                 /* 0x10E9C */
    unsigned to_thread_depth();                     /* 0x10EA8 */

protected:
    static void *run(void *arg);                    /* 0x11A9C start_routine */

    std::string name;
    unsigned to_thread_size;
    void **to_thread;
    volatile unsigned to_rd;
    volatile unsigned to_wr;
    sem_t to_sem;
    unsigned from_thread_size;
    void **from_thread;
    volatile unsigned from_rd;
    volatile unsigned from_wr;
    sem_t from_sem;
    pthread_t id;
    void *setup_arg;
    volatile bool running;
};

#endif
