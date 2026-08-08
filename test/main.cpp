#include <iostream>
#include <chrono>
#include <vector>

#include "MemoryPool.h"


class Player
{
public:

    int id;

    double hp;

    char data[256];


    Player(int i)
        :
        id(i),
        hp(100)
    {

    }


    ~Player()
    {

    }
};


int main()
{
    const int N = 1000000;


    /*
        new/delete benchmark
    */

    std::vector<Player*> players;

    players.reserve(N);


    auto start =
        std::chrono::high_resolution_clock::now();


    for(int i=0;i<N;i++)
    {
        players.push_back(
            new Player(i)
        );
    }


    for(auto p:players)
    {
        delete p;
    }


    auto end =
        std::chrono::high_resolution_clock::now();


    auto new_time =
        std::chrono::duration_cast<
            std::chrono::microseconds
        >(end-start);



    /*
        ObjectPool benchmark
    */


    MemoryPool<Player> pool(N);


    players.clear();


    start =
        std::chrono::high_resolution_clock::now();


    for(int i=0;i<N;i++)
    {
        players.push_back(
            pool.Create(i)
        );
    }


    for(auto p:players)
    {
        pool.Destroy(p);
    }


    end =
        std::chrono::high_resolution_clock::now();


    auto pool_time =
        std::chrono::duration_cast<
            std::chrono::microseconds
        >(end-start);



    std::cout
        << "new/delete: "
        << new_time.count()
        << " us\n";


    std::cout
        << "ObjectPool: "
        << pool_time.count()
        << " us\n";
}