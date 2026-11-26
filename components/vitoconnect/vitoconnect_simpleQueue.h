/* SimpleQueue

Copyright 2019 Bert Melis

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

*/

/**
 * @file SimpleQueue.h
 * @brief SimpleQueue API
 *
 * A simple queue
 */

#pragma once

#include <stddef.h>

namespace esphome {
namespace vitoconnect {

/**
 * @brief Simple queue class.
 * 
 * @tparam T Type of the elements in the buffer.
 */
template <typename T>
class SimpleQueue {
 public:
  /**
   * @brief Construct a new SimpleQueue object.
   * 
   * @param size Maximum number of elements in the queue.
   */
  explicit SimpleQueue(size_t size) :
    _buffer(nullptr),
    _firstPosition(0),
    _nextPosition(0),
    _count(0),
    _size(size) {
      _buffer = new T[_size];
    }

  SimpleQueue(const SimpleQueue& obj) {
    _buffer = new T[obj._size];
    _firstPosition = obj._firstPosition;
    _nextPosition = obj._nextPosition;
    _count = obj._count;
    _size = obj._size;
    for (size_t i = 0; i < _count; ++i) {
      _buffer[i] = obj._buffer[i];
    }
  }

  /**
   * @brief Destroy the SimpleQueue object.
   * 
   * Note that when the buffer holds raw pointers, the actual objects 
   * will not be destroyed.
   * 
   */
  ~SimpleQueue() {
    delete[] _buffer;
  }

  /**
   * @brief Copies and adds an element to the queue. 
   * 
   * @param t Element to add.
   * @return true Element was successfully added.
   * @return false Element has not been added (eg. queue full).
   */
  bool push(T t) {
    if (_count < _size) {
      _buffer[_nextPosition++] = t;
      ++_count;
      if (_nextPosition == _size) {
        // rollover to front of array
        _nextPosition = 0;
      }
      return true;
    }
    return false;
  }

  /**
   * @brief Inserts an element directly behind the first element (local extension).
   *
   * The first element may be the request that is currently on the wire,
   * so it is never moved. The new element becomes the next one to be sent.
   * On an empty queue this behaves like `push()`.
   *
   * @param t Element to add.
   * @return true Element was added.
   * @return false Queue full.
   */
  bool insert_after_front(T t) {
    return insert_after_matching(t, [](const T&) { return false; });
  }

  /**
   * @brief Inserts an element behind the first element and behind all
   *        directly following elements for which `skip` returns true
   *        (local extension).
   *
   * Used for priority requests: a new priority request is placed behind
   * already waiting priority requests (FIFO among them), but in front of
   * normal requests. The first element is never moved because it may be
   * the request that is currently on the wire.
   *
   * @param t Element to add.
   * @param skip Predicate, true for elements the new one must stay behind.
   * @return true Element was added.
   * @return false Queue full.
   */
  template <typename Pred>
  bool insert_after_matching(T t, Pred skip) {
    if (_count == 0) return push(t);
    if (_count >= _size) return false;
    size_t pos = 1;
    while (pos < _count && skip(_buffer[(_firstPosition + pos) % _size])) ++pos;
    // Shift logical positions pos..count-1 one step back, starting at the end.
    for (size_t k = _count; k > pos; --k) {
      _buffer[(_firstPosition + k) % _size] = _buffer[(_firstPosition + k - 1) % _size];
    }
    _buffer[(_firstPosition + pos) % _size] = t;
    ++_count;
    _nextPosition = (_nextPosition + 1) % _size;
    return true;
  }

  /**
   * @brief Removes the first element from the queue.
   * 
   * This does not call the element's destructor.
   * 
   * `pop()` on an empty queue generates no error.
   * 
   */
  void pop() {
    if (_count > 0) {
      ++_firstPosition;
      if (_firstPosition == _size) {
        // rollover to front of array
        _firstPosition = 0;
      }
      --_count;
    }
  }

  /**
   * @brief Returns a pointer to the first element.
   * 
   * A pointer to the first element in the queue is returned.
   * To actually remove the element from the queue, call `pop()`.
   * 
   * @return T* Pointer to the first element. nullptr on an empty buffer.
   */
  T* front() const {
    if (_count > 0) {
      return &_buffer[_firstPosition];
    } else {
      return nullptr;
    }
  }

  /**
   * @brief Return the number of elements in the queue.
   * 
   * @return size_t number of elements.
   */
  size_t size() const {
    return _count;
  }

 private:
  T* _buffer;
  size_t _firstPosition;
  size_t _nextPosition;
  size_t _count;
  size_t _size;
};

}  // namespace vitoconnect
}  // namespace esphome
