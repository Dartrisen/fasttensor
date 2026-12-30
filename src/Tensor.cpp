#include "Tensor.h"

#include "MetalExecutor.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

Tensor::Tensor(size_t size) : size(size)
{
    if (size > 0)
    {
        buffer_ = MetalExecutor::instance().allocateBuffer(size);
    }
}

Tensor::~Tensor()
{
    if (buffer_)
        MetalExecutor::instance().freeBuffer(buffer_);
}

Tensor::Tensor(Tensor&& other) noexcept : size(std::exchange(other.size, 0)), buffer_(std::exchange(other.buffer_, nullptr)) {}

Tensor& Tensor::operator=(Tensor&& other) noexcept
{
    if (this != &other)
    {
        if (buffer_)
            MetalExecutor::instance().freeBuffer(buffer_);
        size    = std::exchange(other.size, 0);
        buffer_ = std::exchange(other.buffer_, nullptr);
    }
    return *this;
}

float* Tensor::data() noexcept
{
    return buffer_ ? MetalExecutor::instance().bufferContents(buffer_) : nullptr;
}

const float* Tensor::data() const noexcept
{
    return buffer_ ? MetalExecutor::instance().bufferContents(buffer_) : nullptr;
}

void Tensor::fill(float value)
{
    if (size > 0)
        std::fill_n(data(), size, value);
}

void Tensor::add(const Tensor& other)
{
    performOperation("add_tensors", other);
}

void Tensor::multiply(const Tensor& other)
{
    performOperation("multiply_tensors", other);
}

void Tensor::performOperation(const std::string& functionName, const Tensor& other)
{
    if (size != other.size)
    {
        throw std::runtime_error("Tensor sizes do not match for operation.");
    }
    MetalExecutor::instance().executeInPlace(functionName, buffer_, other.buffer_, size);
}