#include "Buffer.h"
#include <algorithm>
#include <cstring>

namespace netlib {

const size_t Buffer::kInitialSize;
const size_t Buffer::kPrependSize;

Buffer::Buffer(size_t initialSize)
    : buffer_(kPrependSize + initialSize),
      readIndex_(kPrependSize),
      writeIndex_(kPrependSize) {
}

size_t Buffer::readableBytes() const {
    // TODO: writeIndex_ - readIndex_
    return 0;
}

size_t Buffer::writableBytes() const {
    // TODO: buffer_.size() - writeIndex_
    return 0;
}

size_t Buffer::prependableBytes() const {
    return readIndex_;
}

const char* Buffer::peek() const {
    // TODO: 返回 buffer_[readIndex_] 的地址
    return nullptr;
}

std::string Buffer::retrieveAll() {
    // TODO: 取出所有数据，重置索引
    return "";
}

std::string Buffer::retrieve(size_t len) {
    // TODO: 取出 len 字节数据
    // 提示：如果 len >= readableBytes()，调用 retrieveAll()
    return "";
}

void Buffer::append(const std::string& str) {
    append(str.data(), str.size());
}

void Buffer::append(const char* data, size_t len) {
    // TODO: 追加数据
    // 提示：需要考虑空间不足时的扩容或移动
}

void Buffer::clear() {
    // TODO: 重置读写索引
}

size_t Buffer::size() const {
    return buffer_.size();
}

} // namespace netlib
