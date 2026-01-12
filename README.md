# 高性能网络库

## 简介

在这个实验中，你将实现一个高性能网络库的核心组件。你的实现必须通过提供的 38 个测试用例。

该网络库基于 Reactor 模式，使用 epoll 实现 I/O 多路复用。完成实验后，你将掌握事件驱动编程、并发控制和高性能服务器设计。

## 开始

克隆代码后运行测试：

```bash
$ ./run_tests.sh
```

你会看到大量测试失败。你的任务是实现 `src/` 目录下的 TODO 部分，使所有测试通过。

## Lab 1: Buffer

**时间**: 2-3 小时

实现一个自动扩容的缓冲区。Buffer 管理一块连续内存，通过 `readIndex_` 和 `writeIndex_` 跟踪读写位置。

**你的任务**：
- 实现 `append()` - 添加数据，必要时自动扩容
- 实现 `retrieve()` / `retrieveAll()` - 读取数据
- 实现 `readableBytes()` / `writableBytes()` - 返回可读/可写字节数

**测试**：
```bash
$ ./run_tests.sh --filter "BufferTest.*"
```

**提示**：
- 优先通过移动数据到前面来获得空间，避免频繁扩容
- `retrieve()` 后如果读完所有数据，重置索引到 `kPrependSize`

## Lab 2: EventLoop

**时间**: 3-4 小时

实现 Reactor 模式的事件循环。EventLoop 在一个线程中运行，处理 I/O 事件和用户回调。

**你的任务**：
- 实现 `loop()` - 事件循环主函数
- 实现 `runInLoop(cb)` - 如果在 loop 线程则直接执行，否则加入队列
- 实现 `queueInLoop(cb)` - 将回调加入队列
- 实现 `wakeup()` - 通过 eventfd 唤醒 epoll_wait

**测试**：
```bash
$ ./run_tests.sh --filter "EventLoopTest.*"
```

**提示**：
- 使用 `eventfd()` 实现跨线程唤醒
- `doPendingFunctors()` 中使用 swap 技巧减少临界区
- 注意 `pendingFunctors_` 的线程安全

## Lab 3: Channel & EPollPoller

**时间**: 8-12 小时

实现 Channel（事件分发器）和 EPollPoller（epoll 封装）。这是最困难的部分。

**你的任务**：

**Channel**:
- 实现 `handleEvent()` - 根据 revents 调用对应回调
- 实现 `update()` - 通知 EventLoop 更新关注的事件

**EPollPoller**:
- 实现 `poll()` - 调用 epoll_wait，填充 activeChannels
- 实现 `updateChannel()` - 根据 Channel 状态执行 ADD/MOD/DEL 操作
- 实现 `removeChannel()` - 从 epoll 中移除 Channel

**测试**：
```bash
$ ./run_tests.sh --filter "ChannelTest.*"
```

**关键点**：

Channel 有三个状态：
```
kNew = -1      // 从未添加到 Poller
kAdded = 1     // 已在 Poller 中
kDeleted = 2   // 已从 Poller 中删除
```

在 `updateChannel()` 中：
- 如果 `index == kNew`，执行 `EPOLL_CTL_ADD`
- 如果 `index == kAdded` 且 `isNoneEvent()`，执行 `EPOLL_CTL_DEL`
- 如果 `index == kAdded` 且有事件，执行 `EPOLL_CTL_MOD`

**提示**：
- 使用 `epoll_event.data.ptr` 保存 Channel 指针
- 在 `fillActiveChannels()` 中调用 `channel->set_revents()`

## Lab 4: Integration

**时间**: 4-6 小时

完成 Socket 和 InetAddress 的实现，确保所有模块协同工作。

**你的任务**：
- 实现 `Socket::bindAddress()` / `listen()` / `accept()`
- 实现 `InetAddress` 的构造函数和地址转换函数
- 确保所有 38 个测试通过

**测试**：
```bash
$ ./run_tests.sh
```

**性能要求**：
- 能够处理 10000+ 并发任务
- 吞吐量 > 50000 ops/s

## 实现建议

### Buffer 扩容策略

```cpp
if (writableBytes() < len) {
    if (writableBytes() + prependableBytes() >= len + kPrependSize) {
        // 移动数据到前面
        size_t readable = readableBytes();
        std::copy(begin() + readIndex_, begin() + writeIndex_,
                  begin() + kPrependSize);
        readIndex_ = kPrependSize;
        writeIndex_ = readIndex_ + readable;
    } else {
        // 扩容
        buffer_.resize(writeIndex_ + len);
    }
}
```

### EventLoop 唤醒

```cpp
wakeupFd_ = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);

void wakeup() {
    uint64_t one = 1;
    write(wakeupFd_, &one, sizeof one);
}

void handleRead() {
    uint64_t one = 1;
    read(wakeupFd_, &one, sizeof one);
}
```

### EPollPoller 更新

```cpp
void EPollPoller::updateChannel(Channel* channel) {
    int index = channel->index();
    int fd = channel->fd();
    
    if (index == kNew || index == kDeleted) {
        if (index == kNew) {
            channels_[fd] = channel;
        }
        channel->set_index(kAdded);
        update(EPOLL_CTL_ADD, channel);
    } else {
        if (channel->isNoneEvent()) {
            update(EPOLL_CTL_DEL, channel);
            channel->set_index(kDeleted);
        } else {
            update(EPOLL_CTL_MOD, channel);
        }
    }
}
```

## 调试

**测试超时**：
如果测试卡住，检查 `EventLoop::loop()` 是否正确实现退出逻辑。最小可用版本：

```cpp
void EventLoop::loop() {
    looping_ = true;
    while (!quit_) {
        doPendingFunctors();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    looping_ = false;
}
```

**段错误**：
使用 GDB：
```bash
$ gdb ./build/bin/run_tests
(gdb) run --gtest_filter='BufferTest.*'
(gdb) bt
```

**系统调用跟踪**：
```bash
$ strace -e epoll_ctl,epoll_wait ./build/bin/run_tests 2>&1 | less
```

**内存检查**：
```bash
$ valgrind --leak-check=full ./build/bin/run_tests
```

## 常见问题

**Q: 测试报错 "EventLoop created in wrong thread"**

A: EventLoop 只能在创建它的线程中调用 `loop()`。检查线程 ID。

**Q: epoll_ctl 返回 EPERM**

A: 传入的 fd 无效。检查 `epollfd_` 是否创建成功。

**Q: 测试随机失败**

A: 竞态条件。给 `pendingFunctors_` 的所有访问加锁。

**Q: Buffer 测试失败**

A: 检查索引更新逻辑。打印 `readIndex_` 和 `writeIndex_` 调试。

## 资源

- Linux man pages: `man epoll`, `man eventfd`
- muduo 网络库：https://github.com/chenshuo/muduo
- 《Linux 多线程服务端编程》陈硕

## 提交

每个 Lab 完成后提交：
1. 源代码（`src/` 目录）
2. 测试输出（运行 `./run_tests.sh > results.txt 2>&1`）

确保最终所有 38 个测试通过：

```
[==========] Running 38 tests from 4 test suites.
[  PASSED  ] 38 tests.
```

---

改编自 muduo 网络库。测试框架受 MIT 6.824 启发。
