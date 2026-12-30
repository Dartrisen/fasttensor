#include "Tensor.h"

#include <chrono>
#include <iostream>

int main()
{
    try
    {
        constexpr int iters = 50;
        Tensor        A(16'000'000);
        Tensor        B(16'000'000);
        A.fill(1.0f);
        B.fill(2.0f);

        // Warmup: exclude shader compilation / first-touch allocation
        A.multiply(B);

        auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < iters; ++i)
        {
            A.multiply(B);
        }
        auto end = std::chrono::steady_clock::now();

        double avg_s = std::chrono::duration<double>(end - start).count() / iters;
        double gb_s  = (16'000'000.0 * sizeof(float) * 3.0) / avg_s / 1e9;
        std::cout << "Avg: " << avg_s * 1e3 << " ms (" << gb_s << " GB/s effective)\n";

        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
