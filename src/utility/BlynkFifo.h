/**
 * @file       BlynkFifo.h
 * @author     Volodymyr Shymanskyy
 * @license    This project is released under the MIT License (MIT)
 * @copyright  Copyright (c) 2015 Volodymyr Shymanskyy
 * @date       Feb 2015
 * @brief      FIFO implementation
 *
 */

#ifndef BlynkFifo_h
#define BlynkFifo_h

#include <Blynk/BlynkUtility.h>

template <class T, unsigned N>
class BlynkFifo
{
public:
    BlynkFifo()
    {
        clear();
    }

    void clear()
    {
        _r = 0;
        _w = 0;
    }

    ~BlynkFifo(void)
    {}

    // writing thread/context API
    //-------------------------------------------------------------

    bool writeable(void)
    {
        return free() > 0;
    }

    int free(void)
    {
        int s = _r - _w;
        if (s <= 0)
            s += N;
        return s - 1;
    }

    /**
     * @brief Put a single element (blocking parameter for API consistency).
     * @param c        Element to enqueue.
     * @param blocking true  = busy-wait until space is available (legacy default).
     *                 false = return immediately if the buffer is full.
     * @return The element on success; a default-constructed T() when
     *         non-blocking and the buffer was full.
     * @note   Prefer tryPut() when you need an unambiguous success/failure result.
     * @warning Never call with blocking=true from an ISR or a time-critical
     *          callback — the busy-wait will deadlock and may trigger a
     *          watchdog reset.
     */
    T put(const T& c, bool blocking = true)
    {
        int i = _w;
        int j = i;
        i = _inc(i);
        while (i == _r) {       // buffer full
            if (!blocking)
                return T();     // non-blocking: bail out with default value
            BlynkDelay(0);      // yield to watchdog / RTOS idle task
        }
        _b[j] = c;
        _w = i;
        return c;
    }

    /**
     * @brief Non-blocking single-element put with explicit success indicator.
     * @return true if the element was enqueued; false if the buffer was full.
     * @note   Safe to call from any context, including ISRs.
     */
    bool tryPut(const T& c)
    {
        int i = _w;
        int j = i;
        i = _inc(i);
        if (i == _r)
            return false;       // full — no wait, no spin
        _b[j] = c;
        _w = i;
        return true;
    }

    int put(const T* p, int n, bool blocking = false)
    {
        int c = n;
        while (c)
        {
            int f;
            while ((f = free()) == 0) // wait for space
            {
                if (!blocking) return n - c; // no more space and not blocking
                BlynkDelay(0);              // yield to watchdog / RTOS idle task
            }
            // check free space
            if (c < f) f = c;
            int w = _w;
            int m = N - w;
            // check wrap
            if (f > m) f = m;
            memcpy(&_b[w], p, f);
            _w = _inc(w, f);
            c -= f;
            p += f;
        }
        return n - c;
    }

    // reading thread/context API
    // --------------------------------------------------------

    bool readable(void)
    {
        return (_r != _w);
    }

    size_t size(void)
    {
        int s = _w - _r;
        if (s < 0)
            s += N;
        return s;
    }

    /**
     * @brief Get a single element (blocking parameter for API consistency).
     * @param blocking true  = busy-wait until data is available (legacy default).
     *                 false = return immediately if the buffer is empty.
     * @return The dequeued element on success; a default-constructed T() when
     *         non-blocking and the buffer was empty.
     * @note   Prefer tryGet() when you need an unambiguous success/failure result.
     */
    T get(bool blocking = true)
    {
        int r = _r;
        while (r == _w) {       // buffer empty
            if (!blocking)
                return T();     // non-blocking: bail out with default value
            BlynkDelay(0);      // yield to watchdog / RTOS idle task
        }
        T t = _b[r];
        _r = _inc(r);
        return t;
    }

    /**
     * @brief Non-blocking single-element get with explicit success indicator.
     * @param[out] out Receives the dequeued element on success.
     * @return true if an element was dequeued; false if the buffer was empty.
     */
    bool tryGet(T& out)
    {
        int r = _r;
        if (r == _w)
            return false;       // empty — no wait, no spin
        out = _b[r];
        _r = _inc(r);
        return true;
    }

    /**
     * @brief Peek at the front element without consuming it.
     * @param blocking true  = busy-wait until data is available (legacy default).
     *                 false = return immediately if the buffer is empty.
     * @return The front element if available; a default-constructed T() when
     *         non-blocking and the buffer was empty.
     */
    T peek(bool blocking = true)
    {
        int r = _r;
        while (r == _w) {
            if (!blocking)
                return T();
            BlynkDelay(0);
        }
        return _b[r];
    }

    int get(T* p, int n, bool blocking = false)
    {
        int c = n;
        while (c)
        {
            int f;
            for (;;) // wait for data
            {
                f = size();
                if (f)  break;        // data available
                if (!blocking) return n - c; // no data and not blocking
                BlynkDelay(0);       // yield to watchdog / RTOS idle task
            }
            // check available data
            if (c < f) f = c;
            int r = _r;
            int m = N - r;
            // check wrap
            if (f > m) f = m;
            memcpy(p, &_b[r], f);
            _r = _inc(r, f);
            c -= f;
            p += f;
        }
        return n - c;
    }

private:
    int _inc(int i, int n = 1)
    {
        return (i + n) % N;
    }

    T             _b[N];
    volatile int  _w;
    volatile int  _r;
};

#endif
