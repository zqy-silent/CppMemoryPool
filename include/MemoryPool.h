#pragma once

#include <cstddef>
#include <utility>
#include <new>
#include <mutex>
#include <stdexcept>
#include <unordered_set>

template <typename T>
class MemoryPool{
  private:
    struct Node
    {
      Node* next;
    };

    struct MemoryStats
    {
      size_t total_objects;
      size_t used_objects;
      size_t free_objects;
      size_t object_size;
      size_t total_memory;
    };
    
  private:
    Node* free_list = nullptr;      //the pointer to the next applicatory mem 
    std::byte* memory_pool;         //a consecutive chunk of mem
    size_t total_block;             //the total num of block
    std::mutex mem_mutex;           //the mutex for allocate and deallocate
    size_t busy_block = 0;          //the block num that has been used
    std::unordered_set<void*> obj_uset;   //to prevent double deallocating
  private:
    void* Allocate();
    void Deallocate(void* ptr);
    
  public:
    MemoryPool(size_t total_block);
    ~MemoryPool();
    
    inline size_t GetBusyBlock() {return busy_block;}
    inline size_t GetTotalBlock() {return total_block;}

    MemoryStats GetMemUsage() const;

    template<typename... Args>
    T* Create(Args&&... args){
      void* obj = Allocate();
      if(obj == nullptr)
        return nullptr;

      try
      {
        new(obj) T(
          std::forward<Args>(args)...
        );
        {
          std::lock_guard<std::mutex> lock(mem_mutex);
          busy_block++;
        }
        obj_uset.insert(obj);
        return reinterpret_cast<T*>(obj);
      }
      catch(...)
      {
        Deallocate(obj);
        return nullptr;
      }
    }

    void Destroy(T* obj);
};


template <typename T>
MemoryPool<T>::MemoryPool(size_t total_block)
    :total_block(total_block)
{
  if(total_block < 0){
    throw std::runtime_error("block num illegal.");
  }

  //mem align
  memory_pool = static_cast<std::byte*> (
    ::operator new(
      total_block * sizeof(T),
      std::align_val_t{alignof(std::max_align_t)}
    )
  );
  for(int i=0; i<total_block; i++)
  {
    Node* node = reinterpret_cast<Node*>(memory_pool + i * sizeof(T));
    node->next = free_list;
    free_list = node;
  }
}

template <typename T>
MemoryPool<T>::~MemoryPool()
{
  ::operator delete(memory_pool, std::align_val_t{alignof(std::max_align_t)});
  busy_block = 0;
  total_block = 0;
}

template <typename T>
typename MemoryPool<T>::MemoryStats MemoryPool<T>::GetMemUsage() const
{
   return {
        total_block,
        busy_block,
        total_block - busy_block,
        sizeof(T),
        total_block*sizeof(T)
    };
}

template <typename T>
void* MemoryPool<T>::Allocate()
{
  std::lock_guard<std::mutex> lock(mem_mutex);

  if (free_list == nullptr) return nullptr;

  Node *node = free_list;
  free_list = free_list->next;
  return node;
}

template <typename T>
void MemoryPool<T>::Deallocate(void *ptr)
{
  if(ptr == nullptr) return;

  std::byte* p = reinterpret_cast<std::byte*> (ptr);

  if(p < memory_pool || p > memory_pool + total_block * sizeof(T))
  {
    throw std::runtime_error("object don't belong to this memory pool.");
  }

  if((p - memory_pool) % sizeof(T) != 0)
  {
    throw std::runtime_error("memory align wrong.");
  }

  {
    std::lock_guard<std::mutex> lock(mem_mutex);

    if(obj_uset.find(ptr) == obj_uset.end())
    {
      throw std::runtime_error("this object has been destoryed.");
    }
    obj_uset.erase(ptr);

    Node *node = reinterpret_cast<Node*>(ptr);
    node->next = free_list;
    free_list = node;
  }
}

template <typename T>
void MemoryPool<T>::Destroy(T* obj)
{
  if(obj == nullptr) return;
  
  obj->~T();
  Deallocate(obj);
  {
    std::lock_guard<std::mutex> lock(mem_mutex);
    busy_block--;
  }
}