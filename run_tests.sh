#!/bin/bash

# NetLib 测试框架运行脚本
# 用于编译和运行测试用例

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 打印带颜色的消息
print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 项目根目录
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_ROOT}/build"

# 解析命令行参数
BUILD_TYPE="Debug"
VERBOSE=false
CLEAN=false
TEST_FILTER=""
TIMEOUT=30

while [[ $# -gt 0 ]]; do
    case $1 in
        --release)
            BUILD_TYPE="Release"
            shift
            ;;
        --verbose|-v)
            VERBOSE=true
            shift
            ;;
        --clean)
            CLEAN=true
            shift
            ;;
        --filter)
            TEST_FILTER="$2"
            shift 2
            ;;
        --timeout)
            TIMEOUT="$2"
            shift 2
            ;;
        --help|-h)
            echo "用法: $0 [选项]"
            echo ""
            echo "选项:"
            echo "  --release        使用Release模式编译（默认Debug）"
            echo "  --verbose, -v    显示详细输出"
            echo "  --clean          清理构建目录后重新编译"
            echo "  --filter <模式>  只运行匹配的测试用例"
            echo "  --timeout <秒>   设置测试超时时间（默认30秒）"
            echo "  --help, -h       显示此帮助信息"
            echo ""
            echo "示例:"
            echo "  $0                          # 运行所有测试"
            echo "  $0 --filter BufferTest.*    # 只运行Buffer相关测试"
            echo "  $0 --verbose                # 显示详细输出"
            echo "  $0 --clean --release        # 清理后以Release模式编译"
            exit 0
            ;;
        *)
            print_error "未知参数: $1"
            echo "使用 --help 查看帮助"
            exit 1
            ;;
    esac
done

# 清理构建目录
if [ "$CLEAN" = true ] && [ -d "$BUILD_DIR" ]; then
    print_info "清理构建目录..."
    rm -rf "$BUILD_DIR"
fi

# 创建构建目录
if [ ! -d "$BUILD_DIR" ]; then
    print_info "创建构建目录..."
    mkdir -p "$BUILD_DIR"
fi

# 进入构建目录
cd "$BUILD_DIR"

# 配置CMake
print_info "配置CMake（构建类型: ${BUILD_TYPE}）..."
cmake -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
      -DBUILD_TESTS=ON \
      "$PROJECT_ROOT"

# 编译
print_info "编译项目..."
if [ "$VERBOSE" = true ]; then
    make VERBOSE=1
else
    make -j$(nproc)
fi

if [ $? -ne 0 ]; then
    print_error "编译失败"
    exit 1
fi

print_success "编译成功"

# 运行测试
print_info "运行测试（超时时间: ${TIMEOUT}秒）..."
echo ""

TEST_CMD="./bin/run_tests"

if [ -n "$TEST_FILTER" ]; then
    TEST_CMD="$TEST_CMD --gtest_filter=$TEST_FILTER"
fi

if [ "$VERBOSE" = true ]; then
    TEST_CMD="$TEST_CMD --gtest_print_time=1"
fi

TEST_CMD="$TEST_CMD --gtest_color=yes"

# 使用 timeout 命令防止测试卡住
if command -v timeout >/dev/null 2>&1; then
    timeout ${TIMEOUT}s $TEST_CMD
    TEST_RESULT=$?
    
    if [ $TEST_RESULT -eq 124 ]; then
        echo ""
        echo -e "${RED}┌─────────────────────────────────────────────────┐${NC}"
        echo -e "${RED}│  ⚠️  TIMEOUT: Process killed after ${TIMEOUT}s       │${NC}"
        echo -e "${RED}└─────────────────────────────────────────────────┘${NC}"
        echo ""
        echo -e "${YELLOW}[DIAGNOSIS]${NC}"
        echo "  → Infinite loop detected in EventLoop::loop()"
        echo "  → Thread blocked, quit_ flag not checked"
        echo "  → Event loop stuck in epoll_wait() or sleep()"
        echo ""
        echo -e "${BLUE}[DEBUG HINTS]${NC}"
        echo "  \$ gdb ./build/bin/run_tests"
        echo "  (gdb) thread apply all bt    # 查看所有线程堆栈"
        echo "  (gdb) info threads            # 线程状态"
        echo ""
        echo -e "${GREEN}[WORKAROUND]${NC}"
        echo "  # 测试独立模块（无线程依赖）"
        echo "  ./run_tests.sh --filter 'BufferTest.*'"
        echo ""
        echo "  # 最小可运行 EventLoop::loop() 实现："
        echo "  while (!quit_) { doPendingFunctors(); sleep(10ms); }"
        echo ""
        echo -e "${YELLOW}[MORE INFO]${NC} cat KNOWN_ISSUES.md"
        echo ""
        exit 124
    fi
else
    print_warning "timeout 命令不可用，测试可能会卡住"
    $TEST_CMD
    TEST_RESULT=$?
fi

echo ""
if [ $TEST_RESULT -eq 0 ]; then
    echo -e "${GREEN}┌──────────────────────────────────────────┐${NC}"
    echo -e "${GREEN}│  ✓ ALL TESTS PASSED                     │${NC}"
    echo -e "${GREEN}│  Congratulations, Hacker! 🎉            │${NC}"
    echo -e "${GREEN}└──────────────────────────────────────────┘${NC}"
else
    echo -e "${YELLOW}┌──────────────────────────────────────────┐${NC}"
    echo -e "${YELLOW}│  ⚡ TESTS FAILED - Time to Debug        │${NC}"
    echo -e "${YELLOW}└──────────────────────────────────────────┘${NC}"
    echo ""
    echo -e "${RED}[STATUS]${NC} Some tests failed (expected for TODO code)"
    echo ""
    echo -e "${BLUE}[QUICKSTART]${NC}"
    echo "  # 查看失败的测试"
    echo "  ./run_tests.sh --verbose"
    echo ""
    echo "  # 单独运行某个测试"
    echo "  ./run_tests.sh --filter 'BufferTest.InitialState'"
    echo ""
    echo "  # 使用 gdb 调试"
    echo "  cd build && gdb --args ./bin/run_tests --gtest_filter='BufferTest.*'"
    echo ""
    echo -e "${YELLOW}[TIP]${NC} 从简单的开始: Buffer → EventLoop → Poller → Channel"
fi

exit $TEST_RESULT
