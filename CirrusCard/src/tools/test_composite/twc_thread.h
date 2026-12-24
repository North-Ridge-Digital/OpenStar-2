/* twc_thread - base class for the card's worker threads (test_composite.arm, twc_thread.cpp).
 *
 * Reconstructed from test_composite.arm (Sourcery G++ Lite 2009q1-203, gcc 4.3.3).
 * dispatcher.arm links its own copy of twc_thread.cpp (strings at dispatcher.strings.txt
 * 0x15A08..0x15B48); that copy is reconstructed with the dispatcher and may differ.
 *
 * Layout (offsets from the code; vtable at 0xDF40 = { setup 0xC30C,
 * __cxa_pure_virtual (call_in_loop), cleanup 0xBF24 }; no virtual destructor):
 *   +0  vptr            +4  name (std::string)
 *   +8  to_thread_size  +12 to_queue   +16 to_rd   +20 to_wr   +24 to_sem (sem_t, 16 bytes)
 *   +40 from_thread_size +44 from_queue +48 from_rd +52 from_wr +56 from_sem
 *   +72 id (pthread_t)  +76 arg        +80 running (bool)
 * Each direction is a ring of void* with one free slot (size = requested + 1).  One semaphore
 * per ring is posted by both the producer and the consumer; whoever waits re-checks the indices.
 */
#ifndef TWC_THREAD_H
#define TWC_THREAD_H

#include <pthread.h>
#include <semaphore.h>
#include <string>

class twc_thread {
public:
    twc_thread(const std::string &name, int priority, void *arg, int to_size, int from_size);
    ~twc_thread();                       /* non-virtual in the original (not in the vtable) */

    virtual int setup(void *arg);        /* 0xC30C */
    virtual void call_in_loop() = 0;
    virtual void cleanup();              /* 0xBF24 (empty) */

    int send_to_thread(void *msg, bool block);       /* 0xC230 caller -> thread */
    void *recv_from_thread(bool block);              /* 0xC14C caller <- thread */
    int send_from_thread(void *msg, bool block);     /* 0xC068 thread -> caller */
    void *recv_to_thread(bool block);                /* 0xBF80 thread <- caller */

    bool is_stopped();                   /* 0xBF28 INFERRED name: !running */
    unsigned int to_thread_depth();      /* 0xBF34 INFERRED name: entries waiting in the to-ring */

protected:
    static void *thread_main(void *self);   /* 0xCB28 pthread entry (IDA: start_routine) */

    std::string name;
    unsigned int to_thread_size;
    void **to_queue;
    volatile unsigned int to_rd;
    volatile unsigned int to_wr;
    sem_t to_sem;
    unsigned int from_thread_size;
    void **from_queue;
    volatile unsigned int from_rd;
    volatile unsigned int from_wr;
    sem_t from_sem;
    pthread_t id;
    void *arg;
    volatile bool running;  /* indices and flag volatile: the original reloads them on every use */
};

#endif
