#define POOL_SIZE 128*1024
static char pool[POOL_SIZE];
static unsigned nextFreeIndex=0;

void* calloc(unsigned count_, unsigned size_){
    unsigned sz = count_*size_;
    if( sz < count_ || sz < size_ )
        return 0;
    
    unsigned nfi = nextFreeIndex + sz;
    if( nfi < nextFreeIndex || nfi < sz || nfi > POOL_SIZE )
        return 0;

    char* p = pool + nextFreeIndex;
    nextFreeIndex += sz;
    return p;
}