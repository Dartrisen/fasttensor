#include "MetalExecutor.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <unordered_map>

struct MetalBuffer
{
    id<MTLBuffer> buffer;
    ~MetalBuffer()
    {
#if !__has_feature(objc_arc)
        [buffer release];
#endif
    }
};

struct MetalExecutor::Impl
{
    id<MTLDevice>                                                device  = nil;
    id<MTLCommandQueue>                                          queue   = nil;
    id<MTLLibrary>                                               library = nil;
    std::unordered_map<std::string, id<MTLComputePipelineState>> pipelines;

    id<MTLComputePipelineState> getPipeline(const std::string& name)
    {
        auto it = pipelines.find(name);
        if (it != pipelines.end())
            return it->second;

        @autoreleasepool
        {
            NSError*        error  = nil;
            NSString*       fnName = [NSString stringWithUTF8String:name.c_str()];
            id<MTLFunction> fn     = [library newFunctionWithName:fnName];
            if (!fn)
                throw std::runtime_error("Failed to find function: " + name);

            id<MTLComputePipelineState> pso = [device newComputePipelineStateWithFunction:fn error:&error];
#if !__has_feature(objc_arc)
            [fn release];
#endif
            if (!pso || error)
                throw std::runtime_error("Failed to create pipeline: " + name);

            pipelines.emplace(name, pso);
            return pso;
        }
    }
};

MetalExecutor& MetalExecutor::instance()
{
    static MetalExecutor exec;
    return exec;
}

MetalExecutor::MetalExecutor() : impl_(new Impl())
{
    @autoreleasepool
    {
        impl_->device = MTLCreateSystemDefaultDevice();
        if (!impl_->device)
            throw std::runtime_error("Failed to get Metal device");

        impl_->queue = [impl_->device newCommandQueue];
        if (!impl_->queue)
            throw std::runtime_error("Failed to create command queue");

        NSError*  error = nil;
        NSString* dir   = [[NSFileManager defaultManager] currentDirectoryPath];
        NSURL*    url   = [NSURL fileURLWithPath:[dir stringByAppendingPathComponent:@"build/tensor.metallib"]];
        impl_->library  = [impl_->device newLibraryWithURL:url error:&error];
        if (!impl_->library || error)
        {
            throw std::runtime_error("Failed to load shader library: " + std::string([[error localizedDescription] UTF8String]));
        }
    }
}

MetalExecutor::~MetalExecutor()
{
#if !__has_feature(objc_arc)
    for (auto& [k, pso] : impl_->pipelines)
        [pso release];
    [impl_->library release];
    [impl_->queue release];
    [impl_->device release];
#endif
    delete impl_;
}

void* MetalExecutor::allocateBuffer(size_t numFloats)
{
    id<MTLBuffer> buf = [impl_->device newBufferWithLength:numFloats * sizeof(float) options:MTLResourceStorageModeShared];
    if (!buf)
        throw std::runtime_error("Failed to allocate Metal buffer");
    return new MetalBuffer{buf};
}

void MetalExecutor::freeBuffer(void* handle) noexcept
{
    delete static_cast<MetalBuffer*>(handle);
}

float* MetalExecutor::bufferContents(void* handle) noexcept
{
    return static_cast<float*>([static_cast<MetalBuffer*>(handle)->buffer contents]);
}

void MetalExecutor::executeInPlace(const std::string& functionName, void* handleA, void* handleB, size_t size)
{
    if (size == 0)
        return;
    if (size > std::numeric_limits<uint32_t>::max())
    {
        throw std::runtime_error("Tensor size exceeds uint32_t shader index limit");
    }

    @autoreleasepool
    {
        id<MTLComputePipelineState> pso   = impl_->getPipeline(functionName);
        id<MTLBuffer>               bufA  = static_cast<MetalBuffer*>(handleA)->buffer;
        id<MTLBuffer>               bufB  = static_cast<MetalBuffer*>(handleB)->buffer;
        uint32_t                    count = static_cast<uint32_t>(size);

        id<MTLCommandBuffer>         cb  = [impl_->queue commandBuffer];
        id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];

        [enc setComputePipelineState:pso];
        [enc setBuffer:bufA offset:0 atIndex:0];
        [enc setBuffer:bufB offset:0 atIndex:1];
        [enc setBytes:&count length:sizeof(count) atIndex:2];

        NSUInteger tpg    = std::min<NSUInteger>(256, pso.maxTotalThreadsPerThreadgroup);
        uint32_t   groups = (count + static_cast<uint32_t>(tpg) - 1) / static_cast<uint32_t>(tpg);
        [enc dispatchThreadgroups:MTLSizeMake(groups, 1, 1) threadsPerThreadgroup:MTLSizeMake(tpg, 1, 1)];

        [enc endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
    }
}
