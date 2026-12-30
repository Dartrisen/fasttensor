#include <metal_stdlib>
using namespace metal;

kernel void add_tensors(device float* A [[buffer(0)]],
                        device const float* B [[buffer(1)]],
                        constant uint& n [[buffer(2)]],
                        uint index [[thread_position_in_grid]]) {
    if (index < n) {
        A[index] += B[index];
    }
}

kernel void multiply_tensors(device float* A [[buffer(0)]],
                             device const float* B [[buffer(1)]],
                             constant uint& n [[buffer(2)]],
                             uint index [[thread_position_in_grid]]) {
    if (index < n) {
        A[index] *= B[index];
    }
}