#include "Buffer.h"
#include <gtest/gtest.h>
#include <cstring>

using namespace netlib;

// ==================== Buffer 测试用例 ====================
// 这些测试用例用于验证你的 Buffer 实现是否正确

class BufferTest : public ::testing::Test {
protected:
    void SetUp() override {
        buffer_ = std::make_unique<Buffer>();
    }

    void TearDown() override {
        buffer_.reset();
    }

    std::unique_ptr<Buffer> buffer_;
};

// 测试1: 初始状态检查
// 验证Buffer创建后的初始状态是否正确
TEST_F(BufferTest, InitialState) {
    EXPECT_EQ(buffer_->readableBytes(), 0) 
        << "[FAIL] New Buffer should have 0 readable bytes";
    EXPECT_EQ(buffer_->writableBytes(), Buffer::kInitialSize) 
        << "[FAIL] New Buffer should have kInitialSize writable bytes";
    EXPECT_EQ(buffer_->prependableBytes(), Buffer::kPrependSize) 
        << "[FAIL] New Buffer should have kPrependSize prependable bytes";
}

// 测试2: 基本的append操作
// 验证能否正确追加字符串
TEST_F(BufferTest, AppendString) {
    std::string testData = "Hello, World!";
    buffer_->append(testData);
    
    EXPECT_EQ(buffer_->readableBytes(), testData.size()) 
        << "[FAIL] readable bytes should equal appended data length";
    EXPECT_EQ(std::string(buffer_->peek(), buffer_->readableBytes()), testData) 
        << "[FAIL] peek() should return correct data pointer";
}

// 测试3: 多次append操作
// 验证连续追加多个字符串
TEST_F(BufferTest, AppendMultiple) {
    buffer_->append("Hello, ");
    buffer_->append("World!");
    
    EXPECT_EQ(buffer_->readableBytes(), 13) 
        << "[FAIL] readable bytes should be sum of all appended data";
    
    std::string result = buffer_->retrieveAll();
    EXPECT_EQ(result, "Hello, World!") 
        << "[FAIL] retrieveAll() should return all appended data";
}

// 测试4: retrieveAll操作
// 验证取出所有数据后Buffer是否正确重置
TEST_F(BufferTest, RetrieveAll) {
    std::string testData = "Test Data";
    buffer_->append(testData);
    
    std::string result = buffer_->retrieveAll();
    EXPECT_EQ(result, testData) 
        << "[FAIL] retrieveAll() should return all data";
    EXPECT_EQ(buffer_->readableBytes(), 0) 
        << "[FAIL] No readable data after retrieveAll()";
}

// 测试5: 部分读取
// 验证能否正确读取指定长度的数据
TEST_F(BufferTest, RetrievePartial) {
    buffer_->append("Hello, World!");
    
    std::string part1 = buffer_->retrieve(7);
    EXPECT_EQ(part1, "Hello, ") 
        << "[FAIL] retrieve(7) should return first 7 bytes";
    EXPECT_EQ(buffer_->readableBytes(), 6) 
        << "[FAIL] 6 bytes should remain after retrieve(7)";
    
    std::string part2 = buffer_->retrieveAll();
    EXPECT_EQ(part2, "World!") 
        << "[FAIL] retrieveAll() should return remaining data";
}

// 测试6: 缓冲区自动扩容
// 验证追加大量数据时缓冲区能否自动扩展
TEST_F(BufferTest, AutoGrow) {
    // 追加超过初始大小的数据
    std::string largeData(2048, 'A');
    buffer_->append(largeData);
    
    EXPECT_EQ(buffer_->readableBytes(), 2048) 
        << "[FAIL] Should store data larger than initial size";
    EXPECT_GE(buffer_->size(), 2048 + Buffer::kPrependSize) 
        << "[FAIL] Buffer should auto-expand";
    
    std::string result = buffer_->retrieveAll();
    EXPECT_EQ(result, largeData) 
        << "[FAIL] Data should remain intact after expansion";
}

// 测试7: clear操作
// 验证clear能否正确清空缓冲区
TEST_F(BufferTest, Clear) {
    buffer_->append("Some data");
    EXPECT_GT(buffer_->readableBytes(), 0);
    
    buffer_->clear();
    EXPECT_EQ(buffer_->readableBytes(), 0) 
        << "[FAIL] No readable data after clear()";
}

// 测试8: 重复使用缓冲区
// 验证Buffer能否正确地重复使用（空间复用）
TEST_F(BufferTest, Reuse) {
    for (int i = 0; i < 100; ++i) {
        buffer_->append("test");
        std::string result = buffer_->retrieve(4);
        EXPECT_EQ(result, "test") 
            << "第" << i << "次重复使用失败";
    }
    EXPECT_EQ(buffer_->readableBytes(), 0) 
        << "[FAIL] No residual data after reuse";
}

// 测试9: 处理二进制数据（包含\0）
// 验证Buffer能否正确处理二进制数据
TEST_F(BufferTest, BinaryData) {
    char binaryData[] = {0x01, 0x02, 0x03, 0x04, 0x00, 0x05, 0x06};
    buffer_->append(binaryData, sizeof(binaryData));
    
    EXPECT_EQ(buffer_->readableBytes(), sizeof(binaryData)) 
        << "[FAIL] Should store binary data with \\0";
    
    std::string result = buffer_->retrieve(sizeof(binaryData));
    EXPECT_EQ(result.size(), sizeof(binaryData)) 
        << "[FAIL] Retrieved data length should be correct";
    EXPECT_EQ(memcmp(result.data(), binaryData, sizeof(binaryData)), 0) 
        << "[FAIL] Binary data should be intact";
}

// 测试10: 空数据操作
// 验证对空Buffer的操作是否安全
TEST_F(BufferTest, EmptyOperations) {
    EXPECT_EQ(buffer_->retrieveAll(), "") 
        << "[FAIL] retrieveAll() on empty Buffer should return empty string";
    EXPECT_EQ(buffer_->retrieve(100), "") 
        << "[FAIL] retrieve() on empty Buffer should return empty string";
    
    buffer_->clear();  // 清空已经为空的buffer
    EXPECT_EQ(buffer_->readableBytes(), 0);
}

// 测试11: 大量小数据追加
// 验证频繁追加小数据的性能和正确性
TEST_F(BufferTest, ManySmallAppends) {
    std::string expected;
    for (int i = 0; i < 1000; ++i) {
        std::string data = std::to_string(i) + ",";
        buffer_->append(data);
        expected += data;
    }
    
    std::string result = buffer_->retrieveAll();
    EXPECT_EQ(result, expected) 
        << "[FAIL] Order should be preserved after many small appends";
}

// 测试12: retrieve超过可读范围
// 验证请求读取的数据超过实际可读数据时的行为
TEST_F(BufferTest, RetrieveMoreThanAvailable) {
    buffer_->append("short");
    
    std::string result = buffer_->retrieve(1000);
    EXPECT_EQ(result, "short") 
        << "[FAIL] retrieve() beyond available should return all data";
    EXPECT_EQ(buffer_->readableBytes(), 0) 
        << "[FAIL] Should clear all data";
}

// 性能参考测试（不计入通过/失败）
TEST_F(BufferTest, PerformanceReference) {
    const int iterations = 10000;
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < iterations; ++i) {
        buffer_->append("test data for performance");
        buffer_->retrieveAll();
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "完成 " << iterations << " 次 append/retrieve 操作耗时: " 
              << duration.count() << " ms" << std::endl;
}

