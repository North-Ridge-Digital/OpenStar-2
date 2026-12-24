/* twc_thread.cpp - reconstructed from test_composite.arm.
 *
 * dispatcher.arm carries its own copy of this translation unit (strings at
 * dispatcher.strings.txt 0x15A08..0x15B48); the two versions may differ.
 * Assert line numbers are those passed to __assert_fail in the original; the `#line`
 * directives reproduce them (and the file name "twc_thread.cpp").
 */
#include <assert.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <iostream>

#include "twc_thread.h"

/* @0xBF24 */
void twc_thread::cleanup()
{
}

/* @0xBF28 */
bool twc_thread::is_stopped()
{
    return !running;
}

/* @0xBF34 */
unsigned int twc_thread::to_thread_depth()
{
    unsigned int wr = to_wr;
    unsigned int rd = to_rd;
    if (wr < rd)
        wr += to_thread_size;
    return wr - rd;
}

/* @0xC230  caller -> thread.  Blocks (if asked) until the thread has taken an entry. */
int twc_thread::send_to_thread(void *msg, bool block)
{
#line 108 "twc_thread.cpp"
    assert(to_thread_size > 1);
    assert(! pthread_equal(pthread_self(), id));
    unsigned int next = (to_wr + 1) % to_thread_size;
    if (to_rd == next) {
        if (!block)
            return -1;
        /* 0xC2D8: waits on the same semaphore the consumer posts after each read */
        while (to_rd == next)
            sem_wait(&to_sem);
    }
    to_queue[to_wr] = msg;
    to_wr = next;
    sem_post(&to_sem);
    return 0;
}

/* caller <- thread.  No `running` check: a caller blocking here after the thread
 * stopped waits forever (defect, kept). */
/* @0xC14C */
void *twc_thread::recv_from_thread(bool block)
{
#line 124 "twc_thread.cpp"
    assert(from_thread_size > 1);
    assert(! pthread_equal(pthread_self(), id));
    if (from_rd == from_wr) {
        if (!block)
            return NULL;
        while (from_rd == from_wr)
            sem_wait(&from_sem);
    }
    void *msg = from_queue[from_rd];
    from_rd = (from_rd + 1) % from_thread_size;
    sem_post(&from_sem);
    return msg;
}

/* @0xC068  thread -> caller */
int twc_thread::send_from_thread(void *msg, bool block)
{
#line 147 "twc_thread.cpp"
    assert(from_thread_size > 1);
    unsigned int next = (from_wr + 1) % from_thread_size;
    if (!running)
        return -1;
    if (from_rd == next) {
        if (!block)
            return -1;
        while (from_rd == next && running)
            sem_wait(&from_sem);
    }
    if (!running)
        return -1;
    from_queue[from_wr] = msg;
    from_wr = next;
    sem_post(&from_sem);
    return 0;
}

/* @0xBF80  thread <- caller */
void *twc_thread::recv_to_thread(bool block)
{
#line 166 "twc_thread.cpp"
    assert(to_thread_size > 1);
    if (!running)
        return NULL;
    if (to_rd == to_wr) {
        if (!block)
            return NULL;
        while (to_rd == to_wr && running)
            sem_wait(&to_sem);
    }
    if (!running)
        return NULL;
    void *msg = to_queue[to_rd];
    to_rd = (to_rd + 1) % to_thread_size;
    sem_post(&to_sem);
    return msg;
}

/* @0xC30C */
int twc_thread::setup(void *)
{
    std::cout << "twc_thread::setup" << std::endl;
    return 0;
}

/* D1/D2 (neither is virtual).  Defects kept: the semaphores are not
 * posted, so a thread blocked in sem_wait (recv_to_thread/send_from_thread with block=true)
 * never sees running == false and pthread_join hangs; the rings and semaphores are never
 * freed/destroyed. */
/* @0xC3E8 @0xC788 */
twc_thread::~twc_thread()
{
    std::cout << "Request thread " << name << " to stop" << std::endl;
    std::cout.flush();
    running = false;
    std::cout << "Waiting for thread " << name << " to stop" << std::endl;
    std::cout.flush();
    usleep(10000);
    pthread_join(id, NULL);
    std::cout << "Thread " << name << " has stopped" << std::endl;
    std::cout.flush();
}

/* @0xCB28  pthread entry: setup(arg), call_in_loop() while running, cleanup(). */
void *twc_thread::thread_main(void *self)
{
    twc_thread *t = (twc_thread *)self;

    sleep(1);
    std::cout << "Calling setup for thread " << t->name << std::endl;
    std::cout.flush();
    usleep(10000);
    if (t->setup(t->arg) != 0) {
        std::cerr << "Setup FAILED for thread " << t->name << std::endl;
        t->running = false;
        return NULL;
    }
    std::cout << "Entering run loop for thread " << t->name << std::endl;
    std::cout.flush();
    usleep(10000);
    while (t->running)
        t->call_in_loop();
    std::cout << "Calling cleanup for thread " << t->name << std::endl;
    std::cout.flush();
    usleep(10000);
    t->cleanup();
    std::cout << "Thread " << t->name << " done" << std::endl;
    usleep(10000);
    return NULL;
}

/* C2 (0xD010, used by composite_thread) and C1 (0xD43C).
 * priority goes into a SCHED_RR attribute object that is then NOT passed to pthread_create
 * (attr argument is NULL at 0xD3A4): the thread runs with the default policy (defect, kept).
 * The attribute is never destroyed.  Both setschedpolicy and setschedparam failures print
 * "FAILED to set pthread policy". */
/* @0xD010 @0xD43C */
twc_thread::twc_thread(const std::string &name_, int priority, void *arg_, int to_size, int from_size)
    : name(name_)
{
    pthread_attr_t attr;
    struct sched_param param;

    from_thread_size = from_size + 1;
    to_rd = 0;
    arg = arg_;
    to_wr = 0;
    to_thread_size = to_size + 1;
    from_rd = 0;
    from_wr = 0;
    running = true;
    if (to_size) {
        to_queue = new void *[to_size + 1];
        sem_init(&to_sem, 0, 0);
    }
    if (from_size) {
        from_queue = new void *[from_thread_size];
        sem_init(&from_sem, 0, 0);
    }
    if (pthread_attr_init(&attr) != 0) {
        std::cerr << "FAILED to create pthread attr" << std::endl;
        running = false;
        return;
    }
    if (pthread_attr_setschedpolicy(&attr, SCHED_RR) != 0) {
        std::cerr << "FAILED to set pthread policy" << std::endl;
        running = false;
        return;
    }
    param.sched_priority = priority;
    if (pthread_attr_setschedparam(&attr, &param) != 0) {
        std::cerr << "FAILED to set pthread policy" << std::endl;
        running = false;
        return;
    }
    std::cout << "Creating pthread " << name_ << std::endl;
    std::cout.flush();
    if (pthread_create(&id, NULL, thread_main, this) != 0) {
        std::cerr << "FAILED to create pthread" << std::endl;
        running = false;
    }
}
