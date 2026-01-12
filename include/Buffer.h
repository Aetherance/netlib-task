#ifndef NETLIB_BUFFER_H
#define NETLIB_BUFFER_H

#include <vector>
#include <string>
#include <cstddef>

namespace netlib {

class Buffer {
public:
    static const size_t kInitialSize = 1024;
    static const size_t kPrependSize = 8;

    explicit Buffer(size_t initialSize = kInitialSize);
    ~Buffer() = default;

    size_t readableBytes() const;
    size_t writableBytes() const;
    size_t prependableBytes() const;
    const char* peek() const;

    std::string retrieveAll();
    std::string retrieve(size_t len);

    void append(const std::string& str);
    void append(const char* data, size_t len);
    void clear();
    size_t size() const;

private:
    std::vector<char> buffer_;
    size_t readIndex_;
    size_t writeIndex_;
};

} // namespace netlib

#endif // NETLIB_BUFFER_H
