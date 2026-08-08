#include <memory>
#include <iostream>
#include <vector>

#include "MemoryPool.h"


class Particle
{
public:
    float x;
    float y;
    float z;
    float velocity;
    int life;
    char data[128];

    Particle(int id)
        :
        x(0),
        y(0),
        z(0),
        velocity(1),
        life(id)
    {
    }
};
void BenchmarkNew(size_t N)
{
    std::vector<Particle*> objects;

    objects.reserve(N);

    auto start =
        std::chrono::high_resolution_clock::now();

    for(size_t i=0;i<N;i++)
    {
        objects.push_back(
            new Particle(i)
        );
    }

    for(auto p:objects)
    {
        delete p;
    }

    auto end =
        std::chrono::high_resolution_clock::now();

    auto time =
        std::chrono::duration_cast<
            std::chrono::microseconds
        >(end-start);

    std::cout
        <<"new/delete: "
        <<time.count()
        <<" us\n";
}

void BenchmarkPool(size_t N)
{
    MemoryPool<Particle> pool(N);

    std::vector<Particle*> objects;

    objects.reserve(N);

    auto start =
        std::chrono::high_resolution_clock::now();

    for(size_t i=0;i<N;i++)
    {
        objects.push_back(
            pool.Create(i)
        );
    }

    for(auto p:objects)
    {
        pool.Destroy(p);
    }

    auto end =
        std::chrono::high_resolution_clock::now();

    auto time =
        std::chrono::duration_cast<
            std::chrono::microseconds
        >(end-start);

    std::cout
        <<"MemortPool: "
        <<time.count()
        <<" us\n";
}

void BenchmarkAllocator(size_t N)
{
    std::allocator<Particle> allocator;

    std::vector<Particle*> objects;

    objects.reserve(N);

    auto start =
        std::chrono::high_resolution_clock::now();

    for(size_t i=0;i<N;i++)
    {
        Particle* p =
            allocator.allocate(1);

        allocator.construct(
            p,
            i
        );

        objects.push_back(p);
    }

    for(auto p:objects)
    {
        allocator.destroy(p);

        allocator.deallocate(p,1);
    }

    auto end =
        std::chrono::high_resolution_clock::now();

    auto time =
        std::chrono::duration_cast<
            std::chrono::microseconds
        >(end-start);

    std::cout
        <<"allocator: "
        <<time.count()
        <<" us\n";
}

int main()
{
    const size_t N = 1000000;

    BenchmarkNew(N);

    BenchmarkPool(N);

    BenchmarkAllocator(N);
}