/*
 * twc_thread.cpp -- reconstructed from dispatcher.arm 6.15.0.5692 (0x10E98 .. 0x127D8).
 *
 * Every function carries the address of its original. The assert line numbers of the
 * original (0x6C, 0x6D, 0x7C, 0x7D, 0x93, 0xA6) are reproduced by the line layout of this
 * file; tools/check_assert_lines.py checks them.
 *
 * Original behaviour kept on purpose:
 *  - the constructor builds a pthread attribute with SCHED_RR and the requested priority
 *    and then passes NULL to pthread_create, so the thread runs with default scheduling;
 *    a failure to build the attribute only aborts thread creation;
 *  - the thread is started from the base-class constructor; run() sleeps 1 s before it
 *    calls the virtual setup(), by which time the derived constructor has finished;
 *  - the queues use one semaphore per direction that is posted on both put and get.
 */
#include "twc_thread.h"

#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include <iostream>

/* @0x10E98 */
void twc_thread::cleanup()
{
}

/* @0x10E9C */
bool twc_thread::stopped()
{
    return !running;
}

/* @0x10EA8 */
unsigned twc_thread::to_thread_depth()
{
    unsigned wr = to_wr;
    if (wr < to_rd)
        wr += to_thread_size;
    return wr - to_rd;
}

/* Called from another thread: queue a pointer for this thread. */




























































/* @0x111A4 */
int twc_thread::send_to_thread(void *msg, bool wait)
{
    assert(to_thread_size > 1);
    assert(! pthread_equal(pthread_self(), id));
    unsigned next = (to_wr + 1) % to_thread_size;
    while (next == to_rd) {
        if (!wait)
            return -1;
        sem_wait(&to_sem);
    }
    to_thread[to_wr] = msg;
    to_wr = next;
    sem_post(&to_sem);
    return 0;
}
/* @0x110C0  called from another thread: take a pointer this thread has handed back */
void *twc_thread::recv_from_thread(bool wait)
{
    assert(from_thread_size > 1);
    assert(! pthread_equal(pthread_self(), id));
    if (from_rd == from_wr) {
        if (!wait)
            return 0;
        while (from_rd == from_wr)
            sem_wait(&from_sem);
    }
    void *msg = from_thread[from_rd];
    from_rd = (from_rd + 1) % from_thread_size;
    sem_post(&from_sem);
    return msg;
}



/* Called by this thread: hand a pointer back to the other thread. */



/* @0x10FDC */
int twc_thread::send_from_thread(void *msg, bool wait)
{
    assert(from_thread_size > 1);
    unsigned next = (from_wr + 1) % from_thread_size;
    if (!running)
        return -1;
    while (next == from_rd && running) {
        if (!wait)
            return -1;
        sem_wait(&from_sem);
    }
    if (!running)
        return -1;
    from_thread[from_wr] = msg;
    from_wr = next;
    sem_post(&from_sem);
    return 0;
}
/* @0x10EF4  called by this thread: take the next queued pointer */
void *twc_thread::recv_to_thread(bool wait)
{
    assert(to_thread_size > 1);
    if (!running)
        return 0;
    if (to_rd == to_wr) {
        if (!wait)
            return 0;
        while (to_rd == to_wr && running)
            sem_wait(&to_sem);
    }
    if (!running)
        return 0;
    void *msg = to_thread[to_rd];
    to_rd = (to_rd + 1) % to_thread_size;
    sem_post(&to_sem);
    return msg;
}

/* @0x11280 */
int twc_thread::setup(void *arg)
{
    std::cout << "twc_thread::setup" << std::endl;
    return 0;
}

/* Base and complete destructors (D2/D1) are identical. */
/* @0x1135C @0x116FC */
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

/* @0x11A9C start_routine */
void *twc_thread::run(void *arg)
{
    twc_thread *t = static_cast<twc_thread *>(arg);

    sleep(1);
    std::cout << "Calling setup for thread " << t->name << std::endl;
    std::cout.flush();
    usleep(10000);
    if (t->setup(t->setup_arg) != 0) {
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

/* Base and complete constructors (C2/C1) are identical. */
/* @0x11F84 @0x123B0 */
twc_thread::twc_thread(const std::string &name, int priority, void *setup_arg,
                       unsigned to_thread_size, unsigned from_thread_size)
    : name(name),
      to_thread_size(to_thread_size + 1),
      to_rd(0),
      to_wr(0),
      from_thread_size(from_thread_size + 1),
      from_rd(0),
      from_wr(0),
      setup_arg(setup_arg),
      running(true)
{
    if (to_thread_size) {
        to_thread = new void *[this->to_thread_size];
        sem_init(&to_sem, 0, 0);
    }
    if (from_thread_size) {
        from_thread = new void *[this->from_thread_size];
        sem_init(&from_sem, 0, 0);
    }

    pthread_attr_t attr;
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
    struct sched_param param;
    param.sched_priority = priority;
    if (pthread_attr_setschedparam(&attr, &param) != 0) {
        /* original: the same message as for the policy */
        std::cerr << "FAILED to set pthread policy" << std::endl;
        running = false;
        return;
    }
    std::cout << "Creating pthread " << name << std::endl;
    std::cout.flush();
    /* original defect: attr is built and then not used */
    if (pthread_create(&id, NULL, run, this) != 0) {
        std::cerr << "FAILED to create pthread" << std::endl;
        running = false;
    }
}
