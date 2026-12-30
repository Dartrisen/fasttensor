#pragma once
#include <cstddef>
#include <string>

class Tensor
{
public:
    size_t size;

    explicit Tensor(size_t size);
    ~Tensor();

    Tensor(const Tensor&)            = delete;
    Tensor& operator=(const Tensor&) = delete;
    Tensor(Tensor&& other) noexcept;
    Tensor& operator=(Tensor&& other) noexcept;

    float*       data() noexcept;
    const float* data() const noexcept;

    void fill(float value);
    void add(const Tensor& other);
    void multiply(const Tensor& other);

private:
    void* buffer_ = nullptr;
    void  performOperation(const std::string& functionName, const Tensor& other);
};
