#pragma once
#include <cstddef>
#include <string>

class MetalExecutor
{
public:
    static MetalExecutor& instance();

    void*  allocateBuffer(size_t numFloats);
    void   freeBuffer(void* handle) noexcept;
    float* bufferContents(void* handle) noexcept;

    void executeInPlace(const std::string& functionName, void* handleA, void* handleB, size_t size);

    MetalExecutor(const MetalExecutor&)            = delete;
    MetalExecutor& operator=(const MetalExecutor&) = delete;

private:
    MetalExecutor();
    ~MetalExecutor();
    struct Impl;
    Impl* impl_;
};